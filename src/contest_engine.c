// Motor de Concursos - regras (guia master v14).
//
// Values that come from the guide:
//   - characteristics 0-255, trainings 0-100, efficiency formula and its -15%..+20% cap (adendo, sec. 3/4)
//   - Nature: 5 tendencies, +10% favoured, -10% x (1 - T/100) hindered (capitulo de Natures)
//   - six negative conditions, resistance, intensity, duration, recovery and reapplication (adendo, sec. 5-8)
//   - Foco/Estabilidade 0-100 from 100, Nervosismo 0-100 from 0, iniciativa +10 moderate, cap +20 (balanceamento)
//   - PA-base 1-5 and interference 1-2 points (catalogos), the Emerald combo keys and audience meter
// Points the guide leaves open (sec. 21) use the provisional values marked PROV below, all in one place
// so that balancing never needs to touch the resolution code.
#include "global.h"
#include "contest.h"
#include "contest_effect.h"
#include "contest_engine.h"
#include "malloc.h"
#include "move.h"
#include "pokemon.h"
#include "random.h"
#include "constants/moves.h"

struct CEEffectData
{
    u8 pa;
    u8 interference;
};

#include "data/contest_engine_conditions.h"
#include "data/contest_engine_effects.h"

EWRAM_DATA struct ContestEngine *gContestEngine = NULL;

// ---------------------------------------------------------------- PROV: provisional parameters
#define PROV_INIT_SPEED_DIV         10      // iniciativa-base = velocidade-base / 10
static const s8 sIntentInitiative[CE_INTENT_COUNT] = { 0, 0, +2, +3, -3 };  // Apresentar, Preparar, Manter, Arriscar, Finalizar
#define PROV_INIT_RITMO             3       // Nature that favours/hinders Ritmo
#define PROV_INIT_CAP               20
#define PROV_TURN_ORDER_BOOST       10      // "+10 e um impulso moderado"
#define PROV_RISK_SUCCESS           70      // % (minus nervousness / 5)
#define PROV_RISK_WIN_MULT          150     // % of the adjusted PA
#define PROV_RISK_FAIL_MULT         50
#define PROV_SLIP_DIV               3       // slip chance = nervousness / 3 (%)
#define PROV_SLIP_PENALTY           2000    // -20% efficiency
#define PROV_NERV_PER_POINT         15      // per interference point, reduced by Estabilidade
#define PROV_ESTAB_PER_POINT        10
#define PROV_WORSEN_NERV            20
#define PROV_RISK_FAIL_NERV         15
#define PROV_RISK_FAIL_FOCO         20
#define PROV_MAINTAIN_BONUS         100     // +1 PA
#define PROV_FINISH_BONUS           200     // +2 PA, +1 per maintenance
#define PROV_FINISH_CAP             400
#define PROV_MAX_MAINTAIN           2       // Preparar + 2 Manter + Finalizar
#define PROV_AUDIENCE_MAX           5
#define PROV_AUDIENCE_BONUS         200     // +2 PA when the audience meter fills
#define PROV_ROUND_NERV_DECAY       10
#define PROV_ROUND_ESTAB_REGEN      5
#define PROV_ROUND_FOCO_REGEN       10
#define PROV_LOW_FOCUS              50      // under this, continuations need a focus check
#define PROV_JUDGE_ADJ_MAX          5

#define EFF_MIN     (-1500)
#define EFF_MAX     (+2000)
#define COND_CAP    2500

// Tendency tested by each intent (one NatureTag per action) and the training it uses
static const u8 sIntentTendency[CE_INTENT_COUNT] =
{
    [CE_INTENT_APRESENTAR] = CE_TEND_NONE,
    [CE_INTENT_PREPARAR]   = CE_TEND_EXPRESSIVIDADE,
    [CE_INTENT_MANTER]     = CE_TEND_ESTABILIDADE,
    [CE_INTENT_ARRISCAR]   = CE_TEND_CORAGEM,
    [CE_INTENT_FINALIZAR]  = CE_TEND_CONCENTRACAO,
};
static const u8 sIntentTraining[CE_INTENT_COUNT] =
{
    [CE_INTENT_APRESENTAR] = CE_TRAIN_EXPRESSIVIDADE,
    [CE_INTENT_PREPARAR]   = CE_TRAIN_EXPRESSIVIDADE,
    [CE_INTENT_MANTER]     = CE_TRAIN_CONTROLE,
    [CE_INTENT_ARRISCAR]   = CE_TRAIN_CORAGEM,
    [CE_INTENT_FINALIZAR]  = CE_TRAIN_TECNICA,
};
// Training that compensates a hindered tendency
static const u8 sTendencyCompensation[] =
{
    [CE_TEND_NONE]           = CE_TRAIN_CONTROLE,
    [CE_TEND_CORAGEM]        = CE_TRAIN_CORAGEM,
    [CE_TEND_ESTABILIDADE]   = CE_TRAIN_CONTROLE,
    [CE_TEND_EXPRESSIVIDADE] = CE_TRAIN_EXPRESSIVIDADE,
    [CE_TEND_CONCENTRACAO]   = CE_TRAIN_CONTROLE,
    [CE_TEND_RITMO]          = CE_TRAIN_TECNICA,
};

// 25 Natures (favoured, hindered). The v14 table repeats Jolly and Sassy; the obvious reading is used:
// Serious is the fifth neutral Nature, Gentle = Concentracao / Estabilidade, Sassy = Concentracao / Ritmo.
static const u8 sNatureTendencies[NUM_NATURES][2] =
{
    [NATURE_HARDY]   = { CE_TEND_NONE, CE_TEND_NONE },
    [NATURE_LONELY]  = { CE_TEND_CORAGEM, CE_TEND_ESTABILIDADE },
    [NATURE_BRAVE]   = { CE_TEND_CORAGEM, CE_TEND_RITMO },
    [NATURE_ADAMANT] = { CE_TEND_CORAGEM, CE_TEND_EXPRESSIVIDADE },
    [NATURE_NAUGHTY] = { CE_TEND_CORAGEM, CE_TEND_CONCENTRACAO },
    [NATURE_BOLD]    = { CE_TEND_ESTABILIDADE, CE_TEND_CORAGEM },
    [NATURE_DOCILE]  = { CE_TEND_NONE, CE_TEND_NONE },
    [NATURE_RELAXED] = { CE_TEND_ESTABILIDADE, CE_TEND_RITMO },
    [NATURE_IMPISH]  = { CE_TEND_ESTABILIDADE, CE_TEND_EXPRESSIVIDADE },
    [NATURE_LAX]     = { CE_TEND_ESTABILIDADE, CE_TEND_CONCENTRACAO },
    [NATURE_TIMID]   = { CE_TEND_RITMO, CE_TEND_CORAGEM },
    [NATURE_HASTY]   = { CE_TEND_RITMO, CE_TEND_ESTABILIDADE },
    [NATURE_SERIOUS] = { CE_TEND_NONE, CE_TEND_NONE },
    [NATURE_JOLLY]   = { CE_TEND_RITMO, CE_TEND_EXPRESSIVIDADE },
    [NATURE_NAIVE]   = { CE_TEND_RITMO, CE_TEND_CONCENTRACAO },
    [NATURE_MODEST]  = { CE_TEND_EXPRESSIVIDADE, CE_TEND_CORAGEM },
    [NATURE_MILD]    = { CE_TEND_EXPRESSIVIDADE, CE_TEND_ESTABILIDADE },
    [NATURE_QUIET]   = { CE_TEND_EXPRESSIVIDADE, CE_TEND_RITMO },
    [NATURE_BASHFUL] = { CE_TEND_NONE, CE_TEND_NONE },
    [NATURE_RASH]    = { CE_TEND_EXPRESSIVIDADE, CE_TEND_CONCENTRACAO },
    [NATURE_CALM]    = { CE_TEND_CONCENTRACAO, CE_TEND_CORAGEM },
    [NATURE_GENTLE]  = { CE_TEND_CONCENTRACAO, CE_TEND_ESTABILIDADE },
    [NATURE_SASSY]   = { CE_TEND_CONCENTRACAO, CE_TEND_RITMO },
    [NATURE_CAREFUL] = { CE_TEND_CONCENTRACAO, CE_TEND_EXPRESSIVIDADE },
    [NATURE_QUIRKY]  = { CE_TEND_NONE, CE_TEND_NONE },
};

// Characteristic (primary, secondary) used to resist and recover from each condition
static const u8 sConditionFeats[CE_COND_COUNT][2] =
{
    [CE_COND_HESITACAO]     = { CONTEST_CATEGORY_COOL,   CONTEST_CATEGORY_TOUGH },
    [CE_COND_DESGASTE]      = { CONTEST_CATEGORY_BEAUTY, CONTEST_CATEGORY_TOUGH },
    [CE_COND_EXAUSTAO]      = { CONTEST_CATEGORY_TOUGH,  CONTEST_CATEGORY_BEAUTY },
    [CE_COND_TORPOR]        = { CONTEST_CATEGORY_CUTE,   CONTEST_CATEGORY_SMART },
    [CE_COND_RIGIDEZ]       = { CONTEST_CATEGORY_BEAUTY, CONTEST_CATEGORY_COOL },
    [CE_COND_DESORIENTACAO] = { CONTEST_CATEGORY_SMART,  CONTEST_CATEGORY_CUTE },
};
// Penalty per intensity level, 1% = 100 (Desorientacao: percentage points of continuation chance)
static const u16 sConditionPenalty[CE_COND_COUNT] =
{
    [CE_COND_HESITACAO] = 500, [CE_COND_DESGASTE] = 400, [CE_COND_EXAUSTAO] = 600,
    [CE_COND_TORPOR] = 500, [CE_COND_RIGIDEZ] = 500, [CE_COND_DESORIENTACAO] = 500,
};

// Emerald's audience table, preserved: same category +1, neighbours 0, opposite -1
static const s8 sExcitement[CONTEST_CATEGORIES_COUNT][CONTEST_CATEGORIES_COUNT] =
{
    [CONTEST_CATEGORY_COOL]   = { +1,  0, -1, -1,  0 },
    [CONTEST_CATEGORY_BEAUTY] = {  0, +1,  0, -1, -1 },
    [CONTEST_CATEGORY_CUTE]   = { -1,  0, +1,  0, -1 },
    [CONTEST_CATEGORY_SMART]  = { -1, -1,  0, +1,  0 },
    [CONTEST_CATEGORY_TOUGH]  = {  0, -1, -1,  0, +1 },
};

static u16 CE_Rand(struct ContestEngine *ce, u16 n)
{
    return LocalRandom(&ce->rng) % n;
}

static bool8 CE_Roll(struct ContestEngine *ce, s32 percentTimes100)
{
    if (percentTimes100 <= 0)
        return FALSE;
    return (s32)(LocalRandom32(&ce->rng) % 10000) < percentTimes100;
}

u8 CE_GetNatureFavored(u8 nature)  { return sNatureTendencies[nature % NUM_NATURES][0]; }
u8 CE_GetNatureHindered(u8 nature) { return sNatureTendencies[nature % NUM_NATURES][1]; }
u8 CE_GetIntentTendency(u8 intent) { return sIntentTendency[intent]; }
u8 CE_GetIntentTraining(u8 intent) { return sIntentTraining[intent]; }

// PA-base (1-5) and interference points (0-2) of the catalogues, per original Contest effect
u8 CE_GetPABase(u16 move)
{
    u32 effect = GetMoveContestEffect(move);
    if (effect >= ARRAY_COUNT(sCEEffectData) || sCEEffectData[effect].pa == 0)
        return 2;
    return sCEEffectData[effect].pa;
}

u8 CE_GetInterference(u16 move)
{
    u32 effect = GetMoveContestEffect(move);
    if (effect >= ARRAY_COUNT(sCEEffectData))
        return 0;
    return sCEEffectData[effect].interference;
}

u8 CE_GetMoveCategory(u16 move)
{
    return GetMoveContestCategory(move);
}

const struct CEMoveCondition *CE_GetMoveCondition(u16 move)
{
    u32 i;
    for (i = 0; i < ARRAY_COUNT(sCEMoveConditions); i++)
    {
        if (sCEMoveConditions[i].move == move)
            return &sCEMoveConditions[i];
    }
    return NULL;
}

// In the expansion COMBO_STARTER_POUND is 0, the same value as "no starter" and as
// the padding of contestComboMoves. The engine therefore uses its own keys
// (starter id + 1, 0 = none) and lists the moves that continue Pound explicitly.
static const u16 sPoundContinuers[] = { MOVE_DOUBLE_SLAP, MOVE_SLAM, MOVE_FEINT_ATTACK };

u8 CE_GetComboKey(u16 move)
{
    u8 starter = GetMoveContestComboStarter(move);
    if (starter == COMBO_STARTER_POUND && move != MOVE_POUND)
        return 0;
    return starter + 1;
}

static bool8 MoveContinuesKey(u16 move, u8 key)
{
    u32 i;
    if (key == 0)
        return FALSE;
    if (key == COMBO_STARTER_POUND + 1)
    {
        for (i = 0; i < ARRAY_COUNT(sPoundContinuers); i++)
            if (sPoundContinuers[i] == move)
                return TRUE;
        return FALSE;
    }
    for (i = 0; i < MAX_COMBO_MOVES; i++)
    {
        if (GetMoveContestComboMoves(move, i) + 1 == key)
            return TRUE;
    }
    return FALSE;
}

bool8 CE_MoveContinuesCombo(const struct ContestEngine *ce, u8 who, u16 move)
{
    const struct CEParticipant *p = &ce->p[who];
    return p->combo.active && MoveContinuesKey(move, p->combo.key);
}

u8 CE_CheckIntent(const struct ContestEngine *ce, u8 who, u8 moveSlot, u8 intent)
{
    const struct CEParticipant *p = &ce->p[who];
    u16 move = p->moves[moveSlot];
    bool8 lastRound = (ce->round + 1 >= CE_ROUNDS);

    switch (intent)
    {
    case CE_INTENT_PREPARAR:
        if (CE_GetComboKey(move) == 0)
            return CE_REASON_NOT_STARTER;
        if (lastRound)
            return CE_REASON_LAST_ROUND;
        break;
    case CE_INTENT_MANTER:
        if (!p->combo.active)
            return CE_REASON_NO_COMBO;
        if (!MoveContinuesKey(move, p->combo.key))
            return CE_REASON_NOT_CONTINUER;
        if (p->combo.stage >= PROV_MAX_MAINTAIN)
            return CE_REASON_MAX_STAGES;
        if (lastRound)
            return CE_REASON_LAST_ROUND;
        break;
    case CE_INTENT_FINALIZAR:
        if (!p->combo.active)
            return CE_REASON_NO_COMBO;
        if (!MoveContinuesKey(move, p->combo.key))
            return CE_REASON_NOT_CONTINUER;
        break;
    }
    return CE_REASON_OK;
}

static s32 ConditionPenalty(const struct CEParticipant *p, u8 cond)
{
    s32 v = p->cond[cond].level * sConditionPenalty[cond];
    return min(v, COND_CAP);
}

// Efficiency modifier of an action, 1% = 100: characteristics + training + Nature, capped -15%..+20%;
// condition penalties come after, each on its own component (max -25% per component).
static s32 Efficiency(const struct CEParticipant *p, u16 move, u8 intent, s32 *condPart)
{
    u8 cat = GetMoveContestCategory(move);
    u8 tend = sIntentTendency[intent];
    s32 mod = p->feat[cat] * 800 / 255;                        // primary characteristic; no secondary registered
    mod += p->training[sIntentTraining[intent]] * 600 / 100;
    if (tend != CE_TEND_NONE)
    {
        if (CE_GetNatureFavored(p->nature) == tend)
            mod += 1000;
        else if (CE_GetNatureHindered(p->nature) == tend)
            mod -= 1000 * (100 - p->training[sTendencyCompensation[tend]]) / 100;
    }
    mod = max(EFF_MIN, min(EFF_MAX, mod));

    *condPart = 0;
    *condPart -= ConditionPenalty(p, CE_COND_HESITACAO);       // execution / precision
    *condPart -= ConditionPenalty(p, CE_COND_DESGASTE);        // aesthetic quality
    if (intent == CE_INTENT_ARRISCAR || intent == CE_INTENT_FINALIZAR)
        *condPart -= ConditionPenalty(p, CE_COND_EXAUSTAO);    // risk and finishers only
    if (intent == CE_INTENT_PREPARAR || intent == CE_INTENT_MANTER)
        *condPart -= ConditionPenalty(p, CE_COND_TORPOR);      // preparation and maintenance
    return mod;
}

s16 CE_PreviewEfficiency(const struct ContestEngine *ce, u8 who, u8 moveSlot, u8 intent)
{
    s32 condPart;
    s32 mod = Efficiency(&ce->p[who], ce->p[who].moves[moveSlot], intent, &condPart);
    return mod + condPart;
}

void CE_Init(struct ContestEngine *ce, u8 category, u32 seed)
{
    u32 i, j;
    ce->category = category;
    ce->round = 0;
    ce->audience = 0;
    ce->usedCount = 0;
    ce->rng = LocalRandomSeed(seed);

    for (i = 0; i < CE_PARTICIPANTS; i++)
    {
        struct CEParticipant *p = &ce->p[i];
        p->pa = 0;
        p->foco = 100;
        p->estab = 100;
        p->nerv = 0;
        memset(p->cond, 0, sizeof(p->cond));
        memset(&p->combo, 0, sizeof(p->combo));
        p->initNext = 0;
        p->shielded = FALSE;
        p->lastMove = MOVE_NONE;
        memset(p->judgeSum, 0, sizeof(p->judgeSum));
        p->actions = 0;
        ce->tieBreak[i] = i;
    }
    // deterministic tie-break order for this Contest
    for (i = CE_PARTICIPANTS - 1; i > 0; i--)
    {
        u8 t;
        j = CE_Rand(ce, i + 1);
        t = ce->tieBreak[i]; ce->tieBreak[i] = ce->tieBreak[j]; ce->tieBreak[j] = t;
    }
    // three judges with different profiles; every judge favours a different category
    {
        u8 cats[CONTEST_CATEGORIES_COUNT] = {0, 1, 2, 3, 4};
        u8 temps[CE_TEMP_COUNT] = {0, 1, 2, 3};
        for (i = CONTEST_CATEGORIES_COUNT - 1; i > 0; i--)
        {
            u8 t; j = CE_Rand(ce, i + 1);
            t = cats[i]; cats[i] = cats[j]; cats[j] = t;
        }
        for (i = CE_TEMP_COUNT - 1; i > 0; i--)
        {
            u8 t; j = CE_Rand(ce, i + 1);
            t = temps[i]; temps[i] = temps[j]; temps[j] = t;
        }
        for (i = 0; i < CE_JUDGES; i++)
        {
            ce->judges[i].favCat = cats[i];
            ce->judges[i].badCat = cats[(i + 3) % CONTEST_CATEGORIES_COUNT];
            ce->judges[i].temperament = temps[i];
            ce->judges[i].specialty = (temps[i] + i + CE_Rand(ce, 2)) % CE_SPEC_COUNT;
        }
    }
}

// ---------------------------------------------------------------- AI
void CE_ChooseForAI(struct ContestEngine *ce, u8 who)
{
    struct CEParticipant *p = &ce->p[who];
    s32 best = -10000;
    u8 bestSlot = 0, bestIntent = CE_INTENT_APRESENTAR;
    u32 slot, intent;

    for (slot = 0; slot < MAX_MON_MOVES; slot++)
    {
        u16 move = p->moves[slot];
        s32 base;
        if (move == MOVE_NONE)
            continue;
        base = CE_GetPABase(move) * 100;
        base += sExcitement[ce->category][GetMoveContestCategory(move)] * 60;
        if (move == p->lastMove)
            base -= 150;
        for (intent = 0; intent < CE_INTENT_COUNT; intent++)
        {
            s32 score = base;
            if (CE_CheckIntent(ce, who, slot, intent) != CE_REASON_OK)
                continue;
            switch (intent)
            {
            case CE_INTENT_PREPARAR:
            {
                // worth it only if another move of the set continues this one
                u32 k; bool8 follow = FALSE;
                for (k = 0; k < MAX_MON_MOVES; k++)
                    if (MoveContinuesKey(p->moves[k], CE_GetComboKey(move)))
                        follow = TRUE;
                score += follow ? 120 : -200;
                break;
            }
            case CE_INTENT_MANTER:
                score += (ce->round + 2 < CE_ROUNDS) ? 110 : -100;
                break;
            case CE_INTENT_FINALIZAR:
                score += PROV_FINISH_BONUS + p->combo.stage * 100;
                break;
            case CE_INTENT_ARRISCAR:
                // expected value is about +5%: only worth it with steady nerves
                score = score * 105 / 100 - p->nerv * 4 - 20;
                break;
            }
            if (p->combo.active && intent != CE_INTENT_MANTER && intent != CE_INTENT_FINALIZAR)
                score -= 150;                       // do not throw away a prepared sequence
            score += CE_Rand(ce, 90);
            if (score > best)
            {
                best = score;
                bestSlot = slot;
                bestIntent = intent;
            }
        }
    }
    p->moveSlot = bestSlot;
    p->intent = bestIntent;
}

// ---------------------------------------------------------------- round
void CE_StartRound(struct ContestEngine *ce)
{
    u32 i, j;
    for (i = 0; i < CE_PARTICIPANTS; i++)
    {
        struct CEParticipant *p = &ce->p[i];
        s32 init = gSpeciesInfo[p->species].baseSpeed / PROV_INIT_SPEED_DIV;
        s32 bonus = sIntentInitiative[p->intent] + p->initNext;
        if (CE_GetNatureFavored(p->nature) == CE_TEND_RITMO)
            bonus += PROV_INIT_RITMO;
        else if (CE_GetNatureHindered(p->nature) == CE_TEND_RITMO)
            bonus -= PROV_INIT_RITMO * (100 - p->training[CE_TRAIN_TECNICA]) / 100;
        if (bonus > PROV_INIT_CAP)
            bonus = PROV_INIT_CAP;
        if (p->cond[CE_COND_HESITACAO].level)
            bonus -= 10;
        if (p->cond[CE_COND_TORPOR].level)
            bonus -= 5;
        if (p->cond[CE_COND_EXAUSTAO].level && (p->intent == CE_INTENT_ARRISCAR || p->intent == CE_INTENT_FINALIZAR))
            bonus -= 5;
        if (p->cond[CE_COND_RIGIDEZ].level && (p->intent == CE_INTENT_MANTER || p->intent == CE_INTENT_FINALIZAR))
            bonus -= 5;
        p->initiative = init + bonus;
        p->initNext = 0;
        p->acted = FALSE;
        p->shielded = FALSE;
        ce->order[i] = i;
    }
    // one queue per round, frozen: initiative, then base speed, then the Contest's tie-break order
    for (i = 0; i < CE_PARTICIPANTS; i++)
    {
        for (j = i + 1; j < CE_PARTICIPANTS; j++)
        {
            struct CEParticipant *a = &ce->p[ce->order[i]], *b = &ce->p[ce->order[j]];
            bool8 swap = FALSE;
            if (b->initiative != a->initiative)
                swap = b->initiative > a->initiative;
            else if (gSpeciesInfo[b->species].baseSpeed != gSpeciesInfo[a->species].baseSpeed)
                swap = gSpeciesInfo[b->species].baseSpeed > gSpeciesInfo[a->species].baseSpeed;
            else
                swap = ce->tieBreak[ce->order[j]] < ce->tieBreak[ce->order[i]];
            if (swap)
            {
                u8 t = ce->order[i]; ce->order[i] = ce->order[j]; ce->order[j] = t;
            }
        }
    }
    ce->nextActor = 0;
}

static void Disturb(struct ContestEngine *ce, struct CEActionReport *r, u8 target, u8 points)
{
    struct CEParticipant *t = &ce->p[target];
    s32 nerv;
    if (t->shielded)
    {
        r->blockedMask |= 1 << target;
        return;
    }
    r->hitMask |= 1 << target;
    nerv = PROV_NERV_PER_POINT * points * (200 - t->estab) / 200;
    t->nerv = min(100, t->nerv + nerv);
    t->estab = (t->estab > PROV_ESTAB_PER_POINT * points) ? t->estab - PROV_ESTAB_PER_POINT * points : 0;
    if (t->combo.active)
    {
        t->combo.integrity -= points;
        if (t->combo.integrity <= 0)
        {
            t->combo.active = FALSE;
            r->brokenMask |= 1 << target;
        }
    }
}

static void TryCondition(struct ContestEngine *ce, struct CEActionReport *r, u8 target)
{
    const struct CEMoveCondition *mc = CE_GetMoveCondition(r->move);
    struct CEParticipant *t;
    s32 res, chance;
    if (mc == NULL || target >= CE_PARTICIPANTS || ce->p[target].shielded)
        return;
    t = &ce->p[target];
    // R = 5 + ((0.7 P + 0.3 S) / 255 x 25), 5%..30%; final chance = base x (1 - R)
    res = 500 + (7 * t->feat[sConditionFeats[mc->condition][0]] + 3 * t->feat[sConditionFeats[mc->condition][1]]) * 2500 / (10 * 255);
    res = max(500, min(3000, res));
    chance = mc->chance * (10000 - res) / 100;
    r->condTarget = target;
    if (!CE_Roll(ce, chance))
    {
        r->condResisted = TRUE;
        return;
    }
    // same level renews, a higher level replaces, a lower level does nothing
    if (t->cond[mc->condition].level > mc->level)
        return;
    t->cond[mc->condition].level = mc->level;
    t->cond[mc->condition].actionsLeft = mc->duration;
    r->condApplied = mc->condition;
    r->condLevel = mc->level;
}

static s8 JudgeReaction(struct ContestEngine *ce, u8 j, const struct CEActionReport *r, bool8 original)
{
    const struct CEJudge *jd = &ce->judges[j];
    u8 cat = GetMoveContestCategory(r->move);
    bool8 failed = r->riskFail || r->slip;
    s32 v = 0;

    if (cat == jd->favCat)
        v += 1;
    if (cat == jd->badCat)
        v -= 1;
    if (cat == ce->category)
        v += 1;
    switch (jd->temperament)
    {
    case CE_TEMP_CONSERVADOR:
        if (r->intent == CE_INTENT_ARRISCAR)
            v -= 1;
        if (r->comboEvent == CE_COMBO_EVENT_MAINTAINED)
            v += 1;
        break;
    case CE_TEMP_OUSADO:
        if (r->riskSuccess)
            v += 1;
        if (r->intent == CE_INTENT_APRESENTAR)
            v -= 1;
        break;
    case CE_TEMP_ARTISTICO:
        if (original)
            v += 1;
        break;
    case CE_TEMP_EXIGENTE:
        if (failed)
            v -= 1;
        if (r->comboEvent == CE_COMBO_EVENT_FINISHED)
            v += 1;
        break;
    }
    switch (jd->specialty)
    {
    case CE_SPEC_TECNICA:
        if (r->comboEvent == CE_COMBO_EVENT_MAINTAINED || r->comboEvent == CE_COMBO_EVENT_FINISHED)
            v += 1;
        break;
    case CE_SPEC_ORIGINALIDADE:
        if (original)
            v += 1;
        break;
    case CE_SPEC_CONTINUIDADE:
        if (r->comboEvent == CE_COMBO_EVENT_ABANDONED || r->comboEvent == CE_COMBO_EVENT_LOST_THREAD)
            v -= 1;
        break;
    case CE_SPEC_RISCO:
        if (r->riskSuccess)
            v += 1;
        if (r->riskFail)
            v -= 1;
        break;
    }
    if (r->repeated)
        v -= 1;                                     // tolerance to repetition
    return max(-2, min(2, v));
}

bool8 CE_ResolveNext(struct ContestEngine *ce, struct CEActionReport *r)
{
    struct CEParticipant *p;
    u8 who, intent, cat, points, effType, k;
    u16 move;
    s32 mod, condPart, pa;
    bool8 original = TRUE;

    if (ce->nextActor >= CE_PARTICIPANTS)
        return FALSE;
    who = ce->order[ce->nextActor];
    p = &ce->p[who];
    memset(r, 0, sizeof(*r));
    r->actor = who;
    r->condTarget = 0xFF;
    move = p->moves[p->moveSlot];
    r->move = move;
    intent = p->intent;
    cat = GetMoveContestCategory(move);

    // 1. entry: the sequence may have broken before this action (no second choice is given)
    if ((intent == CE_INTENT_MANTER || intent == CE_INTENT_FINALIZAR) && !CE_MoveContinuesCombo(ce, who, move))
    {
        intent = CE_INTENT_APRESENTAR;
        r->intentDropped = TRUE;
    }
    // an active sequence not continued now is abandoned (no PA already earned is removed)
    if (p->combo.active && intent != CE_INTENT_MANTER && intent != CE_INTENT_FINALIZAR)
    {
        p->combo.active = FALSE;
        r->comboEvent = CE_COMBO_EVENT_ABANDONED;
    }
    r->intent = intent;
    r->repeated = (move == p->lastMove);
    for (k = 0; k < ce->usedCount; k++)
        if (ce->usedMoves[k] == move)
            original = FALSE;
    if (original && ce->usedCount < ARRAY_COUNT(ce->usedMoves))
        ce->usedMoves[ce->usedCount++] = move;

    // 2. execution and appeal
    r->paBase = CE_GetPABase(move);
    mod = Efficiency(p, move, intent, &condPart);
    if (CE_Roll(ce, p->nerv * 100 / PROV_SLIP_DIV))
    {
        r->slip = TRUE;
        condPart -= PROV_SLIP_PENALTY;
    }
    r->efficiency = mod + condPart;
    pa = r->paBase * 100 * (10000 + mod + condPart) / 10000;

    if (intent == CE_INTENT_ARRISCAR)
    {
        if (CE_Roll(ce, (PROV_RISK_SUCCESS - p->nerv / 5) * 100))
        {
            r->riskSuccess = TRUE;
            pa = pa * PROV_RISK_WIN_MULT / 100;
        }
        else
        {
            r->riskFail = TRUE;
            pa = pa * PROV_RISK_FAIL_MULT / 100;
            p->nerv = min(100, p->nerv + PROV_RISK_FAIL_NERV);
            p->foco = (p->foco > PROV_RISK_FAIL_FOCO) ? p->foco - PROV_RISK_FAIL_FOCO : 0;
        }
    }

    // 3. combo: preparation, maintenance, finishing
    if (intent == CE_INTENT_MANTER || intent == CE_INTENT_FINALIZAR)
    {
        s32 cont = 10000 - ConditionPenalty(p, CE_COND_DESORIENTACAO);
        if (p->foco < PROV_LOW_FOCUS)
            cont -= 2500;
        if (!CE_Roll(ce, cont))
        {
            p->combo.active = FALSE;
            r->comboEvent = CE_COMBO_EVENT_LOST_THREAD;
        }
        else
        {
            s32 bonus;
            if (intent == CE_INTENT_MANTER)
            {
                bonus = PROV_MAINTAIN_BONUS;
                p->combo.stage++;
                r->comboEvent = CE_COMBO_EVENT_MAINTAINED;
            }
            else
            {
                bonus = min(PROV_FINISH_CAP, PROV_FINISH_BONUS + p->combo.stage * 100);
                p->combo.active = FALSE;
                r->comboEvent = CE_COMBO_EVENT_FINISHED;
            }
            bonus = bonus * (10000 - ConditionPenalty(p, CE_COND_RIGIDEZ)) / 10000;
            r->comboBonus = bonus;
        }
    }
    else if (intent == CE_INTENT_PREPARAR)
    {
        p->combo.active = TRUE;
        p->combo.key = CE_GetComboKey(move);
        p->combo.stage = 0;
        p->combo.integrity = 2;
        p->combo.startMove = move;
        r->comboEvent = CE_COMBO_EVENT_PREPARED;
    }

    // 4. audience (Emerald's meter)
    r->audienceDelta = sExcitement[ce->category][cat];
    if (r->audienceDelta > 0)
    {
        ce->audience++;
        if (ce->audience >= PROV_AUDIENCE_MAX)
        {
            r->audienceFull = TRUE;
            r->audienceBonus = PROV_AUDIENCE_BONUS;
            ce->audience = 0;
        }
    }
    else if (r->audienceDelta < 0 && ce->audience > 0)
    {
        ce->audience--;
    }

    pa += r->comboBonus + r->audienceBonus;
    pa = max(0, min(1000, pa));
    r->paGained = pa;
    p->pa += pa;

    // 5. protection and interference
    effType = gContestEffects[GetMoveContestEffect(move)].effectType;
    points = CE_GetInterference(move);
    r->interfPoints = points;
    switch (effType)
    {
    case CONTEST_EFFECT_TYPE_AVOID_STARTLE:
        p->shielded = TRUE;
        r->shieldUp = TRUE;
        break;
    case CONTEST_EFFECT_TYPE_STARTLE_MON:
        if (ce->nextActor > 0 && points)
            Disturb(ce, r, ce->order[ce->nextActor - 1], points);
        break;
    case CONTEST_EFFECT_TYPE_STARTLE_MONS:
        for (k = 0; k < ce->nextActor && points; k++)
            Disturb(ce, r, ce->order[k], points);
        break;
    case CONTEST_EFFECT_TYPE_WORSEN:
        for (k = ce->nextActor + 1; k < CE_PARTICIPANTS; k++)
        {
            struct CEParticipant *t = &ce->p[ce->order[k]];
            if (t->shielded)
                continue;
            t->nerv = min(100, t->nerv + PROV_WORSEN_NERV * (200 - t->estab) / 200);
            r->worsen = TRUE;
        }
        break;
    case CONTEST_EFFECT_TYPE_TURN_ORDER:
        p->initNext = PROV_TURN_ORDER_BOOST;
        r->turnBoost = TRUE;
        break;
    }

    // 6. negative condition: on the participant it disturbed, else on the previous one, else the next one
    if (CE_GetMoveCondition(move) != NULL)
    {
        u8 target = 0xFF;
        for (k = 0; k < CE_PARTICIPANTS; k++)
            if (r->hitMask & (1 << k))
                target = k;
        if (target == 0xFF && ce->nextActor > 0)
            target = ce->order[ce->nextActor - 1];
        if (target == 0xFF && ce->nextActor + 1 < CE_PARTICIPANTS)
            target = ce->order[ce->nextActor + 1];
        TryCondition(ce, r, target);
    }

    // 7. judges react once each
    for (k = 0; k < CE_JUDGES; k++)
    {
        r->judgeReaction[k] = JudgeReaction(ce, k, r, original);
        p->judgeSum[k] += r->judgeReaction[k];
    }

    // 8. the actor's own conditions: duration counts only its own actions, recovery test after each one
    for (k = 1; k < CE_COND_COUNT; k++)
    {
        struct CEConditionState *c = &p->cond[k];
        s32 rec;
        if (c->level == 0 || (r->condApplied == k && r->condTarget == who))
            continue;
        rec = 1000 + (7 * p->feat[sConditionFeats[k][0]] + 3 * p->feat[sConditionFeats[k][1]]) * 2000 / (10 * 255);
        rec = min(rec, 5000);
        if (c->actionsLeft > 0)
            c->actionsLeft--;
        if (c->actionsLeft == 0 || CE_Roll(ce, rec))
        {
            c->level = 0;
            c->actionsLeft = 0;
            r->condRecovered = k;
        }
    }

    p->lastMove = move;
    p->actions++;
    p->acted = TRUE;
    ce->nextActor++;
    return TRUE;
}

void CE_EndRound(struct ContestEngine *ce)
{
    u32 i;
    for (i = 0; i < CE_PARTICIPANTS; i++)
    {
        struct CEParticipant *p = &ce->p[i];
        p->nerv = (p->nerv > PROV_ROUND_NERV_DECAY) ? p->nerv - PROV_ROUND_NERV_DECAY : 0;
        p->estab = min(100, p->estab + PROV_ROUND_ESTAB_REGEN);
        p->foco = min(100, p->foco + PROV_ROUND_FOCO_REGEN);
        p->shielded = FALSE;
    }
    ce->round++;
}

// Final result: accumulated PA, then one consolidated adjustment from the three judges (-5..+5)
void CE_Finish(struct ContestEngine *ce)
{
    u32 i, j;
    for (i = 0; i < CE_PARTICIPANTS; i++)
    {
        struct CEParticipant *p = &ce->p[i];
        s32 sum = 0, adj;
        ce->finalPA[i] = (p->pa + 50) / 100;
        if (p->actions)
        {
            for (j = 0; j < CE_JUDGES; j++)
                sum += p->judgeSum[j] * 100 / p->actions;     // average per judge, x100, -200..+200
            // adjustment = round(5 x panel average / 2), panel average = sum / 3
            adj = sum * 5 / (2 * CE_JUDGES);
            adj = (adj >= 0) ? (adj + 50) / 100 : -((-adj + 50) / 100);
        }
        else
        {
            adj = 0;
        }
        ce->judgeAdjust[i] = max(-PROV_JUDGE_ADJ_MAX, min(PROV_JUDGE_ADJ_MAX, adj));
        ce->finalTotal[i] = ce->finalPA[i] + ce->judgeAdjust[i];
        ce->ranking[i] = i;
    }
    for (i = 0; i < CE_PARTICIPANTS; i++)
    {
        for (j = i + 1; j < CE_PARTICIPANTS; j++)
        {
            u8 a = ce->ranking[i], b = ce->ranking[j];
            bool8 swap;
            if (ce->finalTotal[b] != ce->finalTotal[a])
                swap = ce->finalTotal[b] > ce->finalTotal[a];
            else if (ce->p[b].pa != ce->p[a].pa)
                swap = ce->p[b].pa > ce->p[a].pa;
            else
                swap = ce->tieBreak[b] < ce->tieBreak[a];
            if (swap)
            {
                ce->ranking[i] = b;
                ce->ranking[j] = a;
            }
        }
    }
}
