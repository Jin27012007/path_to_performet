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
#include "contest_engine_abilities.h"
#include "contest_engine_items.h"
#include "malloc.h"
#include "move.h"
#include "pokemon.h"
#include "random.h"
#include "constants/abilities.h"
#include "constants/battle.h"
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
#define PROV_INIT_RITMO             3       // Nature that favours/hinders Ritmo
#define PROV_INIT_CAP               20
#define PROV_TURN_ORDER_BOOST       10      // "+10 e um impulso moderado"
#define PROV_SLIP_DIV               3       // slip chance = nervousness / 3 (%)
#define PROV_SLIP_PENALTY           2000    // -20% efficiency
#define PROV_LOW_CONFIDENCE         50      // under half of the Confianca bar...
#define PROV_CONFIDENCE_SLIP        50      // ... +0.5% slip chance per point missing (max +25%)
#define PROV_NERV_PER_POINT         15      // per interference point, reduced by Estabilidade
#define PROV_ESTAB_PER_POINT        10
#define PROV_WORSEN_NERV            20
#define PROV_FOCO_PER_POINT         5       // foco lost per interference point
#define PROV_SLIP_FOCO              10      // foco lost when the execution slips
#define PROV_COMBO_BONUS            200     // +2 PA, +1 for each earlier link of a chain
#define PROV_COMBO_CAP              400
#define PROV_REPEAT_PENALTY         50      // % of the move's PA lost when it repeats the previous one
#define PROV_STRONG_PA              4       // the bold judge likes PA-base 4+, dislikes 1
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

// Training used by each kind of action (the Nature tendencies tested are in TestedTendencies)
static const u8 sActionTraining[CE_ACT_COUNT] =
{
    [CE_ACT_APPEAL] = CE_TRAIN_EXPRESSIVIDADE,
    [CE_ACT_START]  = CE_TRAIN_EXPRESSIVIDADE,
    [CE_ACT_COMBO]  = CE_TRAIN_TECNICA,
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

u16 CE_Rand(struct ContestEngine *ce, u16 n)
{
    return LocalRandom(&ce->rng) % n;
}

bool8 CE_Roll(struct ContestEngine *ce, s32 percentTimes100)
{
    if (percentTimes100 <= 0)
        return FALSE;
    return (s32)(LocalRandom32(&ce->rng) % 10000) < percentTimes100;
}

// Confianca: how well the performer holds up on stage, shown like an HP bar (0-100).
// Foco and Estabilidade keep it up, Nervosismo pulls it down.
u8 CE_GetConfidence(const struct ContestEngine *ce, u8 who)
{
    const struct CEParticipant *p = &ce->p[who];
    return (p->foco + p->estab + (100 - p->nerv)) / 3;
}

u8 CE_GetNatureFavored(u8 nature)  { return sNatureTendencies[nature % NUM_NATURES][0]; }
u8 CE_GetNatureHindered(u8 nature) { return sNatureTendencies[nature % NUM_NATURES][1]; }

// The tendencies an action really tests (guide, Natures sec. 2 and 5), as a mask of 1 << CE_TEND_*:
//   Coragem        risky moves (PA-base 4+) and moves of impact (they interfere)
//   Estabilidade   keeping a chain going and protecting moves
//   Expressividade opening a sequence and moves made for the audience
//   Concentracao   finishing a combo (precision)
//   Ritmo          quick moves (priority, turn order)
static u8 TestedTendencies(const struct ContestEngine *ce, u8 who, u16 move)
{
    u8 mask = 0, action = CE_GetAction(ce, who, move);
    u8 effType = gContestEffects[GetMoveContestEffect(move)].effectType;
    u16 effect = GetMoveContestEffect(move);
    if (action == CE_ACT_START)
        mask |= 1 << CE_TEND_EXPRESSIVIDADE;
    if (action == CE_ACT_COMBO)
    {
        mask |= 1 << CE_TEND_CONCENTRACAO;
        if (CE_GetComboKey(move))
            mask |= 1 << CE_TEND_ESTABILIDADE;
    }
    if (CE_GetPABase(move) >= 4 || CE_GetInterference(move))
        mask |= 1 << CE_TEND_CORAGEM;
    if (effType == CONTEST_EFFECT_TYPE_AVOID_STARTLE)
        mask |= 1 << CE_TEND_ESTABILIDADE;
    if (effType == CONTEST_EFFECT_TYPE_TURN_ORDER || GetMovePriority(move) > 0)
        mask |= 1 << CE_TEND_RITMO;
    if (effect == CONTEST_EFFECT_BETTER_WHEN_AUDIENCE_EXCITED || effect == CONTEST_EFFECT_EXCITE_AUDIENCE_IN_ANY_CONTEST)
        mask |= 1 << CE_TEND_EXPRESSIVIDADE;
    return mask;
}

static s32 HinderedPenalty(const struct CEParticipant *p, u8 tend)
{
    return 1000 * (100 - p->training[sTendencyCompensation[tend]]) / 100;
}

// The Nature on one action, 1% = 100: +10% if it tests the favoured tendency, the trained penalty if it tests
// the hindered one (at most one bonus and one penalty per action)
// bit 0: the move tests the favoured tendency, bit 1: the hindered one
u8 CE_GetNatureSides(const struct ContestEngine *ce, u8 who, u16 move)
{
    const struct CEParticipant *p = &ce->p[who];
    u8 mask = TestedTendencies(ce, who, move), fav = CE_GetNatureFavored(p->nature), hin = CE_GetNatureHindered(p->nature);
    u8 sides = 0;
    if (fav != CE_TEND_NONE && (mask & (1 << fav)))
        sides |= 1;
    if (hin != CE_TEND_NONE && (mask & (1 << hin)))
        sides |= 2;
    return sides;
}

s32 CE_GetNatureModifier(const struct ContestEngine *ce, u8 who, u16 move)
{
    const struct CEParticipant *p = &ce->p[who];
    u8 mask = TestedTendencies(ce, who, move), fav = CE_GetNatureFavored(p->nature), hin = CE_GetNatureHindered(p->nature);
    s32 mod = 0;
    if (fav != CE_TEND_NONE && (mask & (1 << fav)))
        mod += 1000;
    if (hin != CE_TEND_NONE && (mask & (1 << hin)))
        mod -= HinderedPenalty(p, hin);
    return mod;
}

// The Nature on what happens to the Pokemon (resistance, pressure): % of the bad effect it takes,
// 90 when the tendency is favoured, up to 110 when it is hindered (training reduces it)
static s32 NatureFactor(const struct CEParticipant *p, u8 tend)
{
    if (CE_GetNatureFavored(p->nature) == tend)
        return 90;
    if (CE_GetNatureHindered(p->nature) == tend)
        return 100 + HinderedPenalty(p, tend) / 100;
    return 100;
}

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

u8 CE_GetAction(const struct ContestEngine *ce, u8 who, u16 move)
{
    if (CE_MoveContinuesCombo(ce, who, move))
        return CE_ACT_COMBO;
    if (CE_GetComboKey(move))
        return CE_ACT_START;
    return CE_ACT_APPEAL;
}


// ---------------------------------------------------------------- stage: weather, terrain, hazards
#define PROV_STAGE_MOVE_BIG     2500    // a move of the favoured type (Water in the rain...)
#define PROV_STAGE_MOVE_SMALL   1500    // Rock in the sand, Ice in the hail
#define PROV_STAGE_MON_GOOD     1000    // a Pokemon at home in the weather shines
#define PROV_STAGE_MON_BAD      1000    // a Fire Pokemon in the rain, an Ice one in the sun
#define PROV_STAGE_MON_HURT     1500    // sand and hail get in everybody else's way
#define PROV_STAGE_CAP          3500
#define PROV_ROCKS_LOSS         100     // 1 PA lost to the rocks, times Rock's effectiveness
#define PROV_HAZARD_LAYER       1000    // -10% per layer of spikes
#define PROV_WEB_PENALTY        1000
#define PROV_WEB_INITIATIVE     10

static const u8 sHazardMaxLayers[CE_HAZARD_COUNT] =
{
    [CE_HAZARD_ROCKS] = 1, [CE_HAZARD_SPIKES] = 3, [CE_HAZARD_TOXIC] = 2, [CE_HAZARD_WEB] = 1,
};

u8 CE_GetMoveWeather(u16 move)
{
    switch (move)
    {
    case MOVE_RAIN_DANCE:       return CE_WEATHER_RAIN;
    case MOVE_SUNNY_DAY:        return CE_WEATHER_SUN;
    case MOVE_SANDSTORM:        return CE_WEATHER_SAND;
    case MOVE_HAIL:
    case MOVE_SNOWSCAPE:
    case MOVE_CHILLY_RECEPTION: return CE_WEATHER_HAIL;
    }
    return CE_WEATHER_NONE;
}

u8 CE_GetMoveTerrain(u16 move)
{
    switch (move)
    {
    case MOVE_ELECTRIC_TERRAIN: return B_TERRAIN_ELECTRIC;
    case MOVE_GRASSY_TERRAIN:   return B_TERRAIN_GRASSY;
    case MOVE_MISTY_TERRAIN:    return B_TERRAIN_MISTY;
    case MOVE_PSYCHIC_TERRAIN:  return B_TERRAIN_PSYCHIC;
    }
    return B_TERRAIN_NONE;
}

u8 CE_GetMoveHazard(u16 move)
{
    switch (move)
    {
    case MOVE_STEALTH_ROCK: return CE_HAZARD_ROCKS;
    case MOVE_SPIKES:       return CE_HAZARD_SPIKES;
    case MOVE_TOXIC_SPIKES: return CE_HAZARD_TOXIC;
    case MOVE_STICKY_WEB:   return CE_HAZARD_WEB;
    }
    return CE_HAZARD_COUNT;
}

static bool8 MoveClearsHazards(u16 move)
{
    return move == MOVE_RAPID_SPIN || move == MOVE_DEFOG || move == MOVE_TIDY_UP
        || move == MOVE_MORTAL_SPIN || move == MOVE_COURT_CHANGE;
}

bool8 CE_IsOfType(u16 species, u8 type)
{
    return gSpeciesInfo[species].types[0] == type || gSpeciesInfo[species].types[1] == type;
}

// flying Pokemon (and Levitate) are above the terrain and the spikes
#define IsGrounded(who) CEAb_IsGrounded(ce, who)
#define MonIsType(who, type) CEAb_MonIsType(ce, who, type)

// Weather Ball and Terrain Pulse take the type of the stage; some abilities change the type of a move
static u8 StageMoveType(const struct ContestEngine *ce, u8 who, u16 move)
{
    if (move == MOVE_WEATHER_BALL)
    {
        switch (ce->stage.weather)
        {
        case CE_WEATHER_RAIN: return TYPE_WATER;
        case CE_WEATHER_SUN:  return TYPE_FIRE;
        case CE_WEATHER_SAND: return TYPE_ROCK;
        case CE_WEATHER_HAIL: return TYPE_ICE;
        }
    }
    if (move == MOVE_TERRAIN_PULSE && IsGrounded(who))
    {
        switch (ce->stage.terrain)
        {
        case B_TERRAIN_ELECTRIC: return TYPE_ELECTRIC;
        case B_TERRAIN_GRASSY:   return TYPE_GRASS;
        case B_TERRAIN_MISTY:    return TYPE_FAIRY;
        case B_TERRAIN_PSYCHIC:  return TYPE_PSYCHIC;
        }
    }
    return CEAb_MoveType(ce, who, move, GetMoveType(move));
}

// What the weather and the terrain on the stage do to this move of this Pokemon, 1% = 100
s32 CE_GetStageModifier(const struct ContestEngine *ce, u8 who, u16 move, s16 *weatherMove, s16 *weatherMon, s16 *terrainMove)
{
    u8 type = StageMoveType(ce, who, move);
    s32 wMove = 0, wMon = 0, tMove = 0, total;

    // Cloud Nine / Air Lock: the weather stays, without effect
    switch (CEAb_WeatherActive(ce) ? ce->stage.weather : CE_WEATHER_NONE)
    {
    case CE_WEATHER_RAIN:
        if (type == TYPE_WATER || move == MOVE_THUNDER || move == MOVE_HURRICANE)
            wMove = PROV_STAGE_MOVE_BIG;
        else if (type == TYPE_FIRE || move == MOVE_SOLAR_BEAM || move == MOVE_SOLAR_BLADE)
            wMove = -PROV_STAGE_MOVE_BIG;
        if (MonIsType(who, TYPE_WATER))
            wMon = PROV_STAGE_MON_GOOD;
        else if (MonIsType(who, TYPE_FIRE))
            wMon = -PROV_STAGE_MON_BAD;
        break;
    case CE_WEATHER_SUN:
        if (type == TYPE_FIRE || move == MOVE_SOLAR_BEAM || move == MOVE_SOLAR_BLADE)
            wMove = PROV_STAGE_MOVE_BIG;
        else if (type == TYPE_WATER)
            wMove = -PROV_STAGE_MOVE_BIG;
        if (MonIsType(who, TYPE_FIRE) || MonIsType(who, TYPE_GRASS))
            wMon = PROV_STAGE_MON_GOOD;
        else if (MonIsType(who, TYPE_ICE))
            wMon = -PROV_STAGE_MON_BAD;
        break;
    case CE_WEATHER_SAND:
        if (type == TYPE_ROCK)
            wMove = PROV_STAGE_MOVE_SMALL;
        if (MonIsType(who, TYPE_ROCK) || MonIsType(who, TYPE_GROUND) || MonIsType(who, TYPE_STEEL))
            wMon = PROV_STAGE_MON_GOOD;
        else
            wMon = -PROV_STAGE_MON_HURT;
        break;
    case CE_WEATHER_HAIL:
        if (move == MOVE_BLIZZARD)
            wMove = PROV_STAGE_MOVE_BIG;
        else if (type == TYPE_ICE)
            wMove = PROV_STAGE_MOVE_SMALL;
        if (MonIsType(who, TYPE_ICE))
            wMon = PROV_STAGE_MON_GOOD;
        else
            wMon = -PROV_STAGE_MON_HURT;
        break;
    }

    if (IsGrounded(who))
    {
        switch (ce->stage.terrain)
        {
        case B_TERRAIN_ELECTRIC:
            if (type == TYPE_ELECTRIC)
                tMove = PROV_STAGE_MOVE_BIG;
            break;
        case B_TERRAIN_GRASSY:
            if (type == TYPE_GRASS)
                tMove = PROV_STAGE_MOVE_BIG;
            else if (move == MOVE_EARTHQUAKE || move == MOVE_BULLDOZE || move == MOVE_MAGNITUDE)
                tMove = -PROV_STAGE_MOVE_BIG;
            break;
        case B_TERRAIN_MISTY:
            if (type == TYPE_DRAGON)
                tMove = -PROV_STAGE_MOVE_BIG;
            else if (type == TYPE_FAIRY)
                tMove = PROV_STAGE_MOVE_SMALL;
            break;
        case B_TERRAIN_PSYCHIC:
            if (type == TYPE_PSYCHIC)
                tMove = PROV_STAGE_MOVE_BIG;
            break;
        }
    }
    // the moves that change the stage are not judged by the stage they find
    if (CE_GetMoveWeather(move) != CE_WEATHER_NONE || CE_GetMoveTerrain(move) != B_TERRAIN_NONE)
        wMove = tMove = 0;
    CEAb_FilterStage(ce, who, move, &wMove, &wMon, &tMove);
    CEIt_FilterStage(ce, who, move, &wMove, &wMon, &tMove);
    if (weatherMove != NULL)
        *weatherMove = wMove;
    if (weatherMon != NULL)
        *weatherMon = wMon;
    if (terrainMove != NULL)
        *terrainMove = tMove;
    total = wMove + wMon + tMove;
    return max(-PROV_STAGE_CAP, min(PROV_STAGE_CAP, total));
}

// Rock against the performer's types, in quarters (4 = neutral)
static s32 RockEffectiveness(u16 species)
{
    s32 mult = 4;
    u32 i;
    for (i = 0; i < 2; i++)
    {
        u8 t = gSpeciesInfo[species].types[i];
        if (i == 1 && t == gSpeciesInfo[species].types[0])
            break;
        if (t == TYPE_FIRE || t == TYPE_ICE || t == TYPE_FLYING || t == TYPE_BUG)
            mult *= 2;
        else if (t == TYPE_FIGHTING || t == TYPE_GROUND || t == TYPE_STEEL)
            mult /= 2;
    }
    return mult;
}

// The hazards a rival laid hit the performer once, as it walks onto the stage; returns the efficiency change
static s32 StepOnHazards(struct ContestEngine *ce, struct CEActionReport *r, u8 who)
{
    struct CEParticipant *p = &ce->p[who];
    s32 eff = 0;
    u32 h;
    for (h = 0; h < CE_HAZARD_COUNT; h++)
    {
        struct CEHazard *hz = &ce->stage.hazard[h];
        if (!(hz->pending & (1 << who)))
            continue;
        hz->pending &= ~(1 << who);
        if (CEAb_IgnoresHazards(ce, who))      // Magic Guard
            continue;
        if (CEIt_IgnoresHazard(ce, r, who))    // Heavy-Duty Boots, Air Balloon
            continue;
        switch (h)
        {
        case CE_HAZARD_ROCKS:
            r->hazardLoss = PROV_ROCKS_LOSS * RockEffectiveness(p->species) / 4;
            r->hazardHits |= 1 << h;
            break;
        case CE_HAZARD_SPIKES:
            if (!IsGrounded(who))
            {
                if (CE_GetAbility(ce, who) == ABILITY_LEVITATE && !MonIsType(who, TYPE_FLYING))
                    r->floated = TRUE;
                break;
            }
            eff -= PROV_HAZARD_LAYER * hz->layers;
            r->hazardHits |= 1 << h;
            break;
        case CE_HAZARD_TOXIC:
            if (!IsGrounded(who) || MonIsType(who, TYPE_STEEL))
            {
                if (CE_GetAbility(ce, who) == ABILITY_LEVITATE && !MonIsType(who, TYPE_FLYING))
                    r->floated = TRUE;
                break;
            }
            if (MonIsType(who, TYPE_POISON))
            {
                hz->pending = 0;        // a Poison performer absorbs them, as in battle
                r->hazardAbsorbed = TRUE;
                break;
            }
            eff -= PROV_HAZARD_LAYER * hz->layers;
            r->hazardHits |= 1 << h;
            if ((ce->features & CE_FEAT_CONDITIONS) && ce->stage.terrain != B_TERRAIN_MISTY
             && p->cond[CE_COND_DESGASTE].level <= hz->layers && !CEAb_BlocksCondition(ce, r, who, CE_COND_DESGASTE))
            {
                p->cond[CE_COND_DESGASTE].level = hz->layers;
                p->cond[CE_COND_DESGASTE].actionsLeft = 2;
            }
            break;
        case CE_HAZARD_WEB:
            if (!IsGrounded(who))
            {
                if (CE_GetAbility(ce, who) == ABILITY_LEVITATE && !MonIsType(who, TYPE_FLYING))
                    r->floated = TRUE;
                break;
            }
            eff -= PROV_WEB_PENALTY;
            p->initNext -= PROV_WEB_INITIATIVE;
            r->hazardHits |= 1 << h;
            break;
        }
    }
    // Safety Goggles
    r->hazardLoss = r->hazardLoss * CEIt_HazardFactor(ce, who) / 100;
    return eff * CEIt_HazardFactor(ce, who) / 100;
}

// What this move leaves on the stage
static void ChangeStage(struct ContestEngine *ce, struct CEActionReport *r, u8 who, u16 move)
{
    struct CEStage *st = &ce->stage;
    u8 weather = CE_GetMoveWeather(move), terrain = CE_GetMoveTerrain(move), hazard = CE_GetMoveHazard(move);
    u32 h;

    // the time left counts down with every action but the one that sets it
    if (st->weather != CE_WEATHER_NONE && weather == CE_WEATHER_NONE && --st->weatherLeft == 0)
    {
        st->weather = CE_WEATHER_NONE;
        r->weatherEnded = TRUE;
    }
    if (st->terrain != B_TERRAIN_NONE && terrain == B_TERRAIN_NONE && --st->terrainLeft == 0)
    {
        st->terrain = B_TERRAIN_NONE;
        r->terrainEnded = TRUE;
    }

    if (weather != CE_WEATHER_NONE)
    {
        u8 actions = CEIt_StageActions(ce, r, who, FALSE, weather);     // the rocks, Light Clay
        CE_SetWeather(ce, weather, actions);
        st->weatherOwner = who;
        st->weatherExtended = (actions > CE_STAGE_ACTIONS);
        r->setWeather = weather;
    }
    if (terrain != B_TERRAIN_NONE)
    {
        u8 actions = CEIt_StageActions(ce, r, who, TRUE, terrain);      // Terrain Extender
        CE_SetTerrain(ce, terrain, actions);
        st->terrainOwner = who;
        st->terrainExtended = (actions > CE_STAGE_ACTIONS);
        r->setTerrain = terrain;
    }
    if (weather != CE_WEATHER_NONE || terrain != B_TERRAIN_NONE)
        CEIt_StageChanged(ce, r);     // Room Service
    if (hazard != CE_HAZARD_COUNT)
    {
        struct CEHazard *hz = &st->hazard[hazard];
        if (hz->pending && hz->owner == who)
            hz->layers = min(hz->layers + 1, sHazardMaxLayers[hazard]);
        else
            hz->layers = 1;
        hz->owner = who;
        hz->pending = ((1 << CE_PARTICIPANTS) - 1) & ~(1 << who);
        r->setHazard = hazard;
    }
    if (MoveClearsHazards(move))
    {
        for (h = 0; h < CE_HAZARD_COUNT; h++)
        {
            if (st->hazard[h].pending)
                r->hazardsCleared = TRUE;
            st->hazard[h].pending = 0;
        }
        if (move == MOVE_DEFOG && st->terrain != B_TERRAIN_NONE)
        {
            CE_SetTerrain(ce, B_TERRAIN_NONE, 0);
            r->terrainEnded = TRUE;
        }
    }
}

static s32 ConditionPenalty(const struct CEParticipant *p, u8 cond)
{
    s32 v = p->cond[cond].level * sConditionPenalty[cond];
    return min(v, COND_CAP);
}

// Chance of slipping, 1% = 100: nervousness / 3, plus up to +25% when the Confianca bar is under half
static s32 SlipChance(const struct ContestEngine *ce, u8 who)
{
    s32 chance = ce->p[who].nerv * 100 / PROV_SLIP_DIV;
    s32 conf = CE_GetConfidence(ce, who);
    if (conf < PROV_LOW_CONFIDENCE)
        chance += (PROV_LOW_CONFIDENCE - conf) * PROV_CONFIDENCE_SLIP;
    // Coragem: execution under pressure
    return chance * NatureFactor(&ce->p[who], CE_TEND_CORAGEM) / 100;
}

// Efficiency modifier of an action, 1% = 100: characteristics + training + Nature, capped -15%..+20%;
// condition penalties come after, each on its own component (max -25% per component).
static s32 Efficiency(const struct ContestEngine *ce, u8 who, u16 move, u8 action, s32 *condPart)
{
    const struct CEParticipant *p = &ce->p[who];
    u8 cat = GetMoveContestCategory(move);
    s32 mod = p->feat[cat] * 800 / 255;                        // primary characteristic; no secondary registered
    mod += p->training[sActionTraining[action]] * 600 / 100;
    mod += CE_GetNatureModifier(ce, who, move);
    mod = max(EFF_MIN, min(EFF_MAX, mod));

    *condPart = 0;
    *condPart -= ConditionPenalty(p, CE_COND_HESITACAO);       // execution / precision
    *condPart -= ConditionPenalty(p, CE_COND_DESGASTE);        // aesthetic quality
    if (action == CE_ACT_COMBO)
        *condPart -= ConditionPenalty(p, CE_COND_EXAUSTAO);    // combos only
    if (action == CE_ACT_START)
        *condPart -= ConditionPenalty(p, CE_COND_TORPOR);      // opening a sequence
    return mod;
}

void CE_Init(struct ContestEngine *ce, u8 category, u8 rank, u32 seed)
{
    u32 i, j;
    ce->category = category;
    ce->rank = rank;
    ce->features = 0;
    if (rank >= CONTEST_RANK_SUPER)
        ce->features |= CE_FEAT_NERVES | CE_FEAT_TEMPERAMENT;
    if (rank >= CONTEST_RANK_HYPER)
        ce->features |= CE_FEAT_CONDITIONS;
    if (rank >= CONTEST_RANK_MASTER)
        ce->features |= CE_FEAT_SPECIALTY;
    ce->round = 0;
    ce->audience = 0;
    ce->usedCount = 0;
    memset(&ce->stage, 0, sizeof(ce->stage));
    ce->stage.weatherOwner = ce->stage.terrainOwner = 0xFF;
    ce->lastCategoryMask = 0;
    ce->comboThisRound = FALSE;
    ce->startEventCount = 0;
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
        p->ability = ABILITY_NONE;      // set by the screen with the participants
        p->abCopied = ABILITY_NONE;
        p->abCopyRounds = p->abSuppressed = p->abUsedRound = p->abCounter = p->abTimer = 0;
        p->abUsedContest = p->abLocked = p->boosted = FALSE;
        p->abNextPA = p->abInitNext = 0;
        p->abAffinity = p->abDisabledMove = 0xFF;
        p->roundHitBy = 0;
        p->abShadowed = FALSE;
        p->abSnack = 0;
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

// the participants are loaded: abilities that act when the Contest starts
void CE_BeginContest(struct ContestEngine *ce)
{
    CEAb_ContestStart(ce);
    CEIt_ContestStart(ce);
}

// ---------------------------------------------------------------- AI
static s32 SlipChance(const struct ContestEngine *ce, u8 who);

#define PROV_AI_RISKY_PA        4       // moves the AI sees as risky when it is shaken
#define PROV_AI_RISK_AVERSION   4       // score lost per missing point of Confianca, on a risky move
#define PROV_AI_SHIELD_WISH     3       // score gained per missing point, on a protecting move
#define PROV_AI_SHAKY_START     40      // opening a combo while shaky: the continuation may fail

void CE_ChooseForAI(struct ContestEngine *ce, u8 who)
{
    struct CEParticipant *p = &ce->p[who];
    s32 best = -10000;
    u8 bestSlot = 0;
    u32 slot, k;

    for (slot = 0; slot < MAX_MON_MOVES; slot++)
    {
        u16 move = p->moves[slot];
        s32 score;
        if (!CE_IsMoveSelectable(ce, who, slot))
            continue;
        score = CE_GetPABase(move) * 100;
        score += CE_GetPABase(move) * CE_GetStageModifier(ce, who, move, NULL, NULL, NULL) / 100;
        score += CE_GetPABase(move) * CE_GetNatureModifier(ce, who, move) / 100;   // plays to its Nature
        score += CEIt_AIBonus(ce, who, move);                                       // ... and to its item
        // changing the stage is worth it when the rest of the set takes advantage of it
        if (CE_GetMoveWeather(move) != CE_WEATHER_NONE && CE_GetMoveWeather(move) != ce->stage.weather)
        {
            struct CEStage saved = ce->stage;
            ce->stage.weather = CE_GetMoveWeather(move);
            for (k = 0; k < MAX_MON_MOVES; k++)
                if (k != slot && p->moves[k] != MOVE_NONE)
                    score += CE_GetStageModifier(ce, who, p->moves[k], NULL, NULL, NULL) / 50;
            ce->stage = saved;
        }
        if (CE_GetMoveTerrain(move) != B_TERRAIN_NONE && CE_GetMoveTerrain(move) != ce->stage.terrain)
        {
            struct CEStage saved = ce->stage;
            ce->stage.terrain = CE_GetMoveTerrain(move);
            for (k = 0; k < MAX_MON_MOVES; k++)
                if (k != slot && p->moves[k] != MOVE_NONE)
                    score += CE_GetStageModifier(ce, who, p->moves[k], NULL, NULL, NULL) / 50;
            ce->stage = saved;
        }
        if (CE_GetMoveHazard(move) != CE_HAZARD_COUNT)
        {
            const struct CEHazard *hz = &ce->stage.hazard[CE_GetMoveHazard(move)];
            if (!hz->pending || hz->owner != who || hz->layers < sHazardMaxLayers[CE_GetMoveHazard(move)])
                score += 60;
        }
        score += sExcitement[ce->category][GetMoveContestCategory(move)] * 60;
        if (move == p->lastMove && !CEAb_IgnoresRepeat(ce, who))
            score -= 150 + CE_GetPABase(move) * PROV_REPEAT_PENALTY;
        switch (CE_GetAction(ce, who, move))
        {
        case CE_ACT_COMBO:
            score += min(PROV_COMBO_CAP, PROV_COMBO_BONUS + p->combo.stage * 100);
            break;
        case CE_ACT_START:
            // worth opening only if another move of the set continues this one
            if (ce->round + 1 < CE_ROUNDS)
                for (k = 0; k < MAX_MON_MOVES; k++)
                    if (k != slot && MoveContinuesKey(p->moves[k], CE_GetComboKey(move)))
                        score += 80;
            break;
        }
        // a shaken performer plays safe: the expected slip, then risk aversion under half of the bar
        if (ce->features & CE_FEAT_NERVES)
        {
            s32 slip = CEIt_SlipChance(ce, who, move, CEAb_SlipChance(ce, who, move, SlipChance(ce, who)));
            s32 conf = CE_GetConfidence(ce, who);
            score -= CE_GetPABase(move) * 100 * PROV_SLIP_PENALTY / 10000 * slip / 10000;
            if (conf < PROV_LOW_CONFIDENCE)
            {
                s32 missing = PROV_LOW_CONFIDENCE - conf;
                if (CE_GetPABase(move) >= PROV_AI_RISKY_PA)
                    score -= missing * PROV_AI_RISK_AVERSION;
                if (gContestEffects[GetMoveContestEffect(move)].effectType == CONTEST_EFFECT_TYPE_AVOID_STARTLE)
                    score += missing * PROV_AI_SHIELD_WISH;
                if (CE_GetAction(ce, who, move) == CE_ACT_START && (p->foco < PROV_LOW_FOCUS || conf < PROV_LOW_CONFIDENCE / 2))
                    score -= PROV_AI_SHAKY_START;
            }
        }
        score += CE_Rand(ce, 90);
        if (score > best)
        {
            best = score;
            bestSlot = slot;
        }
    }
    p->moveSlot = bestSlot;
}

// ---------------------------------------------------------------- round
void CE_StartRound(struct ContestEngine *ce)
{
    u32 i, j;
    CEAb_RoundStart(ce);
    CEIt_RoundStart(ce);
    for (i = 0; i < CE_PARTICIPANTS; i++)
    {
        struct CEParticipant *p = &ce->p[i];
        s32 init = gSpeciesInfo[p->species].baseSpeed / PROV_INIT_SPEED_DIV;
        s32 bonus = p->initNext + CEAb_Initiative(ce, i) + CEIt_Initiative(ce, i);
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
        if (p->cond[CE_COND_RIGIDEZ].level && CE_MoveContinuesCombo(ce, i, p->moves[p->moveSlot]))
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
    CEAb_OrderLast(ce);     // Stall
    CEIt_OrderLast(ce);     // Lagging Tail, Eject Button
    ce->nextActor = 0;
}

// one interference from the actor on a target, with the target's defences and both sides' reactions
static void Disturb(struct ContestEngine *ce, struct CEActionReport *r, u8 target, u8 points)
{
    struct CEParticipant *t = &ce->p[target];
    struct CEHit hit;
    s32 v, before, loss;
    memset(&hit, 0, sizeof(hit));
    hit.attacker = r->actor;
    hit.target = target;
    hit.move = r->move;
    hit.points = points;
    hit.factor = hit.focoFactor = hit.estabFactor = 100;
    hit.maxComboLoss = points;
    hit.focoFlat = hit.estabFlat = 0;
    if (t->shielded && !CEAb_IgnoresShield(ce, r, r->actor, target))
    {
        r->blockedMask |= 1 << target;
        return;
    }
    CEAb_BeforeHit(ce, r, &hit);
    if (!hit.blocked)
        CEIt_BeforeHit(ce, r, &hit);
    if (hit.blocked)
    {
        r->blockedMask |= 1 << target;
        if (hit.reflect)    // Magic Bounce: the actor gets half of it
        {
            CE_AddFoco(ce, r->actor, -PROV_FOCO_PER_POINT * points / 2);
            if (ce->features & CE_FEAT_NERVES)
                CE_AddNerv(ce, r->actor, PROV_NERV_PER_POINT * points / 2);
        }
        return;
    }
    r->hitMask |= 1 << target;
    if (!hit.noFocoLoss)
    {
        before = t->foco;
        // Concentracao preserves the foco
        v = PROV_FOCO_PER_POINT * points * hit.factor / 100 * hit.focoFactor / 100 * NatureFactor(t, CE_TEND_CONCENTRACAO) / 100;
        CE_AddFoco(ce, target, -max(0, v - hit.focoFlat));
        hit.focoLost = before - t->foco;
    }
    if (ce->features & CE_FEAT_NERVES)
    {
        // Estabilidade resists the interruption
        v = PROV_NERV_PER_POINT * points * (200 - t->estab) / 200 * hit.factor / 100 * NatureFactor(t, CE_TEND_ESTABILIDADE) / 100;
        CE_AddNerv(ce, target, CEIt_NervGain(ce, r, target, r->move, CEAb_NervGain(ce, target, r->actor, r->move, v)));
        if (!hit.noEstabLoss)
        {
            before = t->estab;
            v = PROV_ESTAB_PER_POINT * points * hit.factor / 100 * hit.estabFactor / 100 * NatureFactor(t, CE_TEND_ESTABILIDADE) / 100;
            CE_AddEstab(ce, target, -CEIt_AbsorbEstab(ce, target, max(0, v - hit.estabFlat)));   // Eviolite
            hit.estabLost = before - t->estab;
        }
    }
    if (t->combo.active && !hit.keepCombo)
    {
        loss = (points * hit.factor + 50) / 100;
        loss = min(loss, hit.maxComboLoss);
        t->combo.integrity -= loss;
        if (t->combo.integrity <= 0)
        {
            t->combo.active = FALSE;
            r->brokenMask |= 1 << target;
            hit.brokeCombo = TRUE;
        }
    }
    CEIt_AfterHit(ce, r, &hit);     // first: Focus Sash may keep the combo
    CEAb_AfterHit(ce, r, &hit);
}

static void TryCondition(struct ContestEngine *ce, struct CEActionReport *r, u8 target)
{
    const struct CEMoveCondition *mc = CE_GetMoveCondition(r->move);
    struct CEParticipant *t;
    s32 res, chance;
    if (mc == NULL || target >= CE_PARTICIPANTS || ce->p[target].shielded || !(ce->features & CE_FEAT_CONDITIONS))
        return;
    t = &ce->p[target];
    if (CEAb_SkipsCondition(ce, r->actor))     // Sheer Force traded it for PA
        return;
    if (ce->stage.terrain == B_TERRAIN_MISTY && IsGrounded(target))
    {
        r->condTarget = target;
        r->mistyBlocked = TRUE;
        return;
    }
    if (CEAb_BlocksCondition(ce, r, target, mc->condition) || CEIt_BlocksCondition(ce, target))   // Red Card
    {
        r->condTarget = target;
        r->condResisted = TRUE;
        return;
    }
    // R = 5 + ((0.7 P + 0.3 S) / 255 x 25), 5%..30%; final chance = base x (1 - R)
    res = 500 + (7 * t->feat[sConditionFeats[mc->condition][0]] + 3 * t->feat[sConditionFeats[mc->condition][1]]) * 2500 / (10 * 255);
    res = max(500, min(3000, res));
    res = res * CEAb_ResistanceFactor(ce, r->actor) / 100;     // Corrosion
    chance = mc->chance * (10000 - res) / 100;
    chance = CEAb_ConditionChance(ce, r->actor, target, chance);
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

// Each judge reacts once to every action. The reason kept is the most specific one that agrees
// with the reaction: temperament and specialty first, then the categories.
static s8 JudgeReaction(struct ContestEngine *ce, u8 j, const struct CEActionReport *r, bool8 original, u8 *reason)
{
    const struct CEJudge *jd = &ce->judges[j];
    u8 cat = GetMoveContestCategory(r->move);
    bool8 combo = (r->comboEvent == CE_COMBO_EVENT_FINISHED);
    s8 val[8];
    u8 why[8];
    s32 n = 0, v = 0, k;

#define FACTOR(value, code) do { val[n] = (value); why[n] = (code); n++; } while (0)
    if (cat == ce->category)
        FACTOR(+1, CE_JR_THEME);
    if (r->repeated)
        FACTOR(-1, CE_JR_REPEATED);
    if (cat == jd->favCat)
        FACTOR(+1, CE_JR_FAV_CAT);
    if (cat == jd->badCat)
        FACTOR(-1, CE_JR_BAD_CAT);
    if (ce->features & CE_FEAT_TEMPERAMENT)
    {
        switch (jd->temperament)
        {
        case CE_TEMP_CONSERVADOR:
            if (combo)
                FACTOR(+1, CE_JR_COMBO);
            if (r->hitMask)
                FACTOR(-1, CE_JR_RUDE);
            break;
        case CE_TEMP_OUSADO:
            if (r->paBase >= PROV_STRONG_PA)
                FACTOR(+1, CE_JR_STRONG);
            else if (r->paBase <= 1)
                FACTOR(-1, CE_JR_WEAK);
            break;
        case CE_TEMP_ARTISTICO:
            if (original)
                FACTOR(+1, CE_JR_ORIGINAL);
            break;
        case CE_TEMP_EXIGENTE:
            if (r->slip)
                FACTOR(-1, CE_JR_SLIP);
            if (combo)
                FACTOR(+1, CE_JR_COMBO);
            break;
        }
    }
    if (ce->features & CE_FEAT_SPECIALTY)
    {
        switch (jd->specialty)
        {
        case CE_SPEC_TECNICA:
            if (combo)
                FACTOR(+1, CE_JR_COMBO);
            break;
        case CE_SPEC_ORIGINALIDADE:
            if (original)
                FACTOR(+1, CE_JR_ORIGINAL);
            break;
        case CE_SPEC_CONTINUIDADE:
            if (r->comboEvent == CE_COMBO_EVENT_ABANDONED || r->comboEvent == CE_COMBO_EVENT_LOST_THREAD)
                FACTOR(-1, CE_JR_BROKE);
            break;
        case CE_SPEC_RISCO:     // stage presence: likes moves that shake the rivals
            if (r->hitMask)
                FACTOR(+1, CE_JR_IMPACT);
            break;
        }
    }
#undef FACTOR
    for (k = 0; k < n; k++)
        v += val[k];
    v = max(-2, min(2, v));
    *reason = CE_JR_NONE;
    for (k = n - 1; k >= 0 && v != 0; k--)
    {
        if ((val[k] > 0) == (v > 0))
        {
            *reason = why[k];
            break;
        }
    }
    return v;
}

bool8 CE_ResolveNext(struct ContestEngine *ce, struct CEActionReport *r)
{
    struct CEParticipant *p;
    u8 who, action, cat, points, effType, k;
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
    r->setHazard = CE_HAZARD_COUNT;
    move = p->moves[p->moveSlot];
    r->move = move;
    cat = GetMoveContestCategory(move);
    CEIt_ActionStart(ce, r, who);

    // 1. the move decides the action: continuing the sequence scores a combo, a starter opens one
    action = CE_GetAction(ce, who, move);
    if (p->combo.active && action != CE_ACT_COMBO)
    {
        p->combo.active = FALSE;        // no PA already earned is removed
        r->comboEvent = CE_COMBO_EVENT_ABANDONED;
    }
    r->action = action;
    r->repeated = (move == p->lastMove);
    for (k = 0; k < ce->usedCount; k++)
        if (ce->usedMoves[k] == move)
            original = FALSE;
    if (original && ce->usedCount < ARRAY_COUNT(ce->usedMoves))
        ce->usedMoves[ce->usedCount++] = move;

    // 2. execution and appeal
    r->paBase = CE_GetPABase(move);
    // "better when the audience is excited": the weather and terrain moves among others
    if (GetMoveContestEffect(move) == CONTEST_EFFECT_BETTER_WHEN_AUDIENCE_EXCITED)
        r->paBase += ce->audience / 2;
    mod = Efficiency(ce, who, move, action, &condPart);
    if (CEAb_IgnoresConditionPenalty(ce, who, CE_COND_DESGASTE))   // Poison Heal
        condPart += ConditionPenalty(p, CE_COND_DESGASTE);
    // the stage: the hazards laid by the rivals, then the weather and the terrain
    condPart += StepOnHazards(ce, r, who);
    condPart += CE_GetStageModifier(ce, who, move, &r->weatherMove, &r->weatherMon, &r->terrainMove);
    if ((ce->features & CE_FEAT_NERVES) && CE_Roll(ce, CEIt_SlipChance(ce, who, move, CEAb_SlipChance(ce, who, move, SlipChance(ce, who)))))
    {
        if (CEAb_AvoidSlip(ce, r, who))     // Sturdy
        {
            r->slipAvoided = TRUE;
        }
        else
        {
            r->slip = TRUE;
            condPart -= PROV_SLIP_PENALTY;
            CE_AddFoco(ce, who, -CEAb_SlipFocoLoss(ce, r, who, PROV_SLIP_FOCO));
            CEIt_OnSlip(ce, r, who);    // Blunder Policy
        }
    }
    condPart += CEIt_Efficiency(ce, who);     // Eject Button
    r->efficiency = mod + condPart;
    pa = r->paBase * 100 * (10000 + mod + condPart) / 10000;
    r->paMove = pa;
    if (r->repeated && CEAb_IgnoresRepeat(ce, who))
        r->repeated = FALSE;    // Gorilla Tactics forced it
    if (r->repeated && CEIt_ForgivesRepeat(ce, r, who))
        r->repeated = FALSE;    // Leppa Berry
    if (r->repeated)
    {
        r->repeatPenalty = pa * PROV_REPEAT_PENALTY / 100;
        pa -= r->repeatPenalty;
    }
    pa -= r->hazardLoss;

    r->comboIntact = (action == CE_ACT_COMBO && p->combo.integrity >= 2);

    // 3. combo: a continuation scores it, and a move that is also a starter keeps the chain going
    if (action == CE_ACT_COMBO)
    {
        s32 cont = 10000 - ConditionPenalty(p, CE_COND_DESORIENTACAO);
        if (p->foco < PROV_LOW_FOCUS)
            cont -= 2500;
        cont = CEIt_ComboContinuation(ce, who, cont);  // Lansat Berry
        if (!CE_Roll(ce, cont))
        {
            p->combo.active = FALSE;
            r->comboEvent = CE_COMBO_EVENT_LOST_THREAD;
        }
        else
        {
            s32 bonus = min(PROV_COMBO_CAP, PROV_COMBO_BONUS + p->combo.stage * 100);
            bonus = bonus * (10000 - ConditionPenalty(p, CE_COND_RIGIDEZ)) / 10000;
            r->comboBonus = bonus;
            r->comboEvent = CE_COMBO_EVENT_FINISHED;
            if (CE_GetComboKey(move))
            {
                p->combo.key = CE_GetComboKey(move);
                p->combo.stage++;
                p->combo.integrity = 2;
            }
            else
            {
                p->combo.active = FALSE;
            }
        }
    }
    else if (action == CE_ACT_START)
    {
        p->combo.active = TRUE;
        p->combo.key = CE_GetComboKey(move);
        p->combo.stage = 0;
        p->combo.integrity = 2;
        p->combo.startMove = move;
        r->comboEvent = CE_COMBO_EVENT_PREPARED;
    }

    // abilities: their PA comes after the combo, at most +2 PA per action
    {
        u8 audienceUp = 0;
        r->abilityPA = CEAb_Appeal(ce, r, who, &audienceUp);
        if (audienceUp && ce->audience + audienceUp < PROV_AUDIENCE_MAX)
            ce->audience += audienceUp;
    }
    // held item: its own cap, +2 PA per action
    r->itemPA = CEIt_Appeal(ce, r, who);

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
    else if (r->audienceDelta < 0 && CEAb_SoftensThemePenalty(ce, r, who))
    {
        r->audienceDelta = 0;   // Tinted Lens
    }
    else if (r->audienceDelta < 0 && ce->audience > 0)
    {
        ce->audience--;
    }

    pa += r->comboBonus + r->audienceBonus + r->abilityPA + r->itemPA;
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
            Disturb(ce, r, CEAb_Redirect(ce, r, ce->order[ce->nextActor - 1]), points);
        break;
    case CONTEST_EFFECT_TYPE_STARTLE_MONS:
        for (k = 0; k < ce->nextActor && points; k++)
            Disturb(ce, r, ce->order[k], points);
        break;
    case CONTEST_EFFECT_TYPE_WORSEN:
        if (!(ce->features & CE_FEAT_NERVES))
            break;
        for (k = ce->nextActor + 1; k < CE_PARTICIPANTS; k++)
        {
            struct CEParticipant *t = &ce->p[ce->order[k]];
            if (t->shielded && !CEAb_IgnoresShield(ce, r, who, ce->order[k]))
                continue;
            CE_AddNerv(ce, ce->order[k], CEIt_NervGain(ce, r, ce->order[k], move,
                       CEAb_NervGain(ce, ce->order[k], who, move, PROV_WORSEN_NERV * (200 - t->estab) / 200)));
            r->worsen = TRUE;
        }
        break;
    case CONTEST_EFFECT_TYPE_TURN_ORDER:
        p->initNext = PROV_TURN_ORDER_BOOST;
        r->turnBoost = TRUE;
        break;
    }

    // the stage keeps what the move leaves behind
    ChangeStage(ce, r, who, move);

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
        CEIt_AfterCondition(ce, r);     // Lum and the condition Berries
    }

    // 7. judges react once each
    for (k = 0; k < CE_JUDGES; k++)
    {
        r->judgeReaction[k] = JudgeReaction(ce, k, r, original, &r->judgeReason[k]);
        p->judgeSum[k] += r->judgeReaction[k];
    }
    CEAb_AfterAction(ce, r, who);
    CEIt_AfterAction(ce, r, who);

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
    ce->startEventCount = 0;    // the screen shows what the abilities did between rounds
    CEAb_RoundEnd(ce);
    CEIt_RoundEnd(ce);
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

// ---------------------------------------------------------------- animations
// Weather Ball and Terrain Pulse read the field of a battle; on the stage they read the stage
u32 CE_GetAnimWeather(void)
{
    switch (gContestEngine->stage.weather)
    {
    case CE_WEATHER_RAIN: return B_WEATHER_RAIN_NORMAL;
    case CE_WEATHER_SUN:  return B_WEATHER_SUN_NORMAL;
    case CE_WEATHER_SAND: return B_WEATHER_SANDSTORM;
    case CE_WEATHER_HAIL: return B_WEATHER_HAIL;
    }
    return B_WEATHER_NONE;
}

u8 CE_GetAnimTerrain(void)
{
    const struct ContestEngine *ce = gContestEngine;
    u8 actor = ce->order[ce->nextActor > 0 ? ce->nextActor - 1 : 0];
    if (!IsGrounded(actor))
        return B_TERRAIN_NONE;
    return ce->stage.terrain;
}
