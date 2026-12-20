// Motor de Concursos - Held Items (guia master v14, "Catálogo de Held Items", Gen 2-8).
//
// Every held item of the catalogue has its Contest effect here, resolved by trigger, in the guide's order:
// validate item/species and move -> trigger -> cost/consumption -> interference and defence -> judges
// -> PA -> duration/state. Global limits (sec. 7):
//   - items give at most +2 PA per action (IT_PA_CAP), on top of the other modifiers
//   - consumables act once per Contest; "once per battle" effects act once per Contest
//   - species items work only for their official users (base species)
//   - Klutz ignores the item; Unnerve on stage keeps the Berries uneaten
//   - weather and terrain extended by an item last at most 4 rounds (16 actions)
//   - an item never creates a combo: finishing bonuses need a chain registered by the engine
//   - Lucky Egg, Exp. Share and Amulet Coin are neutral (progression items must not touch the judging)
// Adaptations to this engine (it has no intents nor target choice):
//   "preparação" = a move that opens a combo (START), "manutenção/finalização" = a move that continues it
//   (COMBO), "impacto" = a physical move, "precisão" = high critical ratio, never-miss or slicing moves,
//   "contenção" = binding moves, "deslocamento" = priority or turn-order moves.
//   Choice items lock the category (or the special moves) of the first move shown.
//   Eviolite's "+10 initial Estabilidade" is a 10-point cover, since everybody starts at 100.
//   Power Herb releases a two-turn move at once (+1 PA, once). Shed Shell frees a disabled or locked move;
//   Smoke Ball cancels one round of initiative penalties; Eject Button moves its holder after its attacker.
//   Grip Claw and Binding Band act on binding moves; Ring Target makes interference land 10% harder.
#include "global.h"
#include "contest.h"
#include "contest_effect.h"
#include "contest_engine.h"
#include "contest_engine_abilities.h"
#include "contest_engine_items.h"
#include "battle_main.h"
#include "berry.h"
#include "item.h"
#include "move.h"
#include "pokeblock.h"
#include "pokemon.h"
#include "constants/abilities.h"
#include "constants/battle.h"
#include "constants/battle_move_effects.h"
#include "constants/berry.h"
#include "constants/hold_effects.h"
#include "constants/items.h"
#include "constants/moves.h"

#define IT_PA           100     // +1 PA
#define IT_PA_CAP       200     // +2 PA per action, from the item
#define IT_STAGE_MAX    16      // weather and terrain: at most 4 rounds
#define IT_ANY_TYPE     NUMBER_OF_MON_TYPES
#define IT_GRASS_WATER  (NUMBER_OF_MON_TYPES + 1)
#define IT_PHYSICAL     (NUMBER_OF_MON_TYPES + 2)

// itSure
#define SURE_NO_SLIP    (1 << 0)    // Micle
#define SURE_COMBO      (1 << 1)    // Lansat

// itUsed
#define IT_USED_CONSUMED    (1 << 0)
#define IT_USED_ONCE        (1 << 1)    // the item's once-per-Contest effect
#define IT_USED_FIRST       (1 << 2)    // the first eligible move already had its bonus (scarves, Choice...)
#define IT_USED_FIRST2      (1 << 3)    // a second "first" (Sharp Beak's initiative, Quick Powder)
#define IT_USED_HARVEST     (1 << 4)    // Harvest grew the Berry back
#define IT_USED_ONCE2       (1 << 5)

// itRound
#define IT_ROUND_RANDOM     (1 << 0)
#define IT_ROUND_QUICK      (1 << 1)    // Quick Claw fired this round
#define IT_ROUND_DEFENCE    (1 << 2)
#define IT_ROUND_SHOWN      (1 << 3)    // the round's initiative message was shown
#define IT_ROUND_SMOKE      (1 << 4)
#define IT_ROUND_EJECT      (1 << 5)

// ---------------------------------------------------------------- helpers
static u16 HeldItem(const struct ContestEngine *ce, u8 who)
{
    const struct CEParticipant *p = &ce->p[who];
    if (p->item == ITEM_NONE || (p->itUsed & IT_USED_CONSUMED))
        return ITEM_NONE;
    if (CE_GetAbility(ce, who) == ABILITY_KLUTZ)
        return ITEM_NONE;
    return p->item;
}

u16 CE_GetItem(const struct ContestEngine *ce, u8 who)
{
    return HeldItem(ce, who);
}

static void Event(struct ContestEngine *ce, struct CEActionReport *r, u8 who, u8 line, u8 rival)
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
    e->kind = CE_ABEV_ITEM;
    e->ability = ce->p[who].item;
    e->arg = line | (rival << 8);
}

static bool8 IsBerry(u16 item)
{
    return item >= FIRST_BERRY_INDEX && item <= LAST_BERRY_INDEX;
}

// a rival with Unnerve keeps the Berries uneaten
static bool8 CanEat(const struct ContestEngine *ce, u8 who)
{
    u32 i;
    for (i = 0; i < CE_PARTICIPANTS; i++)
    {
        u16 ab = CE_GetAbility(ce, i);
        if (i != who && (ab == ABILITY_UNNERVE || ab == ABILITY_AS_ONE_ICE_RIDER || ab == ABILITY_AS_ONE_SHADOW_RIDER))
            return FALSE;
    }
    return TRUE;
}

static void Consume(struct ContestEngine *ce, u8 who)
{
    struct CEParticipant *p = &ce->p[who];
    p->itUsed |= IT_USED_CONSUMED;
    if (CE_GetAbility(ce, who) == ABILITY_UNBURDEN)     // lighter: quicker next round
        p->abInitNext += 10;
}

static bool8 Once(struct CEParticipant *p, u16 flag)
{
    if (p->itUsed & flag)
        return FALSE;
    p->itUsed |= flag;
    return TRUE;
}

static bool8 OncePerRound(struct CEParticipant *p, u8 flag)
{
    if (p->itRound & flag)
        return FALSE;
    p->itRound |= flag;
    return TRUE;
}

static bool8 IsBaseSpecies(const struct CEParticipant *p, u16 species)
{
    return GET_BASE_SPECIES_ID(p->species) == species;
}

static bool8 IsPhysical(u16 move)   { return GetMoveCategory(move) == DAMAGE_CATEGORY_PHYSICAL; }
static bool8 IsSpecial(u16 move)    { return GetMoveCategory(move) == DAMAGE_CATEGORY_SPECIAL; }
static bool8 IsStatus(u16 move)     { return GetMoveCategory(move) == DAMAGE_CATEGORY_STATUS; }

static bool8 IsPrecision(u16 move)
{
    return GetMoveCriticalHitStage(move) > 0 || MoveAlwaysCrits(move) || GetMoveAccuracy(move) == 0 || IsSlicingMove(move);
}

static bool8 IsSpread(u16 move)
{
    switch (GetMoveTarget(move))
    {
    case TARGET_BOTH:
    case TARGET_FOES_AND_ALLY:
    case TARGET_ALL_BATTLERS:
    case TARGET_OPPONENTS_FIELD:
        return TRUE;
    default:
        return FALSE;
    }
}

static bool8 IsTwoTurn(u16 move)
{
    switch (GetMoveEffect(move))
    {
    case EFFECT_TWO_TURNS_ATTACK:
    case EFFECT_SOLAR_BEAM:
    case EFFECT_SEMI_INVULNERABLE:
    case EFFECT_GEOMANCY:
    case EFFECT_SKY_DROP:
        return TRUE;
    default:
        return FALSE;
    }
}

static bool8 IsBinding(u16 move)
{
    switch (move)
    {
    case MOVE_WRAP:
    case MOVE_BIND:
    case MOVE_CLAMP:
    case MOVE_FIRE_SPIN:
    case MOVE_WHIRLPOOL:
    case MOVE_SAND_TOMB:
    case MOVE_MAGMA_STORM:
    case MOVE_INFESTATION:
    case MOVE_SNAP_TRAP:
    case MOVE_THUNDER_CAGE:
        return TRUE;
    default:
        return FALSE;
    }
}

static bool8 IsAroma(u16 move)
{
    switch (move)
    {
    case MOVE_SWEET_SCENT:
    case MOVE_AROMATHERAPY:
    case MOVE_AROMATIC_MIST:
    case MOVE_FLORAL_HEALING:
        return TRUE;
    default:
        return IsHealingMove(move);
    }
}

static bool8 IsDisplacing(u16 move)
{
    return GetMovePriority(move) > 0
        || gContestEffects[GetMoveContestEffect(move)].effectType == CONTEST_EFFECT_TYPE_TURN_ORDER;
}

static u8 MoveType(const struct ContestEngine *ce, u8 who, u16 move)
{
    return CEAb_MoveType(ce, who, move, GetMoveType(move));
}

static bool8 JudgeIsBold(const struct ContestEngine *ce)
{
    u32 j;
    if (!(ce->features & CE_FEAT_TEMPERAMENT))
        return FALSE;
    for (j = 0; j < CE_JUDGES; j++)
        if (ce->judges[j].temperament == CE_TEMP_OUSADO)
            return TRUE;
    return FALSE;
}

static bool8 JudgeLiked(const struct CEActionReport *r)
{
    u32 j;
    for (j = 0; j < CE_JUDGES; j++)
        if (r->judgeReaction[j] > 0)
            return TRUE;
    return FALSE;
}

// a rival that performs after the actor in this round, else the one just before it
static u8 NearRival(const struct ContestEngine *ce)
{
    if (ce->nextActor + 1 < CE_PARTICIPANTS)
        return ce->order[ce->nextActor + 1];
    if (ce->nextActor > 0)
        return ce->order[ce->nextActor - 1];
    return 0xFF;
}

// the five Contest Scarves: one category each
static u8 ScarfCategory(u16 item)
{
    switch (item)
    {
    case ITEM_RED_SCARF:    return CONTEST_CATEGORY_COOL;
    case ITEM_BLUE_SCARF:   return CONTEST_CATEGORY_BEAUTY;
    case ITEM_PINK_SCARF:   return CONTEST_CATEGORY_CUTE;
    case ITEM_GREEN_SCARF:  return CONTEST_CATEGORY_SMART;
    case ITEM_YELLOW_SCARF: return CONTEST_CATEGORY_TOUGH;
    }
    return CONTEST_CATEGORIES_COUNT;
}

// the type items of section 2: +1 PA on their type
static const u16 sTypeItems[][2] =
{
    {ITEM_CHARCOAL,       TYPE_FIRE},
    {ITEM_MYSTIC_WATER,   TYPE_WATER},
    {ITEM_MAGNET,         TYPE_ELECTRIC},
    {ITEM_MIRACLE_SEED,   TYPE_GRASS},
    {ITEM_NEVER_MELT_ICE, TYPE_ICE},
    {ITEM_BLACK_BELT,     TYPE_FIGHTING},
    {ITEM_POISON_BARB,    TYPE_POISON},
    {ITEM_SOFT_SAND,      TYPE_GROUND},
    {ITEM_SHARP_BEAK,     TYPE_FLYING},
    {ITEM_TWISTED_SPOON,  TYPE_PSYCHIC},
    {ITEM_SILVER_POWDER,  TYPE_BUG},
    {ITEM_HARD_STONE,     TYPE_ROCK},
    {ITEM_SPELL_TAG,      TYPE_GHOST},
    {ITEM_DRAGON_FANG,    TYPE_DRAGON},
    {ITEM_BLACK_GLASSES,  TYPE_DARK},
    {ITEM_METAL_COAT,     TYPE_STEEL},
    {ITEM_SILK_SCARF,     TYPE_NORMAL},
};

static u8 TypeOfTypeItem(u16 item)
{
    u32 i;
    for (i = 0; i < ARRAY_COUNT(sTypeItems); i++)
        if (sTypeItems[i][0] == item)
            return sTypeItems[i][1];
    return IT_ANY_TYPE;
}

// The PA an item gives a move with no side effect and no state: the type and species items.
// Shared by the appeal and by the AI, which plays to its item.
static s32 PlainBonus(const struct ContestEngine *ce, u8 who, u16 move)
{
    const struct CEParticipant *p = &ce->p[who];
    u16 item = HeldItem(ce, who);
    u8 type = MoveType(ce, who, move);
    if (item == ITEM_NONE)
        return 0;
    if (TypeOfTypeItem(item) != IT_ANY_TYPE)
    {
        if (TypeOfTypeItem(item) != type)
            return 0;
        if (item == ITEM_BLACK_BELT && !IsPhysical(move))
            return 0;
        // Never-Melt Ice loses its bonus when a Fire move came right before
        if (item == ITEM_NEVER_MELT_ICE && p->lastMove != MOVE_NONE && GetMoveType(p->lastMove) == TYPE_FIRE)
            return 0;
        return IT_PA;
    }
    switch (item)
    {
    case ITEM_ODD_INCENSE:
        return (type == TYPE_PSYCHIC) ? IT_PA : 0;
    case ITEM_ROSE_INCENSE:
        return (type == TYPE_GRASS || GetMoveContestCategory(move) == CONTEST_CATEGORY_BEAUTY) ? IT_PA : 0;
    case ITEM_FULL_INCENSE:
        return IsAroma(move) ? IT_PA : 0;
    case ITEM_IRON_BALL:
        return IsPhysical(move) ? IT_PA : 0;
    case ITEM_LIGHT_BALL:
        return (IsBaseSpecies(p, SPECIES_PIKACHU) && type == TYPE_ELECTRIC) ? IT_PA : 0;
    case ITEM_LEEK:
        return ((IsBaseSpecies(p, SPECIES_FARFETCHD) || IsBaseSpecies(p, SPECIES_SIRFETCHD)) && IsPrecision(move)) ? IT_PA : 0;
    case ITEM_THICK_CLUB:
        return ((IsBaseSpecies(p, SPECIES_CUBONE) || IsBaseSpecies(p, SPECIES_MAROWAK)) && IsPhysical(move)) ? IT_PA : 0;
    case ITEM_DEEP_SEA_SCALE:
        return (IsBaseSpecies(p, SPECIES_CLAMPERL) && (type == TYPE_WATER || IsStatus(move))) ? IT_PA : 0;
    case ITEM_DEEP_SEA_TOOTH:
        return (IsBaseSpecies(p, SPECIES_CLAMPERL) && !IsStatus(move)) ? IT_PA : 0;
    case ITEM_SOUL_DEW:
        return ((IsBaseSpecies(p, SPECIES_LATIAS) || IsBaseSpecies(p, SPECIES_LATIOS)) && (type == TYPE_PSYCHIC || type == TYPE_DRAGON)) ? IT_PA : 0;
    case ITEM_ADAMANT_ORB:
        return (IsBaseSpecies(p, SPECIES_DIALGA) && (type == TYPE_STEEL || type == TYPE_DRAGON)) ? IT_PA : 0;
    case ITEM_LUSTROUS_ORB:
        return (IsBaseSpecies(p, SPECIES_PALKIA) && (type == TYPE_WATER || type == TYPE_DRAGON)) ? IT_PA : 0;
    case ITEM_GRISEOUS_ORB:
        return (IsBaseSpecies(p, SPECIES_GIRATINA) && (type == TYPE_GHOST || type == TYPE_DRAGON)) ? IT_PA : 0;
    }
    return 0;
}

// Wiki and Aguav taste bad to some Natures (the battle's confusion Berries)
static bool8 DislikesBerry(const struct CEParticipant *p, u16 item)
{
    const struct NatureInfo *n = &gNaturesInfo[p->nature];
    if (n->statUp == n->statDown)
        return FALSE;
    if (item == ITEM_WIKI_BERRY)
        return n->statDown == STAT_SPATK;
    if (item == ITEM_AGUAV_BERRY)
        return n->statDown == STAT_SPDEF;
    return FALSE;
}

// ---------------------------------------------------------------- Berries
// a Berry recovery, with what the "lanche" abilities change
static s32 BerryAmount(const struct ContestEngine *ce, u8 who, s32 amount)
{
    if (CE_GetAbility(ce, who) == ABILITY_RIPEN)
        amount *= 2;
    return amount;
}

static s32 PinchLine(const struct ContestEngine *ce, u8 who, s32 line, bool8 below)
{
    // Gluttony eats earlier
    if (CE_GetAbility(ce, who) == ABILITY_GLUTTONY)
        return below ? line + 10 : line - 10;
    return line;
}

static void AteBerryVs(struct ContestEngine *ce, struct CEActionReport *r, u8 who, u8 line, u8 rival)
{
    if (CE_GetAbility(ce, who) == ABILITY_CHEEK_POUCH)
        CE_AddEstab(ce, who, 10);
    Event(ce, r, who, line, rival);
    Consume(ce, who);
}

static void AteBerry(struct ContestEngine *ce, struct CEActionReport *r, u8 who, u8 line)
{
    AteBerryVs(ce, r, who, line, 0);
}

#define PINCH_CONFIDENCE 25

static void PinchBerry(struct ContestEngine *ce, struct CEActionReport *r, u8 who, u16 item)
{
    struct CEParticipant *p = &ce->p[who];
    u8 line = CE_ITL_NONE;
    s32 mult = 1;
    if (item == ITEM_STARF_BERRY)     // one of the three, twice as much
    {
        static const u16 sStarf[] = { ITEM_GANLON_BERRY, ITEM_PETAYA_BERRY, ITEM_APICOT_BERRY };
        item = sStarf[CE_Rand(ce, ARRAY_COUNT(sStarf))];
        mult = 2;
    }
    switch (item)
    {
    case ITEM_LIECHI_BERRY:     // Attack: the next physical move shines
        p->itNextPA = 1;
        p->itNextType = IT_PHYSICAL;
        line = CE_ITL_POWER;
        break;
    case ITEM_GANLON_BERRY:     // Defense
        CE_AddEstab(ce, who, BerryAmount(ce, who, 15) * mult);
        line = CE_ITL_ESTAB;
        break;
    case ITEM_SALAC_BERRY:      // Speed: in front next round
        p->itInitNext += BerryAmount(ce, who, 10);
        line = CE_ITL_FAST;
        break;
    case ITEM_PETAYA_BERRY:     // Sp. Attack
        CE_AddFoco(ce, who, BerryAmount(ce, who, 15) * mult);
        line = CE_ITL_FOCO;
        break;
    case ITEM_APICOT_BERRY:     // Sp. Defense
        CE_AddNerv(ce, who, -BerryAmount(ce, who, 15) * mult);
        line = CE_ITL_CALM;
        break;
    case ITEM_LANSAT_BERRY:     // critical hits: the next continuation cannot lose the thread
        p->itSure |= SURE_COMBO;
        line = CE_ITL_SURE;
        break;
    case ITEM_MICLE_BERRY:      // accuracy: the next action cannot slip
        p->itSure |= SURE_NO_SLIP;
        line = CE_ITL_SURE;
        break;
    case ITEM_CUSTAP_BERRY:     // moves first next round
        p->itInitNext += 20;
        line = CE_ITL_FAST;
        break;
    }
    AteBerry(ce, r, who, line);
}

// the pinch Berries, checked whenever a value may have dropped
static void CheckBerries(struct ContestEngine *ce, struct CEActionReport *r, u8 who)
{
    struct CEParticipant *p = &ce->p[who];
    u16 item = HeldItem(ce, who);
    if (!IsBerry(item) || !CanEat(ce, who))
        return;
    switch (item)
    {
    case ITEM_SITRUS_BERRY:
        if (p->estab < PinchLine(ce, who, 40, TRUE))
        {
            CE_AddEstab(ce, who, BerryAmount(ce, who, 15));
            AteBerry(ce, r, who, CE_ITL_ESTAB);
        }
        break;
    case ITEM_ORAN_BERRY:
        if (p->foco < PinchLine(ce, who, 50, TRUE))
        {
            CE_AddFoco(ce, who, BerryAmount(ce, who, 10));
            AteBerry(ce, r, who, CE_ITL_FOCO);
        }
        break;
    case ITEM_WIKI_BERRY:
        if (p->nerv >= PinchLine(ce, who, 60, FALSE))
        {
            CE_AddNerv(ce, who, -BerryAmount(ce, who, DislikesBerry(p, item) ? 5 : 10));
            AteBerry(ce, r, who, CE_ITL_CALM);
        }
        break;
    case ITEM_FIGY_BERRY:
        if (p->foco <= PinchLine(ce, who, 30, TRUE))
        {
            CE_AddFoco(ce, who, BerryAmount(ce, who, 15));
            CE_AddNerv(ce, who, 5);
            AteBerry(ce, r, who, CE_ITL_FOCO);
        }
        break;
    case ITEM_AGUAV_BERRY:
        if (p->estab <= PinchLine(ce, who, 30, TRUE))
        {
            CE_AddEstab(ce, who, BerryAmount(ce, who, 15));
            if (DislikesBerry(p, item))
                CE_AddNerv(ce, who, 5);
            AteBerry(ce, r, who, CE_ITL_ESTAB);
        }
        break;
    // the battle's pinch Berries: when the Confianca bar drops to a quarter
    case ITEM_LIECHI_BERRY:
    case ITEM_GANLON_BERRY:
    case ITEM_SALAC_BERRY:
    case ITEM_PETAYA_BERRY:
    case ITEM_APICOT_BERRY:
    case ITEM_LANSAT_BERRY:
    case ITEM_STARF_BERRY:
    case ITEM_MICLE_BERRY:
    case ITEM_CUSTAP_BERRY:
        if (CE_GetConfidence(ce, who) < PinchLine(ce, who, PINCH_CONFIDENCE, TRUE))
            PinchBerry(ce, r, who, item);
        break;
    }
}

// the condition Berries, Lum and Mental Herb: right after a condition sticks
static void CheckConditionCures(struct ContestEngine *ce, struct CEActionReport *r, u8 who)
{
    struct CEParticipant *p = &ce->p[who];
    u16 item = HeldItem(ce, who);
    u8 cond = CE_COND_NONE;
    u32 k;
    switch (item)
    {
    case ITEM_CHESTO_BERRY: cond = CE_COND_TORPOR; break;
    case ITEM_PERSIM_BERRY: cond = CE_COND_DESORIENTACAO; break;
    case ITEM_PECHA_BERRY:  cond = CE_COND_DESGASTE; break;
    case ITEM_RAWST_BERRY:  cond = CE_COND_EXAUSTAO; break;
    case ITEM_ASPEAR_BERRY: cond = CE_COND_RIGIDEZ; break;
    case ITEM_CHERI_BERRY:  cond = CE_COND_HESITACAO; break;
    case ITEM_MENTAL_HERB:  cond = CE_COND_DESORIENTACAO; break;
    case ITEM_LUM_BERRY:
        for (k = 1; k < CE_COND_COUNT; k++)
            if (p->cond[k].level)
                cond = k;
        break;
    default:
        return;
    }
    if (cond == CE_COND_NONE || !p->cond[cond].level || (IsBerry(item) && !CanEat(ce, who)))
        return;
    p->cond[cond].level = 0;
    p->cond[cond].actionsLeft = 0;
    switch (item)
    {
    case ITEM_CHESTO_BERRY:
    case ITEM_PECHA_BERRY:
        CE_AddFoco(ce, who, BerryAmount(ce, who, 5));
        break;
    case ITEM_PERSIM_BERRY:
    case ITEM_ASPEAR_BERRY:
        CE_AddEstab(ce, who, BerryAmount(ce, who, 5));
        break;
    case ITEM_RAWST_BERRY:
        CE_AddNerv(ce, who, -BerryAmount(ce, who, 5));
        break;
    case ITEM_CHERI_BERRY:
        p->itInitNext += 5;
        break;
    case ITEM_MENTAL_HERB:
        CE_AddNerv(ce, who, -10);
        break;
    }
    if (IsBerry(item))
    {
        AteBerry(ce, r, who, CE_ITL_CURE);
    }
    else
    {
        Event(ce, r, who, CE_ITL_CURE, 0);
        Consume(ce, who);
    }
}

// the flavour a Berry tastes most of: Spicy-Cool, Dry-Beauty, Sweet-Cute, Bitter-Smart, Sour-Tough
static u8 BerryCategory(u16 item)
{
    const struct BerryInfo *b = GetBerryInfo(ItemIdToBerryType(item));
    u8 v[FLAVOR_COUNT] = { b->spicy, b->dry, b->sweet, b->bitter, b->sour };
    u32 i, best = 0;
    for (i = 1; i < FLAVOR_COUNT; i++)
        if (v[i] > v[best])
            best = i;
    return best;
}

// Enigma: an interference of a type its own types fear
static bool8 IsSuperEffective(const struct CEParticipant *p, u8 type)
{
    u8 t1 = gSpeciesInfo[p->species].types[0], t2 = gSpeciesInfo[p->species].types[1];
    u32 mod = gTypeEffectivenessTable[type][t1];
    if (t2 != t1)
        mod = mod * gTypeEffectivenessTable[type][t2] / UQ_4_12(1.0);
    return mod > UQ_4_12(1.0);
}

// ---------------------------------------------------------------- the rivals' items
// The rivals' data has no item: from Super rank on they carry one, chosen by their personality
// among the items that suit their set (the species item first).
static const u16 sTypeBoosters[NUMBER_OF_MON_TYPES] =
{
    [TYPE_NORMAL] = ITEM_SILK_SCARF,       [TYPE_FIGHTING] = ITEM_BLACK_BELT, [TYPE_FLYING] = ITEM_SHARP_BEAK,
    [TYPE_POISON] = ITEM_POISON_BARB,      [TYPE_GROUND] = ITEM_SOFT_SAND,    [TYPE_ROCK] = ITEM_HARD_STONE,
    [TYPE_BUG] = ITEM_SILVER_POWDER,       [TYPE_GHOST] = ITEM_SPELL_TAG,     [TYPE_STEEL] = ITEM_METAL_COAT,
    [TYPE_FIRE] = ITEM_CHARCOAL,           [TYPE_WATER] = ITEM_MYSTIC_WATER,  [TYPE_GRASS] = ITEM_MIRACLE_SEED,
    [TYPE_ELECTRIC] = ITEM_MAGNET,         [TYPE_PSYCHIC] = ITEM_TWISTED_SPOON, [TYPE_ICE] = ITEM_NEVER_MELT_ICE,
    [TYPE_DRAGON] = ITEM_DRAGON_FANG,      [TYPE_DARK] = ITEM_BLACK_GLASSES,
};

static const u16 sCategoryScarves[CONTEST_CATEGORIES_COUNT] =
{
    ITEM_RED_SCARF, ITEM_BLUE_SCARF, ITEM_PINK_SCARF, ITEM_GREEN_SCARF, ITEM_YELLOW_SCARF,
};

u16 CEIt_ChooseRivalItem(const struct ContestEngine *ce, u8 who)
{
    const struct CEParticipant *p = &ce->p[who];
    u32 pick = (p->personality >> 8) % 6, i;
    u16 species = GET_BASE_SPECIES_ID(p->species), best = MOVE_NONE;
    if (ce->rank < CONTEST_RANK_SUPER || (ce->rank == CONTEST_RANK_SUPER && (p->personality & 2)))
        return ITEM_NONE;
    switch (species)
    {
    case SPECIES_PIKACHU:   return ITEM_LIGHT_BALL;
    case SPECIES_FARFETCHD:
    case SPECIES_SIRFETCHD: return ITEM_LEEK;
    case SPECIES_CUBONE:
    case SPECIES_MAROWAK:   return ITEM_THICK_CLUB;
    case SPECIES_CHANSEY:   return ITEM_LUCKY_PUNCH;
    case SPECIES_CLAMPERL:  return ITEM_DEEP_SEA_SCALE;
    case SPECIES_DITTO:     return ITEM_QUICK_POWDER;
    case SPECIES_LATIAS:
    case SPECIES_LATIOS:    return ITEM_SOUL_DEW;
    }
    switch (pick)
    {
    case 0:
        for (i = 0; i < MAX_MON_MOVES; i++)
            if (p->moves[i] != MOVE_NONE && (best == MOVE_NONE || CE_GetPABase(p->moves[i]) > CE_GetPABase(best)))
                best = p->moves[i];
        if (best != MOVE_NONE && GetMoveType(best) < NUMBER_OF_MON_TYPES && sTypeBoosters[GetMoveType(best)] != ITEM_NONE)
            return sTypeBoosters[GetMoveType(best)];
        return ITEM_SITRUS_BERRY;
    case 1: return sCategoryScarves[ce->category];
    case 2:     // a Berry: Sitrus, Lum, a pinch Berry or one that tastes of the Contest's category
    {
        static const u16 sFlavour[CONTEST_CATEGORIES_COUNT] = { ITEM_SPELON_BERRY, ITEM_PAMTRE_BERRY, ITEM_WATMEL_BERRY, ITEM_DURIN_BERRY, ITEM_BELUE_BERRY };
        switch ((p->personality >> 16) % 4)
        {
        case 0:  return ITEM_SITRUS_BERRY;
        case 1:  return ITEM_LUM_BERRY;
        case 2:  return ITEM_PETAYA_BERRY;
        default: return sFlavour[ce->category];
        }
    }
    case 3: return ITEM_LEFTOVERS;
    case 4: return ITEM_QUICK_CLAW;
    default: return (ce->rank >= CONTEST_RANK_MASTER) ? ITEM_LIFE_ORB : ITEM_SHELL_BELL;
    }
}

// ---------------------------------------------------------------- start of the Contest
static bool8 CanEvolve(u16 species)
{
    const struct Evolution *evo = GetSpeciesEvolutions(species);
    return evo != NULL && evo[0].method != EVOLUTIONS_END;
}

void CEIt_ContestStart(struct ContestEngine *ce)
{
    u32 i;
    for (i = 0; i < CE_PARTICIPANTS; i++)
    {
        struct CEParticipant *p = &ce->p[i];
        u16 item = HeldItem(ce, i);
        p->itNextType = IT_ANY_TYPE;
        // a real Berry takes the place of the "lanche" of the item abilities
        if (IsBerry(item))
            p->abSnack = 0;
        if (item == ITEM_EVIOLITE && CanEvolve(p->species))
            p->itBuffer = 10;
    }
}

// ---------------------------------------------------------------- start of the round and initiative
void CEIt_RoundStart(struct ContestEngine *ce)
{
    u32 i;
    for (i = 0; i < CE_PARTICIPANTS; i++)
    {
        ce->p[i].itRound = 0;
        ce->p[i].itSlipRound = FALSE;
    }
}

s32 CEIt_Initiative(struct ContestEngine *ce, u8 who)
{
    struct CEParticipant *p = &ce->p[who];
    u16 item = HeldItem(ce, who), move = p->moves[p->moveSlot];
    s32 bonus = p->itInitNext;
    p->itInitNext = 0;
    switch (item)
    {
    case ITEM_QUICK_CLAW:
        if (CE_Roll(ce, 2000))
        {
            bonus += 15;
            p->itRound |= IT_ROUND_QUICK;
            if (p->itQuickLast)     // twice in a row: rushed
                CE_AddEstab(ce, who, -5);
            p->itQuickLast = TRUE;
        }
        else
        {
            p->itQuickLast = FALSE;
        }
        break;
    case ITEM_LAX_INCENSE:
    case ITEM_FULL_INCENSE:
    case ITEM_HARD_STONE:
    case ITEM_POWER_WEIGHT:
    case ITEM_POWER_ANKLET:
        bonus -= 5;
        break;
    case ITEM_IRON_BALL:
    case ITEM_MACHO_BRACE:
        bonus -= 10;
        break;
    case ITEM_CHOICE_SCARF:
        if (p->itChoice && p->itChoice == GetMoveContestCategory(move) + 1)
            bonus += 10;
        break;
    case ITEM_SHARP_BEAK:
        if (MoveType(ce, who, move) == TYPE_FLYING && Once(p, IT_USED_FIRST2))
            bonus += 5;
        break;
    case ITEM_QUICK_POWDER:
        if (IsBaseSpecies(p, SPECIES_DITTO) && Once(p, IT_USED_FIRST2))
        {
            bonus += 10;
            p->itRound |= IT_ROUND_QUICK;
        }
        break;
    case ITEM_SMOKE_BALL:   // once: a round without initiative penalties
    {
        s32 penalty = 0;
        if (p->initNext < 0)
            penalty -= p->initNext;
        if (p->cond[CE_COND_HESITACAO].level)
            penalty += 10;
        if (p->cond[CE_COND_TORPOR].level)
            penalty += 5;
        if (penalty > 0 && Once(p, IT_USED_ONCE))
        {
            bonus += penalty;
            p->itRound |= IT_ROUND_SMOKE;
        }
        break;
    }
    }
    return bonus;
}

// Lagging Tail performs last; Eject Button moves its holder right after the rival that pressed it
void CEIt_OrderLast(struct ContestEngine *ce)
{
    u32 i, k;
    for (i = 0; i < CE_PARTICIPANTS; i++)
    {
        struct CEParticipant *p = &ce->p[i];
        u8 pos = 0xFF, after = 0xFF;
        for (k = 0; k < CE_PARTICIPANTS; k++)
        {
            if (ce->order[k] == i)
                pos = k;
            if (p->itEjectAfter && ce->order[k] == p->itEjectAfter - 1)
                after = k;
        }
        if (p->itEjectAfter && after != 0xFF && pos < after)
        {
            for (k = pos; k < after; k++)
                ce->order[k] = ce->order[k + 1];
            ce->order[after] = i;
            p->itRound |= IT_ROUND_EJECT;
        }
        p->itEjectAfter = 0;
    }
    for (i = 0; i < CE_PARTICIPANTS; i++)
    {
        u8 who = ce->order[i];
        if (HeldItem(ce, who) == ITEM_LAGGING_TAIL)
        {
            for (k = i; k + 1 < CE_PARTICIPANTS; k++)
                ce->order[k] = ce->order[k + 1];
            ce->order[CE_PARTICIPANTS - 1] = who;
            break;
        }
    }
}

// the actor walks on stage: what its item did to the order of this round
void CEIt_ActionStart(struct ContestEngine *ce, struct CEActionReport *r, u8 who)
{
    struct CEParticipant *p = &ce->p[who];
    u32 i;
    for (i = 0; i < CE_PARTICIPANTS; i++)
        ce->p[i].itBlockCond = FALSE;
    if (!OncePerRound(p, IT_ROUND_SHOWN))
        return;
    if (p->itRound & IT_ROUND_QUICK)
        Event(ce, r, who, CE_ITL_FAST, 0);
    else if (HeldItem(ce, who) == ITEM_LAGGING_TAIL)
        Event(ce, r, who, CE_ITL_LAST, 0);
    else if (p->itRound & IT_ROUND_SMOKE)
        Event(ce, r, who, CE_ITL_FREE, 0);
    else if ((p->itRound & IT_ROUND_EJECT) && p->item == ITEM_EJECT_BUTTON)
        Event(ce, r, who, CE_ITL_LAST, 0);
}

// ---------------------------------------------------------------- execution
s32 CEIt_SlipChance(const struct ContestEngine *ce, u8 who, u16 move, s32 chance)
{
    // Protective Pads: contact moves carry no risk penalty
    if (HeldItem(ce, who) == ITEM_PROTECTIVE_PADS && MoveMakesContact(move) && CE_GetPABase(move) >= 4)
        chance = chance * 3 / 4;
    if (ce->p[who].itSure & SURE_NO_SLIP)   // Micle Berry
        chance = 0;
    return chance;
}

void CEIt_OnSlip(struct ContestEngine *ce, struct CEActionReport *r, u8 who)
{
    struct CEParticipant *p = &ce->p[who];
    u16 move = p->moves[p->moveSlot];
    p->itSlipRound = TRUE;
    switch (HeldItem(ce, who))
    {
    case ITEM_BLUNDER_POLICY:   // the slip becomes an improvisation (still penalised)
        CE_AddFoco(ce, who, 10);
        p->itInitNext += 5;
        Event(ce, r, who, CE_ITL_RECOVER, 0);
        Consume(ce, who);
        break;
    case ITEM_RAZOR_FANG:
        if (MoveMakesContact(move) || IsSlicingMove(move))
            CE_AddEstab(ce, who, -5);
        break;
    case ITEM_DEEP_SEA_TOOTH:
        if (IsBaseSpecies(p, SPECIES_CLAMPERL))
            CE_AddNerv(ce, who, 5);
        break;
    }
}

// Lansat Berry: the next continuation keeps the thread
s32 CEIt_ComboContinuation(const struct ContestEngine *ce, u8 who, s32 chance)
{
    return (ce->p[who].itSure & SURE_COMBO) ? 10000 : chance;
}

// Leppa Berry: once, repeating a move costs nothing (the battle's PP restored)
bool8 CEIt_ForgivesRepeat(struct ContestEngine *ce, struct CEActionReport *r, u8 who)
{
    if (HeldItem(ce, who) != ITEM_LEPPA_BERRY || !CanEat(ce, who))
        return FALSE;
    AteBerry(ce, r, who, CE_ITL_FORGIVE);
    return TRUE;
}

// Eject Button: the action it moved loses a little of its potential
s32 CEIt_Efficiency(const struct ContestEngine *ce, u8 who)
{
    const struct CEParticipant *p = &ce->p[who];
    if ((p->itRound & IT_ROUND_EJECT) && p->item == ITEM_EJECT_BUTTON)
        return -500;
    return 0;
}

// the item bonus on one action, after the combo and the abilities (1 PA = 100)
s32 CEIt_Appeal(struct ContestEngine *ce, struct CEActionReport *r, u8 who)
{
    struct CEParticipant *p = &ce->p[who];
    u16 item = HeldItem(ce, who), move = r->move;
    u8 type = MoveType(ce, who, move), cat = GetMoveContestCategory(move);
    bool8 finished = (r->comboEvent == CE_COMBO_EVENT_FINISHED);
    s32 pa = PlainBonus(ce, who, move);
    bool8 shown = (pa != 0);

    // Metronome counts consecutive uses whatever the item does
    p->itRepeat = (move == p->lastMove) ? p->itRepeat + 1 : 0;
    if (item == ITEM_NONE)
        return 0;

    // energy stored by an earlier hit
    if (p->itNextPA && (p->itNextType == IT_ANY_TYPE || p->itNextType == type
                     || (p->itNextType == IT_GRASS_WATER && (type == TYPE_GRASS || type == TYPE_WATER))
                     || (p->itNextType == IT_PHYSICAL && IsPhysical(move))))
    {
        pa += p->itNextPA * IT_PA;
        p->itNextPA = 0;
        p->itNextType = IT_ANY_TYPE;
        shown = TRUE;
    }

    if (ScarfCategory(item) == cat && Once(p, IT_USED_FIRST))
    {
        pa += IT_PA;
        shown = TRUE;
    }

    if (GetItemHoldEffect(item) == HOLD_EFFECT_GEMS && GetItemSecondaryId(item) == type)
    {
        pa += 2 * IT_PA;
        Event(ce, r, who, CE_ITL_PA, 0);
        Consume(ce, who);
        return min(pa, IT_PA_CAP);
    }

    switch (item)
    {
    case ITEM_KINGS_ROCK:   // a dramatic pause that shakes a rival keeping a combo
        if (!r->slip && (p->itRound & IT_ROUND_RANDOM) == 0)
        {
            u32 i;
            for (i = 0; i < CE_PARTICIPANTS; i++)
            {
                if (i != who && ce->p[i].combo.active && CE_Roll(ce, 2000))
                {
                    p->itRound |= IT_ROUND_RANDOM;
                    pa += IT_PA;
                    if (ce->features & CE_FEAT_NERVES)
                        CE_AddNerv(ce, i, 5);
                    Event(ce, r, who, CE_ITL_TENSE, i);
                    break;
                }
            }
        }
        break;
    case ITEM_RAZOR_FANG:
        if ((MoveMakesContact(move) || IsSlicingMove(move)) && finished)
            pa += IT_PA, shown = TRUE;
        break;
    case ITEM_RAZOR_CLAW:
    case ITEM_ROCK_INCENSE:
        if (finished && (item == ITEM_RAZOR_CLAW ? IsPrecision(move) : (type == TYPE_ROCK || type == TYPE_GROUND)))
            pa += IT_PA, shown = TRUE;
        break;
    case ITEM_METRONOME:
        if (p->itRepeat == 1)
            pa += IT_PA, shown = TRUE;
        else if (p->itRepeat >= 2)
            pa -= IT_PA;
        break;
    case ITEM_SHELL_BELL:   // the echo matches the previous move
        if (finished && r->comboIntact && p->lastMove != MOVE_NONE && GetMoveType(p->lastMove) == GetMoveType(move))
            pa += IT_PA, shown = TRUE;
        break;
    case ITEM_THROAT_SPRAY:
        if (IsSoundMove(move))
        {
            pa += IT_PA;
            CE_AddNerv(ce, who, 5);
            Event(ce, r, who, CE_ITL_PA, 0);
            Consume(ce, who);
            return min(pa, IT_PA_CAP);
        }
        break;
    case ITEM_LAX_INCENSE:
    {
        u32 k;
        bool8 quiet = TRUE;
        for (k = 0; k < CE_PARTICIPANTS; k++)
            if (ce->p[k].roundHitBy)
                quiet = FALSE;
        if (r->action == CE_ACT_START && quiet)
            pa += IT_PA, shown = TRUE;
        break;
    }
    case ITEM_SEA_INCENSE:
        if (type == TYPE_WATER && finished)
            pa += IT_PA, shown = TRUE;
        break;
    case ITEM_ROSE_INCENSE:
        if (r->repeated)
            pa -= IT_PA;
        break;
    case ITEM_LIFE_ORB:     // beyond the limit: +2 PA, paid in foco and estabilidade
        if (p->foco >= 15)
        {
            pa += 2 * IT_PA;
            CE_AddFoco(ce, who, -10);
            CE_AddEstab(ce, who, -5);
            shown = TRUE;
        }
        break;
    case ITEM_EXPERT_BELT:  // the judges' known taste (their favourite category)
    {
        u32 j;
        for (j = 0; j < CE_JUDGES; j++)
            if (ce->judges[j].favCat == cat)
                break;
        if (j < CE_JUDGES)
            pa += IT_PA, shown = TRUE;
        break;
    }
    case ITEM_MUSCLE_BAND:
        if (IsPhysical(move) && p->estab >= 60)
            pa += IT_PA, shown = TRUE;
        break;
    case ITEM_WISE_GLASSES:
        if (IsSpecial(move) && p->foco >= 60)
            pa += IT_PA, shown = TRUE;
        break;
    case ITEM_CHOICE_BAND:
        if (p->itChoice == 0)
        {
            p->itChoice = cat + 1;
            pa += 2 * IT_PA;
            shown = TRUE;
        }
        else if (p->itChoice != cat + 1)
        {
            CE_AddFoco(ce, who, -10);
        }
        break;
    case ITEM_CHOICE_SPECS:
        if (IsSpecial(move))
        {
            if (Once(p, IT_USED_FIRST))
                pa += 2 * IT_PA, shown = TRUE;
        }
        else
        {
            CE_AddEstab(ce, who, -10);
        }
        break;
    case ITEM_CHOICE_SCARF:
        if (p->itChoice == 0)
            p->itChoice = cat + 1;
        else if (p->itChoice != cat + 1)
            CE_AddFoco(ce, who, -5);
        break;
    case ITEM_POWER_HERB:   // the two-turn move is released at once
        if (IsTwoTurn(move))
        {
            pa += IT_PA;
            CE_AddNerv(ce, who, 5);
            Event(ce, r, who, CE_ITL_PA, 0);
            Consume(ce, who);
            return min(pa, IT_PA_CAP);
        }
        break;
    case ITEM_SCOPE_LENS:
        if (IsPrecision(move) && CE_Roll(ce, 1000) && OncePerRound(p, IT_ROUND_RANDOM))
            pa += IT_PA, shown = TRUE;
        break;
    case ITEM_WIDE_LENS:
        if (IsSpread(move))
            pa += IT_PA, shown = TRUE;
        break;
    case ITEM_ZOOM_LENS:
        if (ce->nextActor > 0 && IsPrecision(move))
            pa += IT_PA, shown = TRUE;
        break;
    case ITEM_MYSTIC_WATER:
        break;
    case ITEM_DRAGON_FANG:
        if (type == TYPE_DRAGON && finished && p->estab >= 70)
            pa += IT_PA;
        break;
    case ITEM_LAGGING_TAIL:
        if (finished && ce->nextActor == CE_PARTICIPANTS - 1)
            pa += IT_PA, shown = TRUE;
        break;
    case ITEM_LIGHT_BALL:   // once: the closing discharge
        if (IsBaseSpecies(p, SPECIES_PIKACHU) && type == TYPE_ELECTRIC && finished && Once(p, IT_USED_ONCE))
        {
            pa += IT_PA;
            CE_AddFoco(ce, who, -10);
        }
        break;
    case ITEM_THICK_CLUB:
        if ((IsBaseSpecies(p, SPECIES_CUBONE) || IsBaseSpecies(p, SPECIES_MAROWAK)) && finished)
        {
            pa += IT_PA;
            p->itInitNext -= 5;
        }
        break;
    case ITEM_LUCKY_PUNCH:
        if (IsBaseSpecies(p, SPECIES_CHANSEY) && MoveMakesContact(move) && CE_Roll(ce, 2500))
            pa += IT_PA, shown = TRUE;
        break;
    case ITEM_METAL_POWDER: // copies the look of the move just seen
        if (IsBaseSpecies(p, SPECIES_DITTO) && ce->nextActor > 0)
        {
            const struct CEParticipant *prev = &ce->p[ce->order[ce->nextActor - 1]];
            if (GetMoveType(prev->moves[prev->moveSlot]) == GetMoveType(move))
                pa += IT_PA, shown = TRUE;
        }
        break;
    case ITEM_POWER_BRACER:
        if (MoveMakesContact(move) && finished)
        {
            pa += IT_PA;
            CE_AddFoco(ce, who, -5);
            shown = TRUE;
        }
        break;
    case ITEM_POWER_LENS:
        if (IsSpecial(move) && IsPrecision(move))
        {
            pa += IT_PA;
            CE_AddFoco(ce, who, -5);
            shown = TRUE;
        }
        break;
    case ITEM_BINDING_BAND:
        if (IsBinding(move) && ce->nextActor > 0)
            pa += IT_PA, shown = TRUE;
        break;
    }
    pa = min(pa, IT_PA_CAP);
    if (shown && pa > 0)
        Event(ce, r, who, CE_ITL_PA, 0);
    return pa;
}

// ---------------------------------------------------------------- interference and defence
void CEIt_BeforeHit(struct ContestEngine *ce, struct CEActionReport *r, struct CEHit *hit)
{
    struct CEParticipant *t = &ce->p[hit->target];
    u16 item = HeldItem(ce, hit->target);
    // the type-resist Berries: an interference of their type lands at half strength
    if (GetItemHoldEffect(item) == HOLD_EFFECT_RESIST_BERRY && GetItemHoldEffectParam(item) == MoveType(ce, hit->attacker, hit->move)
     && CanEat(ce, hit->target))
    {
        hit->factor = hit->factor / (CE_GetAbility(ce, hit->target) == ABILITY_RIPEN ? 4 : 2);
        AteBerry(ce, r, hit->target, CE_ITL_HALVE);
        return;
    }
    switch (item)
    {
    case ITEM_AIR_BALLOON:  // a ground interference only pops it
        if (MoveType(ce, hit->attacker, hit->move) == TYPE_GROUND)
        {
            hit->blocked = TRUE;
            Event(ce, r, hit->target, CE_ITL_POP, 0);
            Consume(ce, hit->target);
        }
        break;
    case ITEM_BRIGHT_POWDER:
        if (CE_Roll(ce, 2000) && OncePerRound(t, IT_ROUND_DEFENCE))
        {
            hit->factor = hit->factor * 3 / 4;
            Event(ce, r, hit->target, CE_ITL_SOFTEN, 0);
        }
        break;
    case ITEM_RING_TARGET:
        hit->factor = hit->factor * 110 / 100;
        break;
    case ITEM_FOCUS_BAND:
        if (CE_Roll(ce, 2000))
        {
            hit->estabFlat += 10;
            Event(ce, r, hit->target, CE_ITL_SOFTEN, 0);
        }
        break;
    case ITEM_ASSAULT_VEST:
        hit->estabFlat += 10;
        break;
    case ITEM_METAL_COAT:
        hit->estabFlat += 5;
        break;
    case ITEM_POWER_BAND:
        if (t->combo.active)
            hit->estabFlat += 5;
        break;
    case ITEM_WAVE_INCENSE: // once: the combo of a Water performer keeps its estabilidade
        if (t->combo.active && t->lastMove != MOVE_NONE && GetMoveType(t->lastMove) == TYPE_WATER && Once(t, IT_USED_ONCE))
        {
            hit->noEstabLoss = TRUE;
            Event(ce, r, hit->target, CE_ITL_SOFTEN, 0);
        }
        break;
    case ITEM_KEE_BERRY:
    case ITEM_MARANGA_BERRY:
    case ITEM_JABOCA_BERRY:
    case ITEM_ROWAP_BERRY:
    case ITEM_ENIGMA_BERRY:
    case ITEM_ENIGMA_BERRY_E_READER:
        break;      // after the hit
    case ITEM_RED_CARD:     // cancels the side effect, not the move
        t->itBlockCond = TRUE;
        CE_AddFoco(ce, hit->attacker, -5);
        Event(ce, r, hit->target, CE_ITL_CUT, 0);
        Consume(ce, hit->target);
        break;
    }
}

// Eviolite: the first 10 points of estabilidade lost are covered
s32 CEIt_AbsorbEstab(struct ContestEngine *ce, u8 who, s32 loss)
{
    struct CEParticipant *p = &ce->p[who];
    s32 covered;
    if (loss <= 0 || !p->itBuffer || HeldItem(ce, who) != ITEM_EVIOLITE)
        return loss;
    covered = min(loss, p->itBuffer);
    p->itBuffer -= covered;
    return loss - covered;
}

void CEIt_AfterHit(struct ContestEngine *ce, struct CEActionReport *r, struct CEHit *hit)
{
    u8 tg = hit->target, at = hit->attacker;
    struct CEParticipant *t = &ce->p[tg];
    u16 item = HeldItem(ce, tg), move = hit->move;
    u8 type = MoveType(ce, at, move);
    bool8 contact = MoveMakesContact(move);

    switch (item)
    {
    case ITEM_FOCUS_SASH:   // once: the combo does not break completely
        if (hit->brokeCombo)
        {
            t->combo.active = TRUE;
            t->combo.integrity = 1;
            r->brokenMask &= ~(1 << tg);
            hit->brokeCombo = FALSE;
            CE_AddEstab(ce, tg, -10);
            Event(ce, r, tg, CE_ITL_KEPT, 0);
            Consume(ce, tg);
        }
        break;
    case ITEM_ROCKY_HELMET:
        if (contact && t->itCount < 2)
        {
            t->itCount++;
            CE_AddNerv(ce, at, 5);
            Event(ce, r, tg, CE_ITL_RETALIATE, at);
        }
        break;
    case ITEM_STICKY_BARB:
        if (contact && OncePerRound(t, IT_ROUND_DEFENCE))
        {
            CE_AddFoco(ce, at, -5);
            CE_AddEstab(ce, tg, -5);
            Event(ce, r, tg, CE_ITL_RETALIATE, at);
        }
        break;
    case ITEM_DESTINY_KNOT:
        CE_AddNerv(ce, tg, -5);
        CE_AddNerv(ce, at, 5);
        Event(ce, r, tg, CE_ITL_RETALIATE, at);
        break;
    case ITEM_ABSORB_BULB:
        if (type == TYPE_WATER)
        {
            CE_AddFoco(ce, tg, 10);
            Event(ce, r, tg, CE_ITL_FOCO, 0);
            Consume(ce, tg);
        }
        break;
    case ITEM_CELL_BATTERY:
    case ITEM_SNOWBALL:
    case ITEM_LUMINOUS_MOSS:
        if ((item == ITEM_CELL_BATTERY && type == TYPE_ELECTRIC) || (item == ITEM_SNOWBALL && type == TYPE_ICE)
         || (item == ITEM_LUMINOUS_MOSS && type == TYPE_WATER))
        {
            t->itNextPA = 1;
            t->itNextType = (item == ITEM_CELL_BATTERY) ? TYPE_ELECTRIC : (item == ITEM_SNOWBALL) ? TYPE_ICE : IT_GRASS_WATER;
            if (item == ITEM_LUMINOUS_MOSS)
                CE_AddFoco(ce, tg, 5);
            Event(ce, r, tg, CE_ITL_CHARGE, 0);
            Consume(ce, tg);
        }
        break;
    case ITEM_WEAKNESS_POLICY:
        if (hit->estabLost >= 10)
        {
            t->itNextPA = 2;
            t->itNextType = IT_ANY_TYPE;
            CE_AddNerv(ce, tg, 10);
            Event(ce, r, tg, CE_ITL_CHARGE, 0);
            Consume(ce, tg);
        }
        break;
    case ITEM_IAPAPA_BERRY:
        if (hit->estabLost >= 15 && CanEat(ce, tg))
        {
            CE_AddEstab(ce, tg, BerryAmount(ce, tg, 10));
            AteBerry(ce, r, tg, CE_ITL_ESTAB);
        }
        break;
    case ITEM_WHITE_HERB:
        if (hit->focoLost >= 10 || hit->estabLost >= 10)
        {
            if (hit->estabLost >= hit->focoLost)
                CE_AddEstab(ce, tg, min(10, hit->estabLost));
            else
                CE_AddFoco(ce, tg, min(10, hit->focoLost));
            Event(ce, r, tg, CE_ITL_RECOVER, 0);
            Consume(ce, tg);
        }
        break;
    case ITEM_ADRENALINE_ORB:
        t->itInitNext += 10;
        CE_AddNerv(ce, tg, 5);
        Event(ce, r, tg, CE_ITL_FAST, 0);
        Consume(ce, tg);
        break;
    case ITEM_EJECT_PACK:
        if (hit->focoLost > 0 || hit->estabLost > 0)
        {
            t->itInitNext += 5;
            Event(ce, r, tg, CE_ITL_FAST, 0);
            Consume(ce, tg);
        }
        break;
    case ITEM_EJECT_BUTTON:
        if (!(t->itUsed & IT_USED_ONCE))
        {
            t->itUsed |= IT_USED_ONCE;
            t->itEjectAfter = at + 1;
        }
        break;
    case ITEM_YELLOW_SCARF:
    case ITEM_BLACK_BELT:   // resisted: the hit landed and the combo held
        if ((item == ITEM_YELLOW_SCARF || CE_IsOfType(t->species, TYPE_FIGHTING)) && !hit->brokeCombo
         && OncePerRound(t, IT_ROUND_DEFENCE))
            CE_AddEstab(ce, tg, 5);
        break;
    case ITEM_RED_SCARF:
        if (hit->brokeCombo)
            CE_AddNerv(ce, tg, 5);
        break;
    case ITEM_LEEK:
        if ((IsBaseSpecies(t, SPECIES_FARFETCHD) || IsBaseSpecies(t, SPECIES_SIRFETCHD)) && Once(t, IT_USED_ONCE))
        {
            CE_AddEstab(ce, tg, 5);
            Event(ce, r, tg, CE_ITL_ESTAB, 0);
        }
        break;
    case ITEM_GRISEOUS_ORB: // once: the interference turns into foco
        if (IsBaseSpecies(t, SPECIES_GIRATINA) && Once(t, IT_USED_ONCE))
        {
            CE_AddFoco(ce, tg, 5);
            Event(ce, r, tg, CE_ITL_FOCO, 0);
        }
        break;
    case ITEM_MAGO_BERRY:
        if (hit->brokeCombo && CanEat(ce, tg))
        {
            CE_AddEstab(ce, tg, BerryAmount(ce, tg, 10));
            AteBerry(ce, r, tg, CE_ITL_ESTAB);
        }
        break;
    case ITEM_RING_TARGET:  // easy to read: it also reads the others
        CE_AddFoco(ce, tg, 5);
        break;
    case ITEM_JABOCA_BERRY: // the rival that hit it pays: physical
    case ITEM_ROWAP_BERRY:  // ... special
        if ((item == ITEM_JABOCA_BERRY ? IsPhysical(move) : IsSpecial(move)) && CanEat(ce, tg))
        {
            CE_AddFoco(ce, at, -BerryAmount(ce, tg, 10));
            AteBerryVs(ce, r, tg, CE_ITL_RETALIATE, at);
        }
        break;
    case ITEM_KEE_BERRY:    // Defense after a physical interference
        if (IsPhysical(move) && CanEat(ce, tg))
        {
            CE_AddEstab(ce, tg, BerryAmount(ce, tg, 10));
            AteBerry(ce, r, tg, CE_ITL_ESTAB);
        }
        break;
    case ITEM_MARANGA_BERRY: // Sp. Defense after a special one
        if (IsSpecial(move) && CanEat(ce, tg))
        {
            CE_AddNerv(ce, tg, -BerryAmount(ce, tg, 10));
            AteBerry(ce, r, tg, CE_ITL_CALM);
        }
        break;
    case ITEM_ENIGMA_BERRY:
    case ITEM_ENIGMA_BERRY_E_READER:
        if (IsSuperEffective(t, type) && CanEat(ce, tg))
        {
            CE_AddFoco(ce, tg, BerryAmount(ce, tg, 10));
            CE_AddEstab(ce, tg, BerryAmount(ce, tg, 10));
            AteBerry(ce, r, tg, CE_ITL_RECOVER);
        }
        break;
    }
    CheckBerries(ce, r, tg);
}

s32 CEIt_NervGain(struct ContestEngine *ce, struct CEActionReport *r, u8 target, u16 move, s32 nerv)
{
    struct CEParticipant *t = &ce->p[target];
    switch (HeldItem(ce, target))
    {
    case ITEM_CLEANSE_TAG:
        if (GetMoveType(move) == TYPE_GHOST || GetMoveType(move) == TYPE_DARK)
            nerv -= 5;
        break;
    case ITEM_SPELL_TAG:    // once: the scare does not get to it
        if (nerv > 0 && Once(t, IT_USED_ONCE))
        {
            nerv -= 5;
            Event(ce, r, target, CE_ITL_CALM, 0);
        }
        break;
    }
    return max(0, nerv);
}

bool8 CEIt_BlocksCondition(const struct ContestEngine *ce, u8 target)
{
    return ce->p[target].itBlockCond;
}

void CEIt_AfterCondition(struct ContestEngine *ce, struct CEActionReport *r)
{
    if (r->condApplied != CE_COND_NONE && r->condTarget < CE_PARTICIPANTS)
        CheckConditionCures(ce, r, r->condTarget);
}

// ---------------------------------------------------------------- after the action (judges already reacted)
void CEIt_AfterAction(struct ContestEngine *ce, struct CEActionReport *r, u8 who)
{
    struct CEParticipant *p = &ce->p[who];
    u16 item = HeldItem(ce, who), move = r->move, last = p->lastMove;
    u8 type = MoveType(ce, who, move), cat = GetMoveContestCategory(move);
    bool8 finished = (r->comboEvent == CE_COMBO_EVENT_FINISHED);
    u8 rival;

    switch (item)
    {
    case ITEM_PINK_SCARF:
        if (cat == CONTEST_CATEGORY_CUTE && JudgeLiked(r))
            CE_AddFoco(ce, who, 5);
        break;
    case ITEM_BLUE_SCARF:
        if (cat == CONTEST_CATEGORY_BEAUTY && finished)
            CE_AddFoco(ce, who, 5);
        break;
    case ITEM_GREEN_SCARF:  // the preparation costs less
        if (cat == CONTEST_CATEGORY_SMART && r->action == CE_ACT_START)
            CE_AddFoco(ce, who, 5);
        break;
    case ITEM_SOUL_DEW:
        if ((IsBaseSpecies(p, SPECIES_LATIAS) || IsBaseSpecies(p, SPECIES_LATIOS)) && JudgeLiked(r) && Once(p, IT_USED_ONCE))
        {
            CE_AddFoco(ce, who, 10);
            Event(ce, r, who, CE_ITL_FOCO, 0);
        }
        break;
    case ITEM_SHELL_BELL:
        if (finished && r->comboIntact)
        {
            CE_AddFoco(ce, who, 10);
            Event(ce, r, who, CE_ITL_FOCO, 0);
        }
        break;
    case ITEM_PURE_INCENSE:
        if (IsStatus(move) && !r->slip)
            CE_AddNerv(ce, who, -5);
        break;
    case ITEM_SILK_SCARF:
        if (type == TYPE_NORMAL && finished)
            CE_AddEstab(ce, who, 5);
        break;
    case ITEM_MUSCLE_BAND:
        if (IsPhysical(move) && finished)
            CE_AddFoco(ce, who, -5);
        break;
    case ITEM_MACHO_BRACE:
    case ITEM_POWER_WEIGHT:
        if (r->action == CE_ACT_COMBO)
            CE_AddEstab(ce, who, 5);
        break;
    case ITEM_POWER_BELT:
        if (IsPhysical(move))
            CE_AddEstab(ce, who, 5);
        break;
    case ITEM_POWER_ANKLET:
        if (IsDisplacing(move))
            CE_AddEstab(ce, who, 5);
        break;
    case ITEM_RAZOR_CLAW:
        if (IsPrecision(move))
            CE_AddEstab(ce, who, 5);
        break;
    case ITEM_ROCK_INCENSE:
        if (type == TYPE_ROCK || type == TYPE_GROUND)
            CE_AddEstab(ce, who, 5);
        break;
    case ITEM_IRON_BALL:
        if (IsPhysical(move))
            CE_AddEstab(ce, who, 5);
        break;
    case ITEM_ICY_ROCK:
        if (type == TYPE_ICE && ce->stage.weather == CE_WEATHER_HAIL)
            CE_AddEstab(ce, who, 5);
        break;
    case ITEM_SILVER_POWDER:
        if (type == TYPE_BUG && r->action == CE_ACT_COMBO)
            CE_AddEstab(ce, who, 5);
        break;
    case ITEM_PROTECTIVE_PADS:
        if (MoveMakesContact(move) && r->hitMask)
            CE_AddEstab(ce, who, 5);
        break;
    case ITEM_TWISTED_SPOON:
        if (type == TYPE_PSYCHIC && r->hitMask)
            CE_AddFoco(ce, who, 5);
        break;
    case ITEM_WIDE_LENS:
        if (IsSpread(move))
            CE_AddFoco(ce, who, 5);
        break;
    case ITEM_MYSTIC_WATER: // two different Water moves in a row
        if (type == TYPE_WATER && last != MOVE_NONE && last != move && GetMoveType(last) == TYPE_WATER)
            CE_AddFoco(ce, who, 5);
        break;
    case ITEM_SEA_INCENSE:  // varies the rhythm
        if (type == TYPE_WATER && last != MOVE_NONE && GetMoveContestCategory(last) != cat)
            CE_AddFoco(ce, who, 5);
        break;
    case ITEM_DEEP_SEA_SCALE:
        if (IsBaseSpecies(p, SPECIES_CLAMPERL) && finished)
            CE_AddFoco(ce, who, 5);
        break;
    case ITEM_ASSAULT_VEST:
        if (r->action == CE_ACT_START)
            CE_AddFoco(ce, who, -5);
        break;
    case ITEM_SOFT_SAND:
        if (r->action == CE_ACT_START && ce->stage.weather == CE_WEATHER_RAIN)
            CE_AddFoco(ce, who, -5);
        break;
    case ITEM_MAGNET:
        if (r->action == CE_ACT_START && (type == TYPE_ELECTRIC || type == TYPE_STEEL))
            CE_AddEstab(ce, who, -5);
        break;
    case ITEM_CHARCOAL:     // the same flames twice in a row
        if (type == TYPE_FIRE && last == move)
            CE_AddNerv(ce, who, 5);
        break;
    case ITEM_NEVER_MELT_ICE:
        if (type == TYPE_FIRE && last != MOVE_NONE && GetMoveType(last) == TYPE_ICE)
            CE_AddEstab(ce, who, -5);
        break;
    case ITEM_QUICK_POWDER:
        if (IsBaseSpecies(p, SPECIES_DITTO) && r->repeated)
            CE_AddEstab(ce, who, -5);
        break;
    case ITEM_POISON_BARB:
    case ITEM_BLACK_GLASSES:    // pressure on a rival, if a judge welcomes the tension
        if (type == ((item == ITEM_POISON_BARB) ? TYPE_POISON : TYPE_DARK) && JudgeIsBold(ce)
         && (ce->features & CE_FEAT_NERVES) && (rival = NearRival(ce)) != 0xFF && !ce->p[rival].shielded)
        {
            CE_AddNerv(ce, rival, 5);
            Event(ce, r, who, CE_ITL_TENSE, rival);
        }
        break;
    case ITEM_GRIP_CLAW:    // holds the rival a little longer
        if (IsBinding(move) && ce->nextActor > 0)
        {
            ce->p[ce->order[ce->nextActor - 1]].initNext -= 5;
            CE_AddFoco(ce, who, -5);
        }
        break;
    case ITEM_MAGO_BERRY:
        if (r->comboEvent == CE_COMBO_EVENT_LOST_THREAD && CanEat(ce, who))
        {
            CE_AddEstab(ce, who, BerryAmount(ce, who, 10));
            AteBerry(ce, r, who, CE_ITL_ESTAB);
        }
        break;
    case ITEM_MENTAL_HERB:  // also when the nerves get too high
        if (p->nerv >= 50)
        {
            CE_AddNerv(ce, who, -10);
            if (p->cond[CE_COND_DESORIENTACAO].level)
                p->cond[CE_COND_DESORIENTACAO].level = p->cond[CE_COND_DESORIENTACAO].actionsLeft = 0;
            Event(ce, r, who, CE_ITL_CALM, 0);
            Consume(ce, who);
        }
        break;
    }
    // the flavour Berries (Pokeblock and EV Berries): eaten after a move of their flavour's category
    if (item >= ITEM_RAZZ_BERRY && item <= ITEM_BELUE_BERRY && cat == BerryCategory(item) && CanEat(ce, who))
    {
        s8 taste = gPokeblockFlavorCompatibilityTable[p->nature * FLAVOR_COUNT + cat];
        CE_AddFoco(ce, who, BerryAmount(ce, who, (taste > 0) ? 10 : 5));
        if (taste >= 0)
            CE_AddNerv(ce, who, -BerryAmount(ce, who, 5));
        AteBerry(ce, r, who, (taste > 0) ? CE_ITL_TASTE : CE_ITL_EAT);
    }
    // the pinch Berry's promise lasts one action
    if (!r->slip)
        p->itSure &= ~SURE_NO_SLIP;
    if (r->action == CE_ACT_COMBO)
        p->itSure &= ~SURE_COMBO;
    CheckConditionCures(ce, r, who);
    CheckBerries(ce, r, who);
}

// ---------------------------------------------------------------- end of the round
void CEIt_RoundEnd(struct ContestEngine *ce)
{
    u32 i;
    for (i = 0; i < CE_PARTICIPANTS; i++)
    {
        struct CEParticipant *p = &ce->p[i];
        u16 item = HeldItem(ce, i);
        switch (item)
        {
        case ITEM_LEFTOVERS:
            if (!p->roundHitBy && p->foco < 100 && p->itCount < 20)
            {
                p->itCount += 5;
                CE_AddFoco(ce, i, 5);
                Event(ce, NULL, i, CE_ITL_FOCO, 0);
            }
            break;
        case ITEM_SOOTHE_BELL:
            if (!p->itSlipRound && p->nerv > 0 && p->itCount < 15)
            {
                p->itCount += 5;
                CE_AddNerv(ce, i, -5);
                Event(ce, NULL, i, CE_ITL_CALM, 0);
            }
            break;
        case ITEM_BLACK_SLUDGE:
            if (CE_IsOfType(p->species, TYPE_POISON))
            {
                if (p->foco < 100)
                {
                    CE_AddFoco(ce, i, 5);
                    Event(ce, NULL, i, CE_ITL_FOCO, 0);
                }
            }
            else
            {
                CE_AddEstab(ce, i, -5);
                Event(ce, NULL, i, CE_ITL_HURT, 0);
            }
            break;
        case ITEM_SHED_SHELL:   // once: frees a disabled or locked move
            if ((p->abDisabledMove != 0xFF || p->abLocked) && Once(p, IT_USED_ONCE))
            {
                p->abDisabledMove = 0xFF;
                p->abLocked = 0;
                Event(ce, NULL, i, CE_ITL_FREE, 0);
            }
            break;
        }
        // the upkeep of a stage the item made last longer
        if ((ce->stage.weatherExtended && ce->stage.weatherOwner == i && ce->stage.weather != CE_WEATHER_NONE
             && (item == ITEM_LIGHT_CLAY || item == ITEM_HEAT_ROCK))
         || (ce->stage.terrainExtended && ce->stage.terrainOwner == i && ce->stage.terrain != B_TERRAIN_NONE
             && (item == ITEM_LIGHT_CLAY || item == ITEM_TERRAIN_EXTENDER))
         || (item == ITEM_MIRACLE_SEED && ce->stage.terrain == B_TERRAIN_GRASSY && ce->stage.terrainOwner == i))
            CE_AddFoco(ce, i, -5);

        // Harvest: the Berry grows back (always in the sun), once
        if ((p->itUsed & IT_USED_CONSUMED) && IsBerry(p->item) && CE_GetAbility(ce, i) == ABILITY_HARVEST
         && !(p->itUsed & IT_USED_HARVEST)
         && ((CEAb_WeatherActive(ce) && ce->stage.weather == CE_WEATHER_SUN) || CE_Roll(ce, 3000)))
        {
            p->itUsed = (p->itUsed & ~IT_USED_CONSUMED) | IT_USED_HARVEST;
            Event(ce, NULL, i, CE_ITL_REGROW, 0);
        }
        CheckBerries(ce, NULL, i);
    }
}

// ---------------------------------------------------------------- the stage
bool8 CEIt_Floats(const struct ContestEngine *ce, u8 who)
{
    return HeldItem(ce, who) == ITEM_AIR_BALLOON;
}

// a hazard the performer is about to step on
bool8 CEIt_IgnoresHazard(struct ContestEngine *ce, struct CEActionReport *r, u8 who)
{
    struct CEParticipant *p = &ce->p[who];
    switch (HeldItem(ce, who))
    {
    case ITEM_HEAVY_DUTY_BOOTS:
        if (OncePerRound(p, IT_ROUND_DEFENCE))
            return TRUE;
        break;
    case ITEM_AIR_BALLOON:  // floats over the first one, then pops (said with the hazards, before the move)
        r->balloonPopped = TRUE;
        Consume(ce, who);
        return TRUE;
    }
    return FALSE;
}

// Safety Goggles: the hazards and particles cost half
s32 CEIt_HazardFactor(const struct ContestEngine *ce, u8 who)
{
    return (HeldItem(ce, who) == ITEM_SAFETY_GOGGLES) ? 50 : 100;
}

void CEIt_FilterStage(const struct ContestEngine *ce, u8 who, u16 move, s32 *weatherMove, s32 *weatherMon, s32 *terrainMove)
{
    u8 weather = ce->stage.weather;
    switch (HeldItem(ce, who))
    {
    case ITEM_UTILITY_UMBRELLA:     // no weather on it, good or bad
        if (weather == CE_WEATHER_RAIN || weather == CE_WEATHER_SUN)
            *weatherMove = *weatherMon = 0;
        break;
    case ITEM_SAFETY_GOGGLES:
        if (weather == CE_WEATHER_SAND || weather == CE_WEATHER_HAIL)
        {
            if (*weatherMon < 0)
                *weatherMon /= 2;
            if (*weatherMove < 0)
                *weatherMove /= 2;
        }
        break;
    case ITEM_SMOOTH_ROCK:          // its own sand gets less in the way
        if (weather == CE_WEATHER_SAND && ce->stage.weatherOwner == who && *weatherMon < 0)
            *weatherMon = min(0, *weatherMon + 500);
        break;
    case ITEM_FLOAT_STONE:
        if (*terrainMove < 0)
            *terrainMove = 0;
        break;
    }
}

// actions a weather or terrain set by this move lasts
u8 CEIt_StageActions(struct ContestEngine *ce, struct CEActionReport *r, u8 who, bool8 isTerrain, u8 kind)
{
    u16 item = HeldItem(ce, who);
    bool8 extend = FALSE;
    switch (item)
    {
    case ITEM_LIGHT_CLAY:
    case ITEM_FULL_INCENSE:
        extend = TRUE;
        break;
    case ITEM_TERRAIN_EXTENDER:
        if (isTerrain)
        {
            extend = TRUE;
            CE_AddFoco(ce, who, -5);
        }
        break;
    case ITEM_DAMP_ROCK:   extend = !isTerrain && kind == CE_WEATHER_RAIN; break;
    case ITEM_HEAT_ROCK:   extend = !isTerrain && kind == CE_WEATHER_SUN; break;
    case ITEM_SMOOTH_ROCK: extend = !isTerrain && kind == CE_WEATHER_SAND; break;
    case ITEM_ICY_ROCK:    extend = !isTerrain && kind == CE_WEATHER_HAIL; break;
    }
    if (!extend)
        return CE_STAGE_ACTIONS;
    Event(ce, r, who, CE_ITL_STAGE, 0);
    return min(IT_STAGE_MAX, CE_STAGE_ACTIONS + CE_PARTICIPANTS);
}

// Room Service: the stage changed around it
void CEIt_StageChanged(struct ContestEngine *ce, struct CEActionReport *r)
{
    u32 i;
    for (i = 0; i < CE_PARTICIPANTS; i++)
    {
        if (HeldItem(ce, i) == ITEM_ROOM_SERVICE)
        {
            CE_AddFoco(ce, i, 5);
            Event(ce, r, i, CE_ITL_FOCO, 0);
            Consume(ce, i);
        }
    }
}

// ---------------------------------------------------------------- AI
// what the rival expects from its item on this move (plain bonuses, gems, Choice, the scarves)
s32 CEIt_AIBonus(const struct ContestEngine *ce, u8 who, u16 move)
{
    const struct CEParticipant *p = &ce->p[who];
    u16 item = HeldItem(ce, who);
    s32 v = PlainBonus(ce, who, move);
    if (item == ITEM_NONE)
        return 0;
    if (GetItemHoldEffect(item) == HOLD_EFFECT_GEMS && GetItemSecondaryId(item) == MoveType(ce, who, move))
        v += 2 * IT_PA;
    if (ScarfCategory(item) == GetMoveContestCategory(move) && !(p->itUsed & IT_USED_FIRST))
        v += IT_PA;
    if (item == ITEM_CHOICE_BAND && p->itChoice && p->itChoice != GetMoveContestCategory(move) + 1)
        v -= IT_PA;
    if (item == ITEM_CHOICE_SPECS && !IsSpecial(move))
        v -= IT_PA;
    if (item == ITEM_EXPERT_BELT)
    {
        u32 j;
        for (j = 0; j < CE_JUDGES; j++)
            if (ce->judges[j].favCat == GetMoveContestCategory(move))
                return v + IT_PA;
    }
    return min(v, IT_PA_CAP);
}
