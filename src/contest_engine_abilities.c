// Motor de Concursos - Abilities (guia master v14, "Habilidades no motor de Concursos", Gen 3-8).
//
// Every eligible Ability of the guide's catalogue has its Contest effect here, resolved by trigger.
// Global limits of the guide (sec. 1 and 7):
//   - Abilities give at most +2 PA per action, all of them together (AB_PA_CAP)
//   - most effects are +1 PA; random effects are 20-30% and fire at most once per round
//   - initiative bonuses never go over +20 (the engine's cap); attributes are 0-100
//   - nothing is permanent: every change lives only in the Contest's temporary state
// Adaptations to this engine (the intents of the first draft were removed):
//   "Preparar" = a move that opens a combo, "Manter/Finalizar" = a move that continues it (COMBO),
//   "Arriscar" / risky move = a move of PA-base 4 or more, "impacto" = a physical move,
//   "afinidade" = the type the Pokemon counts as on the stage (weather and terrain bonuses).
// The item abilities: Gluttony, Harvest, Cheek Pouch and Ripen change how a held Berry works (contest_engine_items.c);
// without a Berry they carry a "lanche" (one recovery at the end of a round, when Estabilidade is low);
// Klutz turns its slips into a laugh from the audience. Shadow Tag, Unaware and Illusion are adapted to a
// stage without target choice. Abilities made for double battles (Symbiosis) keep no Contest effect.
#include "global.h"
#include "contest.h"
#include "contest_effect.h"
#include "contest_engine.h"
#include "contest_engine_abilities.h"
#include "contest_engine_items.h"
#include "move.h"
#include "pokemon.h"
#include "constants/abilities.h"
#include "constants/battle.h"
#include "constants/battle_move_effects.h"
#include "constants/moves.h"

#define AB_PA           100     // +1 PA
#define AB_PA_CAP       200     // +2 PA per action, all abilities together
#define AB_STAT_CAP     15      // Simple: doubled changes capped at 15
#define AB_RISKY_PA     4       // "Arriscar": PA-base 4+

// once-per-round families
#define ROUND_PA        (1 << 0)
#define ROUND_HIT       (1 << 1)
#define ROUND_RANDOM    (1 << 2)
#define ROUND_DEFENCE   (1 << 3)
#define ROUND_FOCO_LOST (1 << 4)
#define ROUND_REACT     (1 << 5)

// abCounter flags for abilities that remember one thing
#define FLAG_MAGNET     (1 << 0)
#define FLAG_BOND       (1 << 1)
#define FLAG_COMPACT    (1 << 2)
#define FLAG_TINTED     (1 << 3)

#define SNACK_ESTAB     10      // the "lanche" of the item abilities

static u16 Ab(const struct ContestEngine *ce, u8 who)
{
    return CE_GetAbility(ce, who);
}

u16 CE_GetAbility(const struct ContestEngine *ce, u8 who)
{
    const struct CEParticipant *p = &ce->p[who];
    u32 i;
    if (p->abSuppressed)
        return ABILITY_NONE;
    // Neutralizing Gas: the others' abilities are quiet while it is on stage
    if (p->ability != ABILITY_NEUTRALIZING_GAS)
        for (i = 0; i < CE_PARTICIPANTS; i++)
            if (i != who && ce->p[i].ability == ABILITY_NEUTRALIZING_GAS && !ce->p[i].abSuppressed)
                return ABILITY_NONE;
    if (p->abCopyRounds)
        return p->abCopied;
    return p->ability;
}

const u8 *CE_GetAbilityName(u16 ability)
{
    return gAbilitiesInfo[ability].name;
}

static void Event(struct ContestEngine *ce, struct CEActionReport *r, u8 who, u16 ability, u8 kind, u16 arg)
{
    struct CEAbEvent *e;
    if (r != NULL)
    {
        if (r->abEventCount >= ARRAY_COUNT(r->abEvents))
            return;
        e = &r->abEvents[r->abEventCount++];
    }
    else
    {
        if (ce->startEventCount >= ARRAY_COUNT(ce->startEvents))
            return;
        e = &ce->startEvents[ce->startEventCount++];
    }
    e->who = who;
    e->kind = kind;
    e->ability = ability;
    e->arg = arg;
}

static bool8 OncePerRound(struct ContestEngine *ce, u8 who, u8 family)
{
    if (ce->p[who].abUsedRound & family)
        return FALSE;
    ce->p[who].abUsedRound |= family;
    return TRUE;
}

static bool8 OncePerContest(struct ContestEngine *ce, u8 who)
{
    if (ce->p[who].abUsedContest)
        return FALSE;
    ce->p[who].abUsedContest = TRUE;
    return TRUE;
}

static bool8 HasCondition(const struct CEParticipant *p)
{
    u32 k;
    for (k = 1; k < CE_COND_COUNT; k++)
        if (p->cond[k].level)
            return TRUE;
    return FALSE;
}

static bool8 RemoveOneCondition(struct CEParticipant *p)
{
    u32 k;
    for (k = 1; k < CE_COND_COUNT; k++)
    {
        if (p->cond[k].level)
        {
            p->cond[k].level = 0;
            p->cond[k].actionsLeft = 0;
            return TRUE;
        }
    }
    return FALSE;
}

static bool8 IsPhysical(u16 move)   { return GetMoveCategory(move) == DAMAGE_CATEGORY_PHYSICAL; }
static bool8 IsSpecial(u16 move)    { return GetMoveCategory(move) == DAMAGE_CATEGORY_SPECIAL; }
static bool8 IsStatus(u16 move)     { return GetMoveCategory(move) == DAMAGE_CATEGORY_STATUS; }
static bool8 IsRisky(u16 move)      { return CE_GetPABase(move) >= AB_RISKY_PA; }

// moves that throw the rival out or take something away (Suction Cups, Sticky Hold)
static bool8 IsDisplacing(u16 move)
{
    switch (GetMoveEffect(move))
    {
    case EFFECT_ROAR:
    case EFFECT_HIT_SWITCH_TARGET:
    case EFFECT_KNOCK_OFF:
    case EFFECT_STEAL_ITEM:
    case EFFECT_TRICK:
        return TRUE;
    default:
        return FALSE;
    }
}

static u8 BestCategory(const struct CEParticipant *p)
{
    u32 c, best = 0;
    for (c = 1; c < CONTEST_CATEGORIES_COUNT; c++)
        if (p->feat[c] > p->feat[best])
            best = c;
    return best;
}

// ---------------------------------------------------------------- attributes
static s32 ScaleBySimple(const struct ContestEngine *ce, u8 who, s32 delta)
{
    if (Ab(ce, who) == ABILITY_SIMPLE)
    {
        delta *= 2;
        delta = max(-AB_STAT_CAP, min(AB_STAT_CAP, delta));
    }
    return delta;
}

void CE_AddFoco(struct ContestEngine *ce, u8 who, s32 delta)
{
    struct CEParticipant *p = &ce->p[who];
    delta = ScaleBySimple(ce, who, delta);
    if (delta < 0)
        p->abUsedRound |= ROUND_FOCO_LOST;     // Speed Boost resets
    p->foco = max(0, min(100, p->foco + delta));
}

void CE_AddEstab(struct ContestEngine *ce, u8 who, s32 delta)
{
    struct CEParticipant *p = &ce->p[who];
    s32 before = p->estab;
    delta = ScaleBySimple(ce, who, delta);
    p->estab = max(0, min(100, p->estab + delta));
    // Berserk: falling under 30 makes the next action stronger
    if (before >= 30 && p->estab < 30 && Ab(ce, who) == ABILITY_BERSERK)
        p->abNextPA = 1;
}

void CE_AddNerv(struct ContestEngine *ce, u8 who, s32 delta)
{
    struct CEParticipant *p = &ce->p[who];
    if (delta > 0 && Ab(ce, who) == ABILITY_COMATOSE)
        return;
    delta = ScaleBySimple(ce, who, delta);
    p->nerv = max(0, min(100, p->nerv + delta));
}

// ---------------------------------------------------------------- the stage
bool8 CEAb_WeatherActive(const struct ContestEngine *ce)
{
    u32 i;
    for (i = 0; i < CE_PARTICIPANTS; i++)
        if (Ab(ce, i) == ABILITY_CLOUD_NINE || Ab(ce, i) == ABILITY_AIR_LOCK)
            return FALSE;   // the weather is still there, but it does nothing
    return TRUE;
}

bool8 CEAb_IsGrounded(const struct ContestEngine *ce, u8 who)
{
    if (Ab(ce, who) == ABILITY_LEVITATE || CEIt_Floats(ce, who))     // Air Balloon
        return FALSE;
    return !CEAb_MonIsType(ce, who, TYPE_FLYING);
}

bool8 CEAb_IgnoresHazards(const struct ContestEngine *ce, u8 who)
{
    return Ab(ce, who) == ABILITY_MAGIC_GUARD;
}

// the type the Pokemon counts as on the stage
bool8 CEAb_MonIsType(const struct ContestEngine *ce, u8 who, u8 type)
{
    const struct CEParticipant *p = &ce->p[who];
    if (p->abAffinity != 0xFF && p->abAffinity != 0)
        return p->abAffinity == type;
    return CE_IsOfType(p->species, type);
}

// the type a move counts as on the stage
u8 CEAb_MoveType(const struct ContestEngine *ce, u8 who, u16 move, u8 type)
{
    switch (Ab(ce, who))
    {
    case ABILITY_NORMALIZE:
        return TYPE_NORMAL;
    case ABILITY_REFRIGERATE:
        return (type == TYPE_NORMAL) ? TYPE_ICE : type;
    case ABILITY_PIXILATE:
        return (type == TYPE_NORMAL) ? TYPE_FAIRY : type;
    case ABILITY_AERILATE:
        return (type == TYPE_NORMAL) ? TYPE_FLYING : type;
    case ABILITY_GALVANIZE:
        return (type == TYPE_NORMAL) ? TYPE_ELECTRIC : type;
    case ABILITY_LIQUID_VOICE:
        return IsSoundMove(move) ? TYPE_WATER : type;
    }
    return type;
}

// what an ability changes in the weather and terrain effects on one action
void CEAb_FilterStage(const struct ContestEngine *ce, u8 who, u16 move, s32 *weatherMove, s32 *weatherMon, s32 *terrainMove)
{
    u8 weather = ce->stage.weather;
    switch (Ab(ce, who))
    {
    case ABILITY_LEVITATE:      // above the ground: no terrain penalty
        if (*terrainMove < 0)
            *terrainMove = 0;
        break;
    case ABILITY_OVERCOAT:      // sand and snow do not reach it
        if (weather == CE_WEATHER_SAND || weather == CE_WEATHER_HAIL)
            *weatherMon = max(0, *weatherMon);
        break;
    case ABILITY_MAGIC_GUARD:   // no indirect penalty from the stage
        *weatherMon = max(0, *weatherMon);
        break;
    case ABILITY_THICK_FAT:     // heat and cold: half
        if (weather == CE_WEATHER_SUN || weather == CE_WEATHER_HAIL)
        {
            if (*weatherMon < 0)
                *weatherMon /= 2;
            if (*weatherMove < 0)
                *weatherMove /= 2;
        }
        break;
    case ABILITY_HEATPROOF:     // heat and Fire: half
        if (weather == CE_WEATHER_SUN || GetMoveType(move) == TYPE_FIRE)
        {
            if (*weatherMon < 0)
                *weatherMon /= 2;
            if (*weatherMove < 0)
                *weatherMove /= 2;
        }
        break;
    case ABILITY_NORMALIZE:     // neutral affinity: no specific stage bonus
        *weatherMove = min(0, *weatherMove);
        *terrainMove = min(0, *terrainMove);
        break;
    }
}

// ---------------------------------------------------------------- start of the Contest
static bool8 IsCopyable(u16 ability)
{
    switch (ability)
    {
    case ABILITY_NONE:
    case ABILITY_TRACE:
    case ABILITY_IMPOSTER:
    case ABILITY_POWER_OF_ALCHEMY:
    case ABILITY_RECEIVER:
    case ABILITY_NEUTRALIZING_GAS:
    case ABILITY_WONDER_GUARD:
    case ABILITY_ILLUSION:
        return FALSE;
    }
    return TRUE;
}

void CE_SetWeather(struct ContestEngine *ce, u8 weather, u8 actions)
{
    ce->stage.weather = weather;
    ce->stage.weatherLeft = actions;
    ce->stage.weatherOwner = 0xFF;
    ce->stage.weatherExtended = FALSE;
}

void CE_SetTerrain(struct ContestEngine *ce, u8 terrain, u8 actions)
{
    ce->stage.terrain = terrain;
    ce->stage.terrainLeft = actions;
    ce->stage.terrainOwner = 0xFF;
    ce->stage.terrainExtended = FALSE;
    ce->stage.surge = FALSE;
    ce->stage.surgeUsed = 0;
}

static bool8 IgnoresIntimidate(u16 ability)
{
    return ability == ABILITY_CLEAR_BODY || ability == ABILITY_WHITE_SMOKE || ability == ABILITY_OBLIVIOUS
        || ability == ABILITY_OWN_TEMPO || ability == ABILITY_INNER_FOCUS || ability == ABILITY_SCRAPPY
        || ability == ABILITY_UNAWARE;
}

void CEAb_ContestStart(struct ContestEngine *ce)
{
    u8 order[CE_PARTICIPANTS];
    u32 i, j, k;
    ce->startEventCount = 0;
    for (i = 0; i < CE_PARTICIPANTS; i++)
    {
        ce->p[i].abAffinity = 0xFF;
        ce->p[i].abDisabledMove = 0xFF;
        order[i] = i;
    }
    // faster first, so the slower one's weather is the one that stays (the most recent replaces)
    for (i = 0; i < CE_PARTICIPANTS; i++)
        for (j = i + 1; j < CE_PARTICIPANTS; j++)
            if (gSpeciesInfo[ce->p[order[j]].species].baseSpeed > gSpeciesInfo[ce->p[order[i]].species].baseSpeed)
            {
                u8 t = order[i]; order[i] = order[j]; order[j] = t;
            }

    for (k = 0; k < CE_PARTICIPANTS; k++)
    {
        u8 who = order[k];
        struct CEParticipant *p = &ce->p[who];
        u16 ab = Ab(ce, who);
        switch (ab)
        {
        case ABILITY_DRIZZLE:
            CE_SetWeather(ce, CE_WEATHER_RAIN, CE_STAGE_ACTIONS);
            Event(ce, NULL, who, ab, CE_ABEV_WEATHER, CE_WEATHER_RAIN);
            break;
        case ABILITY_DROUGHT:
            CE_SetWeather(ce, CE_WEATHER_SUN, CE_STAGE_ACTIONS);
            Event(ce, NULL, who, ab, CE_ABEV_WEATHER, CE_WEATHER_SUN);
            break;
        case ABILITY_SAND_STREAM:
            CE_SetWeather(ce, CE_WEATHER_SAND, CE_STAGE_ACTIONS);
            Event(ce, NULL, who, ab, CE_ABEV_WEATHER, CE_WEATHER_SAND);
            break;
        case ABILITY_SNOW_WARNING:
            CE_SetWeather(ce, CE_WEATHER_HAIL, CE_STAGE_ACTIONS);
            Event(ce, NULL, who, ab, CE_ABEV_WEATHER, CE_WEATHER_HAIL);
            break;
        case ABILITY_ELECTRIC_SURGE:
        case ABILITY_PSYCHIC_SURGE:
        case ABILITY_MISTY_SURGE:
        case ABILITY_GRASSY_SURGE:
        {
            u8 t = (ab == ABILITY_ELECTRIC_SURGE) ? B_TERRAIN_ELECTRIC : (ab == ABILITY_PSYCHIC_SURGE) ? B_TERRAIN_PSYCHIC
                 : (ab == ABILITY_MISTY_SURGE) ? B_TERRAIN_MISTY : B_TERRAIN_GRASSY;
            CE_SetTerrain(ce, t, CE_STAGE_ACTIONS);
            ce->stage.surge = TRUE;
            Event(ce, NULL, who, ab, CE_ABEV_TERRAIN, t);
            break;
        }
        case ABILITY_INTIMIDATE:
            for (i = 0; i < CE_PARTICIPANTS; i++)
            {
                if (i == who || IgnoresIntimidate(Ab(ce, i)))
                    continue;
                CE_AddNerv(ce, i, 5);
                if (Ab(ce, i) == ABILITY_RATTLED)
                    ce->p[i].abInitNext += 10;
            }
            Event(ce, NULL, who, ab, CE_ABEV_NERVOUS, 0);
            break;
        case ABILITY_TRACE:
        {
            u8 pool[CE_PARTICIPANTS], n = 0;
            for (i = 0; i < CE_PARTICIPANTS; i++)
                if (i != who && IsCopyable(ce->p[i].ability))
                    pool[n++] = i;
            if (n)
            {
                u8 from = pool[CE_Rand(ce, n)];
                p->abCopied = ce->p[from].ability;
                p->abCopyRounds = 2;
                Event(ce, NULL, who, ab, CE_ABEV_COPY, p->abCopied);
            }
            break;
        }
        case ABILITY_IMPOSTER:
        {
            u8 best = 0xFF;
            s32 bestSum = -1;
            for (i = 0; i < CE_PARTICIPANTS; i++)
            {
                s32 sum = 0, c;
                if (i == who)
                    continue;
                for (c = 0; c < CONTEST_CATEGORIES_COUNT; c++)
                    sum += ce->p[i].feat[c];
                if (sum > bestSum)
                {
                    bestSum = sum;
                    best = i;
                }
            }
            memcpy(p->abImposterFeat, p->feat, sizeof(p->feat));
            memcpy(p->feat, ce->p[best].feat, sizeof(p->feat));
            p->abTimer = 2;
            Event(ce, NULL, who, ab, CE_ABEV_IMITATE, best);
            break;
        }
        case ABILITY_DOWNLOAD:
            p->abInitNext += 5;
            Event(ce, NULL, who, ab, CE_ABEV_PLAIN, 0);
            break;
        case ABILITY_ANTICIPATION:
            for (i = 0; i < CE_PARTICIPANTS; i++)
            {
                if (i == who)
                    continue;
                for (j = 0; j < MAX_MON_MOVES; j++)
                    if (CE_GetInterference(ce->p[i].moves[j]) >= 2)
                        break;
                if (j < MAX_MON_MOVES)
                    break;
            }
            if (i < CE_PARTICIPANTS)
            {
                CE_AddFoco(ce, who, 5);
                Event(ce, NULL, who, ab, CE_ABEV_PLAIN, 0);
            }
            break;
        case ABILITY_FOREWARN:
        {
            u16 bestMove = MOVE_NONE;
            u8 bestPA = 0;
            for (i = 0; i < CE_PARTICIPANTS; i++)
                for (j = 0; i != who && j < MAX_MON_MOVES; j++)
                    if (ce->p[i].moves[j] != MOVE_NONE && CE_GetPABase(ce->p[i].moves[j]) > bestPA)
                    {
                        bestPA = CE_GetPABase(ce->p[i].moves[j]);
                        bestMove = ce->p[i].moves[j];
                    }
            CE_AddEstab(ce, who, 5);
            if (bestMove != MOVE_NONE)
                Event(ce, NULL, who, ab, CE_ABEV_FOREWARN, bestMove);
            break;
        }
        case ABILITY_FRISK:
            CE_AddFoco(ce, who, 5);
            Event(ce, NULL, who, ab, CE_ABEV_PLAIN, 0);
            break;
        case ABILITY_SLOW_START:
            Event(ce, NULL, who, ab, CE_ABEV_SLOW, 0);
            break;
        case ABILITY_CURIOUS_MEDICINE:
            CE_AddNerv(ce, who, -10);
            break;
        case ABILITY_GLUTTONY:
        case ABILITY_HARVEST:
        case ABILITY_CHEEK_POUCH:
        case ABILITY_RIPEN:
            p->abSnack = 1;
            break;
        }
    }
}

// ---------------------------------------------------------------- start of each round
void CEAb_RoundStart(struct ContestEngine *ce)
{
    u32 i;
    bool8 weather = CEAb_WeatherActive(ce);
    ce->lastCategoryMask = 0;
    ce->comboThisRound = FALSE;
    for (i = 0; i < CE_PARTICIPANTS; i++)
    {
        struct CEParticipant *p = &ce->p[i];
        u16 ab = Ab(ce, i);
        p->abUsedRound = 0;
        p->roundHitBy = 0;
        p->boosted = FALSE;
        switch (ab)
        {
        case ABILITY_RAIN_DISH:
            if (weather && ce->stage.weather == CE_WEATHER_RAIN)
                CE_AddEstab(ce, i, 5);
            break;
        case ABILITY_DRY_SKIN:
            if (weather && ce->stage.weather == CE_WEATHER_RAIN)
                CE_AddEstab(ce, i, 5);
            else if (weather && ce->stage.weather == CE_WEATHER_SUN)
                CE_AddEstab(ce, i, -5);
            break;
        case ABILITY_ICE_BODY:
            if (weather && ce->stage.weather == CE_WEATHER_HAIL)
                CE_AddEstab(ce, i, 5);
            break;
        case ABILITY_SOLAR_POWER:
            if (weather && ce->stage.weather == CE_WEATHER_SUN)
                CE_AddEstab(ce, i, -5);
            break;
        case ABILITY_GRASS_PELT:
            if (ce->stage.terrain == B_TERRAIN_GRASSY)
                CE_AddEstab(ce, i, 10);
            break;
        case ABILITY_POISON_HEAL:
            if (p->cond[CE_COND_DESGASTE].level)
                CE_AddEstab(ce, i, 10);
            break;
        case ABILITY_FORECAST:
            p->abAffinity = 0xFF;
            if (weather)
            {
                switch (ce->stage.weather)
                {
                case CE_WEATHER_RAIN: p->abAffinity = TYPE_WATER; break;
                case CE_WEATHER_SUN:  p->abAffinity = TYPE_FIRE; break;
                case CE_WEATHER_HAIL: p->abAffinity = TYPE_ICE; break;
                }
            }
            CE_AddEstab(ce, i, 5);
            break;
        case ABILITY_MIMICRY:
            switch (ce->stage.terrain)
            {
            case B_TERRAIN_ELECTRIC: p->abAffinity = TYPE_ELECTRIC; break;
            case B_TERRAIN_GRASSY:   p->abAffinity = TYPE_GRASS; break;
            case B_TERRAIN_MISTY:    p->abAffinity = TYPE_FAIRY; break;
            case B_TERRAIN_PSYCHIC:  p->abAffinity = TYPE_PSYCHIC; break;
            default:                 p->abAffinity = 0xFF; break;
            }
            break;
        case ABILITY_HUNGER_SWITCH:
            if (ce->round % 2)      // recovery phase
                CE_AddEstab(ce, i, 10);
            break;
        case ABILITY_QUICK_DRAW:
            if (CE_Roll(ce, 2000))
                p->abInitNext += 15;
            break;
        case ABILITY_RUN_AWAY:      // escapes what slows it or blocks its combo, once
            if ((p->cond[CE_COND_HESITACAO].level || p->cond[CE_COND_RIGIDEZ].level || p->cond[CE_COND_DESORIENTACAO].level)
             && OncePerContest(ce, i))
            {
                p->cond[CE_COND_HESITACAO].level = p->cond[CE_COND_RIGIDEZ].level = p->cond[CE_COND_DESORIENTACAO].level = 0;
                CE_AddFoco(ce, i, 5);
            }
            break;
        }
    }
}

// ability initiative, added to the round's queue (the engine caps the total bonus at +20)
s32 CEAb_Initiative(struct ContestEngine *ce, u8 who)
{
    struct CEParticipant *p = &ce->p[who];
    u16 move = p->moves[p->moveSlot];
    bool8 weather = CEAb_WeatherActive(ce);
    s32 bonus = p->abInitNext;
    p->abInitNext = 0;
    switch (Ab(ce, who))
    {
    case ABILITY_SWIFT_SWIM:
        if (weather && ce->stage.weather == CE_WEATHER_RAIN)
            bonus += 10;
        break;
    case ABILITY_CHLOROPHYLL:
        if (weather && ce->stage.weather == CE_WEATHER_SUN)
            bonus += 10;
        break;
    case ABILITY_SAND_RUSH:
        if (weather && ce->stage.weather == CE_WEATHER_SAND)
            bonus += 10;
        break;
    case ABILITY_SLUSH_RUSH:
        if (weather && ce->stage.weather == CE_WEATHER_HAIL)
            bonus += 10;
        break;
    case ABILITY_SURGE_SURFER:
        if (ce->stage.terrain == B_TERRAIN_ELECTRIC)
            bonus += 10;
        break;
    case ABILITY_QUICK_FEET:
        if (HasCondition(p))
            bonus += 10;
        break;
    case ABILITY_GALE_WINGS:
        if (p->estab >= 70 && GetMoveType(move) == TYPE_FLYING)
            bonus += 10;
        break;
    case ABILITY_PRANKSTER:
        if (CE_GetAction(ce, who, move) != CE_ACT_APPEAL)
            bonus += 10;
        break;
    case ABILITY_TRIAGE:
        if (IsHealingMove(move) || CE_GetAction(ce, who, move) == CE_ACT_COMBO)
            bonus += 10;
        break;
    case ABILITY_LIGHT_METAL:
        if (GetMovePriority(move) > 0 || gContestEffects[GetMoveContestEffect(move)].effectType == CONTEST_EFFECT_TYPE_TURN_ORDER)
            bonus += 5;
        break;
    case ABILITY_HEAVY_METAL:
        if (GetMoveContestCategory(move) == CONTEST_CATEGORY_TOUGH)
            bonus -= 5;
        break;
    case ABILITY_SLOW_START:
        bonus += (ce->round < 2) ? -5 : 5;
        break;
    case ABILITY_SPEED_BOOST:
        bonus += p->abCounter;
        break;
    case ABILITY_LIBERO:
        if (!CE_IsOfType(p->species, GetMoveType(move)) && OncePerContest(ce, who))
            bonus += 5;
        break;
    }
    // caught in a Shadow Tag: no initiative bonus this round
    if (p->abShadowed)
    {
        p->abShadowed = FALSE;
        if (bonus + p->initNext > 0)
            bonus = -p->initNext;
    }
    if (bonus > 0)
        p->boosted = TRUE;
    return bonus;
}

// Stall always performs last (stable among several Stall users)
void CEAb_OrderLast(struct ContestEngine *ce)
{
    u8 out[CE_PARTICIPANTS], n = 0;
    u32 i;
    for (i = 0; i < CE_PARTICIPANTS; i++)
        if (Ab(ce, ce->order[i]) != ABILITY_STALL)
            out[n++] = ce->order[i];
    for (i = 0; i < CE_PARTICIPANTS; i++)
        if (Ab(ce, ce->order[i]) == ABILITY_STALL)
            out[n++] = ce->order[i];
    memcpy(ce->order, out, sizeof(out));
}

// ---------------------------------------------------------------- execution
s32 CEAb_SlipChance(struct ContestEngine *ce, u8 who, u16 move, s32 chance)
{
    u32 i;
    switch (Ab(ce, who))
    {
    case ABILITY_HUSTLE:
        if (IsPhysical(move))
            chance += 1000;
        break;
    case ABILITY_KEEN_EYE:
    case ABILITY_NORMALIZE:
        chance -= 500;
        break;
    case ABILITY_NO_GUARD:
        chance = 0;
        break;
    case ABILITY_SHELL_ARMOR:
        chance /= 2;
        break;
    }
    // Unnerve: a rival on stage makes risky moves shakier
    if (IsRisky(move))
        for (i = 0; i < CE_PARTICIPANTS; i++)
            if (i != who && Ab(ce, i) == ABILITY_UNNERVE && OncePerRound(ce, i, ROUND_REACT))
                CE_AddNerv(ce, who, 5);
    return max(0, chance);
}

bool8 CEAb_AvoidSlip(struct ContestEngine *ce, struct CEActionReport *r, u8 who)
{
    if (Ab(ce, who) == ABILITY_STURDY && OncePerContest(ce, who))
    {
        Event(ce, r, who, ABILITY_STURDY, CE_ABEV_STEADY, 0);
        return TRUE;
    }
    return FALSE;
}

s32 CEAb_SlipFocoLoss(struct ContestEngine *ce, struct CEActionReport *r, u8 who, s32 loss)
{
    switch (Ab(ce, who))
    {
    case ABILITY_ROCK_HEAD:
        if (IsRisky(r->move))
            loss -= 5;
        break;
    case ABILITY_RECKLESS:
        CE_AddNerv(ce, who, 5);
        break;
    case ABILITY_BALL_FETCH:
        if (CE_Roll(ce, 3000) && OncePerContest(ce, who))
            CE_AddFoco(ce, who, 5);
        break;
    case ABILITY_KLUTZ:     // the audience laughs with it: no foco lost
        loss = 0;
        if (OncePerRound(ce, who, ROUND_REACT))
        {
            if (ce->audience < 4)
                ce->audience++;
            Event(ce, r, who, ABILITY_KLUTZ, CE_ABEV_LAUGH, 0);
        }
        break;
    }
    return max(0, loss);
}

// Tinted Lens: a move out of the theme loses only half of the audience penalty (every other one)
bool8 CEAb_SoftensThemePenalty(struct ContestEngine *ce, struct CEActionReport *r, u8 who)
{
    struct CEParticipant *p = &ce->p[who];
    if (Ab(ce, who) != ABILITY_TINTED_LENS)
        return FALSE;
    p->abCounter ^= FLAG_TINTED;
    if (!(p->abCounter & FLAG_TINTED))
        return FALSE;
    Event(ce, r, who, ABILITY_TINTED_LENS, CE_ABEV_SOFTEN, 0);
    return TRUE;
}

bool8 CEAb_IgnoresRepeat(const struct ContestEngine *ce, u8 who)
{
    return ce->p[who].abLocked == 2;    // Gorilla Tactics: the repetition was forced
}

bool8 CE_IsMoveSelectable(const struct ContestEngine *ce, u8 who, u8 slot)
{
    const struct CEParticipant *p = &ce->p[who];
    if (p->moves[slot] == MOVE_NONE)
        return FALSE;
    if ((p->abDisabledMove & 0x7F) == slot && !(p->abDisabledMove & 0x80) && p->abDisabledMove != 0xFF)
        return FALSE;
    if (p->abLocked == 2 && p->moves[slot] != p->lastMove)
        return FALSE;
    return TRUE;
}

// the ability bonus on one action, after the combo was resolved (1 PA = 100)
s32 CEAb_Appeal(struct ContestEngine *ce, struct CEActionReport *r, u8 who, u8 *audienceUp)
{
    struct CEParticipant *p = &ce->p[who];
    u16 move = r->move, ab = Ab(ce, who);
    u8 type = CEAb_MoveType(ce, who, move, GetMoveType(move));
    u8 cat = GetMoveContestCategory(move);
    bool8 finished = (r->comboEvent == CE_COMBO_EVENT_FINISHED);
    bool8 weather = CEAb_WeatherActive(ce);
    u8 prev = (ce->nextActor > 0) ? ce->order[ce->nextActor - 1] : 0xFF;
    s32 pa = 0, fieldPA = 0;
    bool8 shown = TRUE;
    u32 i;

    // owed by an earlier trigger (Anger Point, Defiant, Competitive, Berserk)
    pa += p->abNextPA * AB_PA;
    p->abNextPA = 0;

    switch (ab)
    {
    case ABILITY_HUGE_POWER:
        if (IsPhysical(move) && OncePerRound(ce, who, ROUND_PA))
            pa += AB_PA;
        break;
    case ABILITY_PURE_POWER:
        if (IsPhysical(move) && finished)
        {
            pa += AB_PA;
            p->abInitNext += 5;
        }
        break;
    case ABILITY_HUSTLE:
        if (IsPhysical(move))
            pa += AB_PA;
        break;
    case ABILITY_IRON_FIST:     if (IsPunchingMove(move)) pa += AB_PA; break;
    case ABILITY_STRONG_JAW:    if (IsBitingMove(move)) pa += AB_PA; break;
    case ABILITY_MEGA_LAUNCHER: if (IsPulseMove(move)) pa += AB_PA; break;
    case ABILITY_PUNK_ROCK:     if (IsSoundMove(move)) pa += AB_PA; break;
    case ABILITY_TOUGH_CLAWS:   if (MoveMakesContact(move)) pa += AB_PA; break;
    case ABILITY_STEELWORKER:
    case ABILITY_STEELY_SPIRIT: if (type == TYPE_STEEL) pa += AB_PA; break;
    case ABILITY_WATER_BUBBLE:  if (type == TYPE_WATER) pa += AB_PA; break;
    case ABILITY_HEAVY_METAL:   if (cat == CONTEST_CATEGORY_TOUGH) pa += AB_PA; break;
    case ABILITY_TECHNICIAN:
        if (CE_GetPABase(move) <= 2 && OncePerRound(ce, who, ROUND_PA))
            pa += AB_PA;
        break;
    case ABILITY_SAND_FORCE:
        if (weather && ce->stage.weather == CE_WEATHER_SAND && OncePerRound(ce, who, ROUND_PA))
            pa += AB_PA;
        break;
    case ABILITY_SOLAR_POWER:
        if (weather && ce->stage.weather == CE_WEATHER_SUN && IsSpecial(move))
            pa += AB_PA;
        break;
    case ABILITY_FLOWER_GIFT:
        if (weather && ce->stage.weather == CE_WEATHER_SUN && type == TYPE_GRASS)
            pa += AB_PA;
        break;
    case ABILITY_GUTS:
        if (HasCondition(p) && IsPhysical(move))
            pa += AB_PA;
        break;
    case ABILITY_TOXIC_BOOST:
        if (p->cond[CE_COND_DESGASTE].level && !IsStatus(move) && p->abCounter < 2)
        {
            p->abCounter++;
            pa += AB_PA;
        }
        break;
    case ABILITY_FLARE_BOOST:
        if (p->cond[CE_COND_EXAUSTAO].level && IsSpecial(move) && p->abCounter < 2)
        {
            p->abCounter++;
            pa += AB_PA;
        }
        break;
    case ABILITY_OVERGROW:
    case ABILITY_BLAZE:
    case ABILITY_TORRENT:
    case ABILITY_SWARM:
    {
        u8 need = (ab == ABILITY_OVERGROW) ? TYPE_GRASS : (ab == ABILITY_BLAZE) ? TYPE_FIRE : (ab == ABILITY_TORRENT) ? TYPE_WATER : TYPE_BUG;
        if (p->estab <= 40 && finished && type == need && OncePerContest(ce, who))
            pa += AB_PA;
        break;
    }
    case ABILITY_ADAPTABILITY:
        if (CEAb_MonIsType(ce, who, type) && OncePerRound(ce, who, ROUND_PA))
            pa += AB_PA;
        break;
    case ABILITY_ANALYTIC:
        if (ce->nextActor == CE_PARTICIPANTS - 1 && OncePerRound(ce, who, ROUND_PA))
            pa += AB_PA;
        break;
    case ABILITY_STAKEOUT:
        if (ce->comboThisRound)
            pa += AB_PA;
        break;
    case ABILITY_SUPER_LUCK:
        if (CE_Roll(ce, 2000) && OncePerRound(ce, who, ROUND_RANDOM))
            pa += AB_PA;
        break;
    case ABILITY_SHEER_FORCE:
        if (CE_GetMoveCondition(move) != NULL && OncePerRound(ce, who, ROUND_PA))
            pa += AB_PA;
        break;
    case ABILITY_RECKLESS:
        if (GetMoveRecoil(move) > 0 || IsRisky(move))
            pa += AB_PA;
        break;
    case ABILITY_SKILL_LINK:
        if (finished && r->comboBonus > 200)
            pa += AB_PA;
        break;
    case ABILITY_PARENTAL_BOND:
        if (finished && r->comboIntact)
            pa += AB_PA;
        break;
    case ABILITY_SNIPER:
        if (finished && r->comboIntact && r->comboBonus > 200 && OncePerContest(ce, who))
            pa += 2 * AB_PA;
        break;
    case ABILITY_SCHOOLING:
        if (finished && p->estab >= 80)
            pa += AB_PA;
        break;
    case ABILITY_SHIELDS_DOWN:
        if (finished && p->estab <= 40)
            pa += AB_PA;
        break;
    case ABILITY_BATTERY:
        if (IsSpecial(move) && p->estab >= 60)
            pa += AB_PA;
        break;
    case ABILITY_DEFEATIST:
        if (p->estab < 30 && IsPhysical(move))
            pa -= AB_PA;
        break;
    case ABILITY_ZEN_MODE:
        if (p->estab < 40 && IsRisky(move))
            pa += AB_PA;
        break;
    case ABILITY_MERCILESS:
        if (finished && prev != 0xFF && HasCondition(&ce->p[prev]))
            pa += AB_PA;
        break;
    case ABILITY_RIVALRY:
        if (prev != 0xFF && CE_GetNatureFavored(p->nature) != CE_TEND_NONE
         && CE_GetNatureFavored(ce->p[prev].nature) == CE_GetNatureFavored(p->nature) && OncePerRound(ce, who, ROUND_PA))
            pa += AB_PA;
        break;
    case ABILITY_PLUS:
    case ABILITY_MINUS:
        for (i = 0; i < CE_PARTICIPANTS; i++)
            if (i != who && (Ab(ce, i) == ABILITY_PLUS || Ab(ce, i) == ABILITY_MINUS))
                break;
        if (i < CE_PARTICIPANTS && type == TYPE_ELECTRIC && OncePerContest(ce, who))
            pa += AB_PA;
        break;
    case ABILITY_POWER_SPOT:
        if (ce->lastCategoryMask & (1 << cat))
            pa += AB_PA;
        break;
    case ABILITY_CUTE_CHARM:
        if (cat == CONTEST_CATEGORY_CUTE)
            (*audienceUp)++;
        else
            shown = FALSE;
        break;
    case ABILITY_ILLUMINATE:
        if (p->actions == 0)
        {
            (*audienceUp)++;
            CE_AddFoco(ce, who, 5);
        }
        else
        {
            shown = FALSE;
        }
        break;
    case ABILITY_TRUANT:
        if (ce->round % 2 == 0)     // active round; the next one rests
            pa += AB_PA;
        break;
    case ABILITY_HUNGER_SWITCH:
        if (ce->round % 2 == 0 && !IsStatus(move))
            pa += AB_PA;
        break;
    case ABILITY_STANCE_CHANGE:
        if (IsStatus(move))
            CE_AddEstab(ce, who, 10);
        else
            pa += AB_PA;
        break;
    case ABILITY_GORILLA_TACTICS:
        pa += AB_PA;
        if (p->abLocked == 0)
            p->abLocked = 1;    // the next round repeats this move
        break;
    case ABILITY_FLASH_FIRE:
        if (p->abCounter >= 2 && type == TYPE_FIRE && finished)
        {
            p->abCounter = 0;
            pa += AB_PA;
        }
        break;
    case ABILITY_MAGNET_PULL:
        if ((p->abCounter & FLAG_MAGNET) && type == TYPE_STEEL)
            pa += AB_PA;
        p->abCounter &= ~FLAG_MAGNET;
        break;
    case ABILITY_BATTLE_BOND:
        if ((p->abCounter & FLAG_BOND) && finished)
        {
            p->abCounter &= ~FLAG_BOND;
            pa += AB_PA;
        }
        break;
    default:
        shown = FALSE;
        break;
    }

    // terrains raised by a Surge ability: the first move of the terrain's kind of each participant
    if (ce->stage.surge && !(ce->stage.surgeUsed & (1 << who)))
    {
        if ((ce->stage.terrain == B_TERRAIN_ELECTRIC && type == TYPE_ELECTRIC)
         || (ce->stage.terrain == B_TERRAIN_PSYCHIC && (type == TYPE_PSYCHIC || cat == CONTEST_CATEGORY_SMART)))
        {
            ce->stage.surgeUsed |= 1 << who;
            fieldPA = AB_PA;
        }
    }

    pa = max(-AB_PA_CAP, min(AB_PA_CAP, pa + fieldPA));
    if (shown && (pa > fieldPA || *audienceUp))
        Event(ce, r, who, ab, CE_ABEV_PLAIN, 0);
    return pa;
}

// ---------------------------------------------------------------- interference
// Lightning Rod / Storm Drain draw a matching interference to themselves
u8 CEAb_Redirect(struct ContestEngine *ce, struct CEActionReport *r, u8 target)
{
    u16 atkAb = Ab(ce, r->actor);
    u8 type = GetMoveType(r->move);
    u32 k;
    if (atkAb == ABILITY_STALWART || atkAb == ABILITY_PROPELLER_TAIL)
        return target;
    for (k = 0; k < ce->nextActor; k++)
    {
        u8 who = ce->order[k];
        u16 ab = Ab(ce, who);
        if (who == target || who == r->actor)
            continue;
        if ((ab == ABILITY_LIGHTNING_ROD && type == TYPE_ELECTRIC) || (ab == ABILITY_STORM_DRAIN && type == TYPE_WATER))
        {
            Event(ce, r, who, ab, CE_ABEV_REDIRECT, 0);
            return who;
        }
    }
    return target;
}

bool8 CEAb_IgnoresShield(struct ContestEngine *ce, struct CEActionReport *r, u8 attacker, u8 target)
{
    switch (Ab(ce, attacker))
    {
    case ABILITY_INFILTRATOR:
    case ABILITY_SCRAPPY:
        return TRUE;
    case ABILITY_UNSEEN_FIST:
        return MoveMakesContact(r->move) && CE_Roll(ce, 5000);
    case ABILITY_SCREEN_CLEANER:
        if (OncePerContest(ce, attacker))
        {
            Event(ce, r, attacker, ABILITY_SCREEN_CLEANER, CE_ABEV_PLAIN, 0);
            return TRUE;
        }
        break;
    }
    return FALSE;
}

static void Block(struct ContestEngine *ce, struct CEActionReport *r, struct CEHit *hit, u16 ab, u8 kind)
{
    hit->blocked = TRUE;
    Event(ce, r, hit->target, ab, kind, 0);
    if (Ab(ce, hit->target) == ABILITY_TELEPATHY)
        CE_AddFoco(ce, hit->target, 5);
}

// defences: checked before the interference lands
void CEAb_BeforeHit(struct ContestEngine *ce, struct CEActionReport *r, struct CEHit *hit)
{
    struct CEParticipant *t = &ce->p[hit->target], *a = &ce->p[hit->attacker];
    u16 ab = Ab(ce, hit->target), atkAb = Ab(ce, hit->attacker);
    u16 move = hit->move;
    u8 type = GetMoveType(move);
    s32 dodge = 0;

    if (atkAb == ABILITY_NO_GUARD || ab == ABILITY_NO_GUARD)
        dodge -= 2000;
    if (ab == ABILITY_NO_GUARD)
        hit->factor = hit->factor * 120 / 100;
    if (atkAb == ABILITY_MOLD_BREAKER)
        return;     // passive resistances of the target are ignored

    switch (ab)
    {
    case ABILITY_SOUNDPROOF:
        if (IsSoundMove(move))
            Block(ce, r, hit, ab, CE_ABEV_BLOCK);
        break;
    case ABILITY_DISGUISE:
        if (!t->abUsedContest)
        {
            t->abUsedContest = TRUE;
            t->abTimer = 0;
            Block(ce, r, hit, ab, CE_ABEV_BLOCK);
        }
        break;
    case ABILITY_ICE_FACE:
        if (!t->abUsedContest && IsPhysical(move))
        {
            t->abUsedContest = TRUE;
            t->abTimer = 0;
            Block(ce, r, hit, ab, CE_ABEV_BLOCK);
        }
        break;
    case ABILITY_MAGIC_BOUNCE:
        if (OncePerContest(ce, hit->target))
        {
            hit->blocked = TRUE;
            hit->reflect = TRUE;
            Event(ce, r, hit->target, ab, CE_ABEV_REFLECT, 0);
        }
        break;
    case ABILITY_WONDER_GUARD:
        if (GetMoveContestCategory(move) != BestCategory(t) && OncePerRound(ce, hit->target, ROUND_DEFENCE))
            Block(ce, r, hit, ab, CE_ABEV_BLOCK);
        break;
    case ABILITY_QUEENLY_MAJESTY:
    case ABILITY_DAZZLING:
        if (a->boosted)
            Block(ce, r, hit, ab, CE_ABEV_BLOCK);
        break;
    case ABILITY_SAND_VEIL:
        if (CEAb_WeatherActive(ce) && ce->stage.weather == CE_WEATHER_SAND)
            dodge += 2000;
        break;
    case ABILITY_SNOW_CLOAK:
        if (CEAb_WeatherActive(ce) && ce->stage.weather == CE_WEATHER_HAIL)
            dodge += 2000;
        break;
    case ABILITY_TANGLED_FEET:
        if (t->nerv >= 30)
            dodge += 2500;
        break;
    case ABILITY_DAMP:          if (IsExplosionMove(move)) hit->factor /= 2; break;
    case ABILITY_BULLETPROOF:   if (IsBallisticMove(move)) hit->factor /= 2; break;
    case ABILITY_FLUFFY:        if (MoveMakesContact(move)) hit->factor /= 2; break;
    case ABILITY_MULTISCALE:
        if (t->estab >= 100)
            hit->factor /= 2;
        break;
    case ABILITY_FRIEND_GUARD:
        if (OncePerRound(ce, hit->target, ROUND_DEFENCE))
            hit->factor = hit->factor * 80 / 100;
        break;
    case ABILITY_SOLID_ROCK:
        if (hit->points >= 2 && OncePerRound(ce, hit->target, ROUND_DEFENCE))
            hit->factor = hit->factor * 75 / 100;
        break;
    case ABILITY_FILTER:
        if (r->action == CE_ACT_COMBO)
            hit->factor = hit->factor * 75 / 100;
        break;
    case ABILITY_MARVEL_SCALE:
        if (HasCondition(t))
            hit->factor = hit->factor * 75 / 100;
        break;
    case ABILITY_SHIELDS_DOWN:
        if (t->estab >= 60)
            hit->factor = hit->factor * 90 / 100;
        break;
    case ABILITY_WATER_COMPACTION:
        if (t->abCounter & FLAG_COMPACT)
        {
            t->abCounter &= ~FLAG_COMPACT;
            hit->factor = hit->factor * 90 / 100;
        }
        break;
    case ABILITY_LIGHTNING_ROD:
        if (type == TYPE_ELECTRIC)
        {
            hit->factor /= 2;
            CE_AddFoco(ce, hit->target, 5);
        }
        break;
    case ABILITY_STORM_DRAIN:
        if (type == TYPE_WATER)
        {
            hit->factor /= 2;
            CE_AddEstab(ce, hit->target, 5);
        }
        break;
    case ABILITY_ICE_SCALES:    if (IsSpecial(move)) hit->focoFactor /= 2; break;
    case ABILITY_FUR_COAT:      if (IsPhysical(move)) hit->estabFactor /= 2; break;
    case ABILITY_LIQUID_OOZE:   hit->focoFactor /= 2; break;
    case ABILITY_HYPER_CUTTER:  if (IsPhysical(move)) hit->noEstabLoss = TRUE; break;
    case ABILITY_BIG_PECKS:     if (IsPhysical(move)) hit->noFocoLoss = TRUE; break;
    case ABILITY_CLEAR_BODY:
    case ABILITY_WHITE_SMOKE:
    case ABILITY_FULL_METAL_BODY:
        hit->noFocoLoss = hit->noEstabLoss = TRUE;
        break;
    case ABILITY_BATTLE_ARMOR:
        hit->maxComboLoss = 1;
        break;
    case ABILITY_SUCTION_CUPS:
    case ABILITY_STICKY_HOLD:
        if (IsDisplacing(move))
            hit->keepCombo = TRUE;
        break;
    case ABILITY_ILLUSION:      // the first interference hits the illusion, at half strength
        if (OncePerContest(ce, hit->target))
        {
            hit->factor /= 2;
            Event(ce, r, hit->target, ab, CE_ABEV_ILLUSION, 0);
        }
        break;
    }
    if (atkAb == ABILITY_SHADOW_TAG)
        dodge = 0;      // nobody slips out of its shadow
    if (!hit->blocked && dodge > 0 && OncePerRound(ce, hit->target, ROUND_DEFENCE) && CE_Roll(ce, dodge))
        Block(ce, r, hit, ab, CE_ABEV_DODGE);
}

static bool8 RetaliationAllowed(struct ContestEngine *ce, struct CEHit *hit)
{
    return MoveMakesContact(hit->move) && Ab(ce, hit->attacker) != ABILITY_LONG_REACH;
}

static void TryLightCondition(struct ContestEngine *ce, struct CEActionReport *r, u8 target)
{
    struct CEParticipant *t = &ce->p[target];
    if (!(ce->features & CE_FEAT_CONDITIONS) || CEAb_BlocksCondition(ce, r, target, CE_COND_DESGASTE))
        return;
    if (t->cond[CE_COND_DESGASTE].level == 0)
    {
        t->cond[CE_COND_DESGASTE].level = 1;
        t->cond[CE_COND_DESGASTE].actionsLeft = 2;
    }
}

// reactions after the interference landed: the target's, then the attacker's
void CEAb_AfterHit(struct ContestEngine *ce, struct CEActionReport *r, struct CEHit *hit)
{
    struct CEParticipant *t = &ce->p[hit->target], *a = &ce->p[hit->attacker];
    u16 ab = Ab(ce, hit->target), atkAb = Ab(ce, hit->attacker);
    u16 move = hit->move;
    u8 type = GetMoveType(move);
    bool8 shown = TRUE;
    u8 kind = CE_ABEV_PLAIN;
    u32 i;

    t->roundHitBy |= 1 << hit->attacker;
    switch (ab)
    {
    case ABILITY_STATIC:
        kind = CE_ABEV_RETALIATE;
        if (RetaliationAllowed(ce, hit) && CE_Roll(ce, 2000) && OncePerRound(ce, hit->target, ROUND_HIT))
            a->abInitNext -= 5;
        else
            shown = FALSE;
        break;
    case ABILITY_ROUGH_SKIN:
        kind = CE_ABEV_RETALIATE;
        if (RetaliationAllowed(ce, hit) && OncePerRound(ce, hit->target, ROUND_HIT))
            CE_AddFoco(ce, hit->attacker, -5);
        else
            shown = FALSE;
        break;
    case ABILITY_IRON_BARBS:
    case ABILITY_GOOEY:
    case ABILITY_TANGLING_HAIR:
        kind = CE_ABEV_RETALIATE;
        if (RetaliationAllowed(ce, hit) && OncePerRound(ce, hit->target, ROUND_HIT))
            a->abInitNext -= 5;
        else
            shown = FALSE;
        break;
    case ABILITY_EFFECT_SPORE:
    case ABILITY_FLAME_BODY:
        kind = CE_ABEV_RETALIATE;
        if (RetaliationAllowed(ce, hit) && CE_Roll(ce, 2000) && OncePerRound(ce, hit->target, ROUND_HIT))
            CE_AddNerv(ce, hit->attacker, 5);
        else
            shown = FALSE;
        break;
    case ABILITY_POISON_POINT:
        kind = CE_ABEV_RETALIATE;
        if (RetaliationAllowed(ce, hit) && CE_Roll(ce, 2000) && OncePerRound(ce, hit->target, ROUND_HIT))
            TryLightCondition(ce, r, hit->attacker);
        else
            shown = FALSE;
        break;
    case ABILITY_MUMMY:
        if (RetaliationAllowed(ce, hit) && atkAb != ABILITY_MUMMY && atkAb != ABILITY_NONE)
            a->abSuppressed = 2;    // the rest of this round and the next one
        else
            shown = FALSE;
        break;
    case ABILITY_CURSED_BODY:
        if (CE_Roll(ce, 2000) && OncePerContest(ce, hit->target))
            a->abDisabledMove = a->moveSlot | 0x80;     // blocked during the next round
        else
            shown = FALSE;
        break;
    case ABILITY_PERISH_BODY:
        if (RetaliationAllowed(ce, hit) && t->abTimer == 0)
        {
            t->abTimer = 3;
            t->abCounter = hit->attacker + 1;
        }
        else
        {
            shown = FALSE;
        }
        break;
    case ABILITY_WANDERING_SPIRIT:
        if (RetaliationAllowed(ce, hit))
        {
            s8 tmp = a->abInitNext;
            a->abInitNext = t->abInitNext;
            t->abInitNext = tmp;
        }
        else
        {
            shown = FALSE;
        }
        break;
    case ABILITY_GULP_MISSILE:
        if (RetaliationAllowed(ce, hit) && t->combo.active && GetMoveType(t->combo.startMove) == TYPE_WATER)
            CE_AddFoco(ce, hit->attacker, -5);
        else
            shown = FALSE;
        break;
    case ABILITY_STEADFAST:
        if (OncePerRound(ce, hit->target, ROUND_REACT))
            t->abInitNext += 10;
        else
            shown = FALSE;
        break;
    case ABILITY_STAMINA:       CE_AddEstab(ce, hit->target, 5); break;
    case ABILITY_JUSTIFIED:     if (type == TYPE_DARK) CE_AddEstab(ce, hit->target, 5); else shown = FALSE; break;
    case ABILITY_RATTLED:
        if (type == TYPE_DARK || type == TYPE_BUG || type == TYPE_GHOST)
        {
            t->abInitNext += 10;
            CE_AddNerv(ce, hit->target, 5);
        }
        else
        {
            shown = FALSE;
        }
        break;
    case ABILITY_WEAK_ARMOR:
        if (IsPhysical(move))
        {
            CE_AddEstab(ce, hit->target, -10);
            t->abInitNext += 10;
        }
        else
        {
            shown = FALSE;
        }
        break;
    case ABILITY_MOTOR_DRIVE:   if (type == TYPE_ELECTRIC) t->abInitNext += 10; else shown = FALSE; break;
    case ABILITY_VOLT_ABSORB:   if (type == TYPE_ELECTRIC) CE_AddFoco(ce, hit->target, 10); else shown = FALSE; break;
    case ABILITY_WATER_ABSORB:  if (type == TYPE_WATER) CE_AddEstab(ce, hit->target, 10); else shown = FALSE; break;
    case ABILITY_SAP_SIPPER:    if (type == TYPE_GRASS) CE_AddEstab(ce, hit->target, 10); else shown = FALSE; break;
    case ABILITY_STEAM_ENGINE:  if (type == TYPE_WATER || type == TYPE_FIRE) t->abInitNext += 10; else shown = FALSE; break;
    case ABILITY_WATER_COMPACTION:
        if (type == TYPE_WATER)
            t->abCounter |= FLAG_COMPACT;
        else
            shown = FALSE;
        break;
    case ABILITY_ANGER_POINT:
        if (hit->focoLost >= 10 && OncePerRound(ce, hit->target, ROUND_REACT))
            t->abNextPA = 1;
        else
            shown = FALSE;
        break;
    case ABILITY_DEFIANT:
        if ((hit->focoLost || hit->estabLost) && OncePerRound(ce, hit->target, ROUND_REACT))
            t->abNextPA = 1;
        else
            shown = FALSE;
        break;
    case ABILITY_COMPETITIVE:
        if ((hit->focoLost || hit->estabLost) && OncePerRound(ce, hit->target, ROUND_REACT))
        {
            CE_AddFoco(ce, hit->target, 10);
            t->abNextPA = 1;
        }
        else
        {
            shown = FALSE;
        }
        break;
    case ABILITY_CONTRARY:      // once per round, the loss turns into a gain
        if ((hit->focoLost || hit->estabLost) && OncePerRound(ce, hit->target, ROUND_REACT))
        {
            CE_AddFoco(ce, hit->target, 2 * hit->focoLost);
            CE_AddEstab(ce, hit->target, 2 * hit->estabLost);
        }
        else
        {
            shown = FALSE;
        }
        break;
    case ABILITY_MIRROR_ARMOR:
        if (hit->estabLost)
            CE_AddEstab(ce, hit->attacker, -hit->estabLost / 2);
        else
            shown = FALSE;
        break;
    case ABILITY_COTTON_DOWN:
        if (OncePerRound(ce, hit->target, ROUND_REACT))
        {
            for (i = 0; i < CE_PARTICIPANTS; i++)
                if (i != hit->target)
                    ce->p[i].abInitNext -= 5;
        }
        else
        {
            shown = FALSE;
        }
        break;
    case ABILITY_SAND_SPIT:
        CE_SetWeather(ce, CE_WEATHER_SAND, 8);
        Event(ce, r, hit->target, ab, CE_ABEV_WEATHER, CE_WEATHER_SAND);
        shown = FALSE;
        break;
    case ABILITY_INNARDS_OUT:
        if (hit->brokeCombo && OncePerContest(ce, hit->target))
            CE_AddFoco(ce, hit->attacker, -10);
        else
            shown = FALSE;
        break;
    case ABILITY_ARENA_TRAP:
        a->abInitNext -= 5;
        break;
    case ABILITY_EMERGENCY_EXIT:
        if (t->combo.active && t->combo.integrity == 1 && OncePerContest(ce, hit->target))
        {
            t->combo.active = FALSE;
            CE_AddFoco(ce, hit->target, 10);
        }
        else
        {
            shown = FALSE;
        }
        break;
    case ABILITY_WIMP_OUT:
        if (t->estab < 25 && OncePerContest(ce, hit->target))
        {
            t->combo.active = FALSE;
            CE_AddEstab(ce, hit->target, 15);
        }
        else
        {
            shown = FALSE;
        }
        break;
    case ABILITY_UNBURDEN:
        if (hit->brokeCombo)
            t->abInitNext += 10;
        else
            shown = FALSE;
        break;
    case ABILITY_COLOR_CHANGE:
        t->abAffinity = type;
        t->abTimer = 2;
        break;
    case ABILITY_AFTERMATH:     // the audience still reacts to the broken combo
        if (hit->brokeCombo && OncePerContest(ce, hit->target))
        {
            if (ce->audience < 4)
                ce->audience++;
        }
        else
        {
            shown = FALSE;
        }
        break;
    case ABILITY_SHADOW_TAG:    // the rival is caught: no initiative bonus next round
        a->abShadowed = TRUE;
        kind = CE_ABEV_RETALIATE;
        break;
    case ABILITY_EARLY_BIRD:
    case ABILITY_INNER_FOCUS:
        shown = FALSE;      // resolved with the foco loss and at the end of the round
        break;
    default:
        shown = FALSE;
        break;
    }
    if (shown)
        Event(ce, r, hit->target, ab, kind, hit->attacker);

    shown = TRUE;
    switch (atkAb)
    {
    case ABILITY_POISON_TOUCH:
        if (MoveMakesContact(move) && CE_Roll(ce, 2000))
            TryLightCondition(ce, r, hit->target);
        else
            shown = FALSE;
        break;
    case ABILITY_STENCH:
        if (IsPhysical(move) && CE_Roll(ce, 2000) && OncePerRound(ce, hit->attacker, ROUND_RANDOM))
            CE_AddFoco(ce, hit->target, -5);
        else
            shown = FALSE;
        break;
    case ABILITY_PRESSURE:
        if (t->combo.active && OncePerRound(ce, hit->attacker, ROUND_HIT))
            CE_AddFoco(ce, hit->target, -5);
        else
            shown = FALSE;
        break;
    case ABILITY_MOXIE:
        if (hit->brokeCombo)
            a->abInitNext += 5;
        else
            shown = FALSE;
        break;
    case ABILITY_PICKPOCKET:
        if (t->abInitNext > 0 && CE_Roll(ce, 3000))
            a->abInitNext += t->abInitNext;
        else
            shown = FALSE;
        break;
    default:
        shown = FALSE;
        break;
    }
    if (shown)
        Event(ce, r, hit->attacker, atkAb, CE_ABEV_PLAIN, 0);
}

s32 CEAb_NervGain(struct ContestEngine *ce, u8 target, u8 attacker, u16 move, s32 nerv)
{
    switch (Ab(ce, target))
    {
    case ABILITY_AROMA_VEIL:
        nerv /= 2;
        break;
    case ABILITY_OBLIVIOUS:     // provocations
        if (IsStatus(move))
            nerv /= 2;
        break;
    case ABILITY_FLOWER_VEIL:
        if (GetMoveType(ce->p[target].moves[ce->p[target].moveSlot]) == TYPE_GRASS && nerv <= 15)
            nerv = 0;
        break;
    case ABILITY_COMATOSE:
        nerv = 0;
        break;
    case ABILITY_UNAWARE:       // ignores up to 10 of the rival's pressure
        nerv -= 10;
        break;
    }
    if (ce->stage.surge && ce->stage.terrain == B_TERRAIN_MISTY)
        nerv -= 5;
    return max(0, nerv);
}

// ---------------------------------------------------------------- conditions
bool8 CEAb_BlocksCondition(struct ContestEngine *ce, struct CEActionReport *r, u8 target, u8 cond)
{
    u16 ab = Ab(ce, target);
    bool8 blocked = FALSE;
    switch (ab)
    {
    case ABILITY_LIMBER:        blocked = (cond == CE_COND_HESITACAO); break;
    case ABILITY_INSOMNIA:
    case ABILITY_SWEET_VEIL:    blocked = (cond == CE_COND_TORPOR); break;
    case ABILITY_VITAL_SPIRIT:
        blocked = (cond == CE_COND_TORPOR);
        if (blocked)
            CE_AddFoco(ce, target, 5);
        break;
    case ABILITY_IMMUNITY:
    case ABILITY_PASTEL_VEIL:   blocked = (cond == CE_COND_DESGASTE); break;
    case ABILITY_MAGMA_ARMOR:   blocked = (cond == CE_COND_RIGIDEZ); break;
    case ABILITY_WATER_VEIL:
    case ABILITY_WATER_BUBBLE:  blocked = (cond == CE_COND_EXAUSTAO); break;
    case ABILITY_OWN_TEMPO:     blocked = (cond == CE_COND_DESORIENTACAO); break;
    case ABILITY_SHIELD_DUST:   blocked = TRUE; break;
    case ABILITY_LEAF_GUARD:
        blocked = CEAb_WeatherActive(ce) && ce->stage.weather == CE_WEATHER_SUN;
        break;
    }
    if (blocked)
        Event(ce, r, target, ab, CE_ABEV_IMMUNE, 0);
    return blocked;
}

s32 CEAb_ConditionChance(struct ContestEngine *ce, u8 attacker, u8 target, s32 chance)
{
    switch (Ab(ce, attacker))
    {
    case ABILITY_SERENE_GRACE:
        chance = min(6000, chance + 1500);
        break;
    case ABILITY_COMPOUND_EYES:
        if (OncePerRound(ce, attacker, ROUND_RANDOM))
            chance = min(6000, chance + 1000);
        break;
    }
    switch (Ab(ce, target))
    {
    case ABILITY_WONDER_SKIN:
    case ABILITY_SYNCHRONIZE:
        chance /= 2;
        break;
    }
    return chance;
}

s32 CEAb_ResistanceFactor(const struct ContestEngine *ce, u8 attacker)
{
    return (Ab(ce, attacker) == ABILITY_CORROSION) ? 50 : 100;
}

bool8 CEAb_SkipsCondition(struct ContestEngine *ce, u8 attacker)
{
    return Ab(ce, attacker) == ABILITY_SHEER_FORCE;
}

bool8 CEAb_IgnoresConditionPenalty(const struct ContestEngine *ce, u8 who, u8 cond)
{
    return cond == CE_COND_DESGASTE && Ab(ce, who) == ABILITY_POISON_HEAL;
}

// ---------------------------------------------------------------- after each action
void CEAb_AfterAction(struct ContestEngine *ce, struct CEActionReport *r, u8 who)
{
    struct CEParticipant *p = &ce->p[who];
    u16 ab = Ab(ce, who), move = r->move;
    u8 type = GetMoveType(move);
    u32 i, k;

    switch (ab)
    {
    case ABILITY_PICKUP:
        if (!r->slip && CE_Roll(ce, 2000) && OncePerRound(ce, who, ROUND_RANDOM))
            CE_AddFoco(ce, who, 5);
        break;
    case ABILITY_HONEY_GATHER:
        if (!r->slip && CE_Roll(ce, 2000) && OncePerRound(ce, who, ROUND_RANDOM))
            CE_AddEstab(ce, who, 5);
        break;
    case ABILITY_REGENERATOR:
        if ((r->comboEvent == CE_COMBO_EVENT_ABANDONED || (r->comboEvent == CE_COMBO_EVENT_FINISHED && !p->combo.active))
         && OncePerRound(ce, who, ROUND_REACT))
            CE_AddEstab(ce, who, 10);
        break;
    case ABILITY_NATURAL_CURE:
        if (r->comboEvent == CE_COMBO_EVENT_FINISHED && HasCondition(p) && OncePerContest(ce, who))
        {
            RemoveOneCondition(p);
            Event(ce, r, who, ab, CE_ABEV_CURE, 0);
        }
        break;
    case ABILITY_MAGICIAN:  // borrows a rival's open sequence
        if (!r->slip && !p->combo.active && CE_Roll(ce, 3000))
        {
            for (i = 0; i < CE_PARTICIPANTS; i++)
            {
                if (i != who && ce->p[i].combo.active)
                {
                    p->combo = ce->p[i].combo;
                    p->combo.stage = 0;
                    p->combo.integrity = 1;
                    Event(ce, r, who, ab, CE_ABEV_PLAIN, 0);
                    break;
                }
            }
        }
        break;
    case ABILITY_PROTEAN:
    case ABILITY_LIBERO:
        p->abAffinity = type;
        break;
    }
    // a judge's strongest reaction prepares Battle Bond
    if (ab == ABILITY_BATTLE_BOND)
        for (k = 0; k < CE_JUDGES; k++)
            if (r->judgeReaction[k] >= 2)
                p->abCounter |= FLAG_BOND;

    // the others watch this action
    for (i = 0; i < CE_PARTICIPANTS; i++)
    {
        struct CEParticipant *o = &ce->p[i];
        u16 oab = Ab(ce, i);
        if (i == who)
            continue;
        switch (oab)
        {
        case ABILITY_DANCER:
            if (IsDanceMove(move) && OncePerContest(ce, i))
            {
                o->pa += r->paMove / 2;
                Event(ce, r, i, oab, CE_ABEV_REPEAT, move);
            }
            break;
        case ABILITY_MAGNET_PULL:
            if (type == TYPE_STEEL)
            {
                CE_AddFoco(ce, i, 5);
                o->abCounter |= FLAG_MAGNET;
            }
            break;
        case ABILITY_FLASH_FIRE:
            if (type == TYPE_FIRE && o->abCounter < 2)
                o->abCounter++;
            break;
        case ABILITY_RECEIVER:
            if (r->comboEvent == CE_COMBO_EVENT_FINISHED)
                CE_AddEstab(ce, i, 5);
            break;
        case ABILITY_POWER_OF_ALCHEMY:
            for (k = 0; k < CE_PARTICIPANTS; k++)
            {
                if (k != i && (r->brokenMask & (1 << k)) && IsCopyable(ce->p[k].ability) && CE_Roll(ce, 2000))
                {
                    o->abCopied = ce->p[k].ability;
                    o->abCopyRounds = 1;
                    Event(ce, r, i, oab, CE_ABEV_COPY, o->abCopied);
                    break;
                }
            }
            break;
        }
    }

    ce->lastCategoryMask |= 1 << GetMoveContestCategory(move);
    if (r->comboEvent == CE_COMBO_EVENT_FINISHED)
        ce->comboThisRound = TRUE;
}

// ---------------------------------------------------------------- end of the round
void CEAb_RoundEnd(struct ContestEngine *ce)
{
    u32 i;
    bool8 weather = CEAb_WeatherActive(ce);
    for (i = 0; i < CE_PARTICIPANTS; i++)
    {
        struct CEParticipant *p = &ce->p[i];
        u16 ab = Ab(ce, i);
        switch (ab)
        {
        case ABILITY_SHED_SKIN:
        case ABILITY_HEALER:
            if (HasCondition(p) && CE_Roll(ce, 2000))
                RemoveOneCondition(p);
            break;
        case ABILITY_HYDRATION:
            if (weather && ce->stage.weather == CE_WEATHER_RAIN)
                RemoveOneCondition(p);
            break;
        case ABILITY_MOODY:
        {
            u8 up = CE_Rand(ce, 3), down = (up + 1 + CE_Rand(ce, 2)) % 3;
            if (up == 0) CE_AddFoco(ce, i, 10); else if (up == 1) CE_AddEstab(ce, i, 10); else CE_AddNerv(ce, i, -10);
            if (down == 0) CE_AddFoco(ce, i, -5); else if (down == 1) CE_AddEstab(ce, i, -5); else CE_AddNerv(ce, i, 5);
            break;
        }
        case ABILITY_SPEED_BOOST:
            if (p->abUsedRound & ROUND_FOCO_LOST)
                p->abCounter = 0;
            else
                p->abCounter = min(15, p->abCounter + 5);
            break;
        case ABILITY_EARLY_BIRD:
            if (p->roundHitBy)
                CE_AddFoco(ce, i, 5);
            break;
        case ABILITY_ZEN_MODE:
            if (p->estab < 40)
                CE_AddNerv(ce, i, 5);
            break;
        case ABILITY_DISGUISE:
        case ABILITY_ICE_FACE:
            // comes back after rounds without interference
            if (p->abUsedContest)
            {
                p->abTimer = p->roundHitBy ? 0 : p->abTimer + 1;
                if (p->abTimer >= ((ab == ABILITY_DISGUISE) ? 3 : 2))
                {
                    p->abUsedContest = FALSE;
                    p->abTimer = 0;
                }
            }
            break;
        case ABILITY_PERISH_BODY:
            if (p->abTimer && --p->abTimer == 0)
            {
                u8 other = p->abCounter - 1;
                p->combo.active = FALSE;
                CE_AddFoco(ce, i, -5);
                if (other < CE_PARTICIPANTS)
                {
                    ce->p[other].combo.active = FALSE;
                    CE_AddFoco(ce, other, -5);
                }
            }
            break;
        case ABILITY_COLOR_CHANGE:
            if (p->abTimer && --p->abTimer == 0)
                p->abAffinity = 0xFF;
            break;
        }
        // the "lanche" of the item abilities: one recovery when Estabilidade is low
        if (p->abSnack == 1 && p->estab <= ((ab == ABILITY_GLUTTONY) ? 60 : 50))
        {
            switch (ab)
            {
            case ABILITY_GLUTTONY:      // eats early, +50%
                CE_AddEstab(ce, i, SNACK_ESTAB * 3 / 2);
                break;
            case ABILITY_RIPEN:         // double
                CE_AddEstab(ce, i, SNACK_ESTAB * 2);
                break;
            case ABILITY_CHEEK_POUCH:   // +10 more
                CE_AddEstab(ce, i, SNACK_ESTAB + 10);
                break;
            default:
                CE_AddEstab(ce, i, SNACK_ESTAB);
                break;
            }
            p->abSnack = 2;
            Event(ce, NULL, i, ab, CE_ABEV_SNACK, 0);
        }
        // Harvest: 30% to grow it back (always in the sun), once
        else if (p->abSnack == 2 && ab == ABILITY_HARVEST && !p->abUsedContest
              && ((weather && ce->stage.weather == CE_WEATHER_SUN) || CE_Roll(ce, 3000)))
        {
            p->abUsedContest = TRUE;
            p->abSnack = 1;
        }

        // the Grassy Surge field calms everybody
        if (ce->stage.surge && ce->stage.terrain == B_TERRAIN_GRASSY)
            CE_AddEstab(ce, i, 5);

        // timers that belong to the participant, whatever its current ability
        if (p->abCopyRounds)
            p->abCopyRounds--;
        if (p->ability == ABILITY_IMPOSTER && p->abTimer && --p->abTimer == 0)
            memcpy(p->feat, p->abImposterFeat, sizeof(p->feat));
        if (p->abSuppressed)
            p->abSuppressed--;
        if (p->abDisabledMove != 0xFF)
            p->abDisabledMove = (p->abDisabledMove & 0x80) ? (p->abDisabledMove & 0x7F) : 0xFF;
        if (p->abLocked)
            p->abLocked = (p->abLocked == 1) ? 2 : 0;
    }
}
