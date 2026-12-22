// Lilycove fishing trade.
//  * Baits: using one from the bag puts it on the hook (VAR_FISHING_BAIT). While the player
//    still has that bait, every rod cast bites for sure and the Pokémon comes from the
//    bait's own table; one bait is spent per encounter.
//  * Fishmonger (Lilycove pier): buys the fished species below. The specials take the party
//    slot in VAR_0x8004 (from ChoosePartyMon).
#include "global.h"
#include "event_data.h"
#include "text.h"
#include "fishing_trade.h"
#include "item.h"
#include "item_menu.h"
#include "item_use.h"
#include "money.h"
#include "pokemon.h"
#include "pokemon_storage_system.h"
#include "random.h"
#include "string_util.h"
#include "strings.h"
#include "wild_encounter.h"
#include "constants/items.h"
#include "constants/species.h"

struct BaitMon
{
    u16 species;
    u8 minLevel;
    u8 maxLevel;
    u8 weight;
};

static const struct BaitMon sBaitCommon[] = {
    {SPECIES_MAGIKARP,  5, 10, 60},
    {SPECIES_TENTACOOL, 5, 10, 30},
    {SPECIES_GOLDEEN,   8, 12, 10},
    {0},
};
static const struct BaitMon sBaitSeaweed[] = {
    {SPECIES_LOTAD,   5, 10, 50},
    {SPECIES_WINGULL, 6, 10, 35},
    {SPECIES_SURSKIT, 6, 10, 15},
    {0},
};
static const struct BaitMon sBaitShiny[] = {
    {SPECIES_LUVDISC, 6, 12, 60},
    {SPECIES_HORSEA,  6, 12, 30},
    {SPECIES_FEEBAS,  6, 12, 10},
    {0},
};
static const struct BaitMon sBaitSpicy[] = {
    {SPECIES_CORPHISH, 6, 12, 50},
    {SPECIES_BARBOACH, 6, 12, 35},
    {SPECIES_CARVANHA, 8, 12, 15},
    {0},
};

static const struct BaitMon *GetBaitTable(u16 item)
{
    switch (item)
    {
    case ITEM_BAIT_COMMON:  return sBaitCommon;
    case ITEM_BAIT_SEAWEED: return sBaitSeaweed;
    case ITEM_BAIT_SHINY:   return sBaitShiny;
    case ITEM_BAIT_SPICY:   return sBaitSpicy;
    default:                return NULL;
    }
}

bool32 IsFishingBaitActive(void)
{
    u16 bait = VarGet(VAR_FISHING_BAIT);

    if (GetBaitTable(bait) == NULL)
        return FALSE;
    if (!CheckBagHasItem(bait, 1))
    {
        VarSet(VAR_FISHING_BAIT, ITEM_NONE);
        return FALSE;
    }
    return TRUE;
}

bool32 TryCreateBaitFishingMon(void)
{
    u16 bait = VarGet(VAR_FISHING_BAIT);
    const struct BaitMon *table;
    u32 total = 0, roll, i;

    if (!IsFishingBaitActive())
        return FALSE;
    table = GetBaitTable(bait);
    for (i = 0; table[i].species; i++)
        total += table[i].weight;
    roll = Random() % total;
    for (i = 0; table[i + 1].species && roll >= table[i].weight; i++)
        roll -= table[i].weight;
    CreateWildMon(table[i].species, table[i].minLevel + Random() % (table[i].maxLevel - table[i].minLevel + 1));
    RemoveBagItem(bait, 1);
    if (!CheckBagHasItem(bait, 1))
        VarSet(VAR_FISHING_BAIT, ITEM_NONE);
    return TRUE;
}

static const u8 sText_BaitOnHook[] = _("Você prendeu uma {STR_VAR_1}\nno anzol da Vara de Pesca!\pAgora é só pescar na beira da água.{PAUSE_UNTIL_PRESS}");
static const u8 sText_NoRod[] = _("Você precisa de uma Vara de Pesca\npara usar iscas.{PAUSE_UNTIL_PRESS}");

void ItemUseOutOfBattle_Bait(u8 taskId)
{
    if (!CheckBagHasItem(ITEM_OLD_ROD, 1) && !CheckBagHasItem(ITEM_GOOD_ROD, 1) && !CheckBagHasItem(ITEM_SUPER_ROD, 1))
    {
        DisplayItemMessage(taskId, FONT_NORMAL, sText_NoRod, CloseItemMessage);
        return;
    }
    VarSet(VAR_FISHING_BAIT, gSpecialVar_ItemId);
    CopyItemName(gSpecialVar_ItemId, gStringVar1);
    StringExpandPlaceholders(gStringVar4, sText_BaitOnHook);
    DisplayItemMessage(taskId, FONT_NORMAL, gStringVar4, CloseItemMessage);
}

// ---------------------------------------------------------------- fishmonger
struct FishPrice
{
    u16 species;
    u16 price;
};

// the bit of each species in VAR_FISH_SOLD_MASK is its index here
static const struct FishPrice sFishPrices[] = {
    {SPECIES_MAGIKARP,   150},
    {SPECIES_TENTACOOL,  300},
    {SPECIES_GOLDEEN,    400},
    {SPECIES_LOTAD,      350},
    {SPECIES_WINGULL,    350},
    {SPECIES_SURSKIT,    450},
    {SPECIES_LUVDISC,    500},
    {SPECIES_HORSEA,     500},
    {SPECIES_FEEBAS,    1500},
    {SPECIES_CORPHISH,   450},
    {SPECIES_BARBOACH,   450},
    {SPECIES_CARVANHA,   600},
};

enum {
    APPRAISE_OK,
    APPRAISE_NOT_FISH,
    APPRAISE_LAST_MON,
    APPRAISE_EGG,
};

static s32 GetFishIndex(u16 species)
{
    u32 i;
    for (i = 0; i < ARRAY_COUNT(sFishPrices); i++)
        if (sFishPrices[i].species == species)
            return i;
    return -1;
}

static u32 GetFishPrice(struct Pokemon *mon, s32 index)
{
    return sFishPrices[index].price + 20 * GetMonData(mon, MON_DATA_LEVEL);
}

// VAR_0x8004 = party slot. Result: APPRAISE_*; STR_VAR_3 = species, STR_VAR_2 = price
// (STR_VAR_1 is used by the money box).
void FishmongerAppraise(void)
{
    struct Pokemon *mon = &gPlayerParty[gSpecialVar_0x8004];
    s32 index;

    if (GetMonData(mon, MON_DATA_IS_EGG))
    {
        gSpecialVar_Result = APPRAISE_EGG;
        return;
    }
    StringCopy(gStringVar3, GetSpeciesName(GetMonData(mon, MON_DATA_SPECIES)));
    index = GetFishIndex(GetMonData(mon, MON_DATA_SPECIES));
    if (index < 0)
    {
        gSpecialVar_Result = APPRAISE_NOT_FISH;
        return;
    }
    if (CalculatePlayerPartyCount() <= 1)
    {
        gSpecialVar_Result = APPRAISE_LAST_MON;
        return;
    }
    ConvertIntToDecimalStringN(gStringVar2, GetFishPrice(mon, index), STR_CONV_MODE_LEFT_ALIGN, 5);
    gSpecialVar_Result = APPRAISE_OK;
}

// VAR_0x8004 = party slot (already appraised). Result: TRUE if this species was never sold
// before. The held item goes back to the bag.
void FishmongerSell(void)
{
    struct Pokemon *mon = &gPlayerParty[gSpecialVar_0x8004];
    s32 index = GetFishIndex(GetMonData(mon, MON_DATA_SPECIES));
    u16 item = GetMonData(mon, MON_DATA_HELD_ITEM);
    u16 mask = VarGet(VAR_FISH_SOLD_MASK);

    if (index < 0)
    {
        gSpecialVar_Result = FALSE;
        return;
    }
    AddMoney(&gSaveBlock1Ptr->money, GetFishPrice(mon, index));
    if (item != ITEM_NONE)
        AddBagItem(item, 1);
    gSpecialVar_Result = !(mask & (1 << index));
    VarSet(VAR_FISH_SOLD_MASK, mask | (1 << index));
    ZeroMonData(mon);
    CompactPartySlots();
    CalculatePlayerPartyCount();
}
