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

static u32 GetRareMultiplier(void);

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
    u32 total = 0, roll, i, mult = GetRareMultiplier();

    if (!IsFishingBaitActive())
        return FALSE;
    table = GetBaitTable(bait);
    // the first entry is the common one; the others are boosted by the reel quality
    for (i = 0; table[i].species; i++)
        total += table[i].weight * (i ? mult : 1);
    roll = Random() % total;
    for (i = 0; table[i + 1].species && roll >= table[i].weight * (i ? mult : 1); i++)
        roll -= table[i].weight * (i ? mult : 1);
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

// ---------------------------------------------------------------- reel minigame
// A vertical track beside the player: the hooked Pokémon darts up and down, and the
// player keeps the catch zone over it by holding A (the zone rises) or letting go (it
// sinks). The meter on the right fills while the Pokémon is inside the zone and drains
// while it is outside: full = caught, empty = it got away. How long the Pokémon stayed
// in the zone (the "quality") makes the bait's rarer Pokémon more likely.
#include "main.h"
#include "window.h"
#include "constants/rgb.h"

#define REEL_WIN_W       4  // tiles
#define REEL_WIN_H       12
#define TRACK_X          2
#define TRACK_Y          2
#define TRACK_W          18
#define TRACK_H          92
#define METER_X          23
#define METER_W          7
#define FISH_H           6
#define PROGRESS_MAX     1000
#define REEL_TIME_LIMIT  (30 * 60)
#define SUB              16  // positions in 1/16 px

// palette 15 (standard menu palette)
#define C_WHITE   1
#define C_DARK    2
#define C_LIGHT   3
#define C_RED     4
#define C_ORANGE  5
#define C_GREEN   6
#define C_LGREEN  7
#define C_BLUE    8
#define C_LBLUE   9

static EWRAM_DATA struct {
    u8 windowId;
    u8 difficulty;
    s16 zonePos;    // top of the catch zone, SUB units from the track top
    s16 zoneVel;
    s16 fishPos;    // top of the fish, SUB units
    s16 fishTarget;
    u16 retarget;
    s16 progress;
    u16 frames;
    u16 framesIn;
    u8 quality;
} sReel = {0};

// tuned with dev_scripts/fishing/reel_sim.py (a player reacting 10-24 frames late)
static u32 ReelZoneHeight(void) { return 32 - 3 * sReel.difficulty; }

static u32 GetBaitDifficulty(void)
{
    if (!IsFishingBaitActive())
        return 0;
    switch (VarGet(VAR_FISHING_BAIT))
    {
    case ITEM_BAIT_SEAWEED: return 1;
    case ITEM_BAIT_SPICY:
    case ITEM_BAIT_SHINY:   return 2;
    default:                return 0;
    }
}

static void ReelDraw(void)
{
    u8 w = sReel.windowId;
    u32 zh = ReelZoneHeight();
    u32 zy = sReel.zonePos / SUB, fy = sReel.fishPos / SUB;
    u32 meter = (TRACK_H * sReel.progress) / PROGRESS_MAX;
    bool32 inside = (fy + FISH_H > zy) && (fy < zy + zh);

    FillWindowPixelBuffer(w, PIXEL_FILL(C_WHITE));
    // frames
    FillWindowPixelRect(w, PIXEL_FILL(C_DARK), TRACK_X - 1, TRACK_Y - 1, TRACK_W + 2, TRACK_H + 2);
    FillWindowPixelRect(w, PIXEL_FILL(C_DARK), METER_X - 1, TRACK_Y - 1, METER_W + 2, TRACK_H + 2);
    // water and catch zone
    FillWindowPixelRect(w, PIXEL_FILL(C_LBLUE), TRACK_X, TRACK_Y, TRACK_W, TRACK_H);
    // the zone is green; it gets darker while the Pokémon is inside it
    FillWindowPixelRect(w, PIXEL_FILL(inside ? C_GREEN : C_LGREEN), TRACK_X, TRACK_Y + zy, TRACK_W, zh);
    FillWindowPixelRect(w, PIXEL_FILL(inside ? C_DARK : C_GREEN), TRACK_X, TRACK_Y + zy, TRACK_W, 1);
    FillWindowPixelRect(w, PIXEL_FILL(inside ? C_DARK : C_GREEN), TRACK_X, TRACK_Y + zy + zh - 1, TRACK_W, 1);
    // the hooked Pokémon: a small fish silhouette (body, tail and eye)
    FillWindowPixelRect(w, PIXEL_FILL(C_ORANGE), TRACK_X + 5, TRACK_Y + fy + 1, 8, FISH_H - 2);
    FillWindowPixelRect(w, PIXEL_FILL(C_ORANGE), TRACK_X + 6, TRACK_Y + fy, 6, FISH_H);
    FillWindowPixelRect(w, PIXEL_FILL(C_RED), TRACK_X + 13, TRACK_Y + fy, 2, FISH_H);
    FillWindowPixelRect(w, PIXEL_FILL(C_DARK), TRACK_X + 7, TRACK_Y + fy + 2, 1, 1);
    // progress meter
    FillWindowPixelRect(w, PIXEL_FILL(C_LIGHT), METER_X, TRACK_Y, METER_W, TRACK_H);
    if (meter)
        FillWindowPixelRect(w, PIXEL_FILL(sReel.progress > PROGRESS_MAX / 4 ? C_GREEN : C_RED),
                            METER_X, TRACK_Y + TRACK_H - meter, METER_W, meter);
    CopyWindowToVram(w, COPYWIN_GFX);
}

void ReelGame_Start(void)
{
    struct WindowTemplate t = {
        .bg = 0,
        .tilemapLeft = 23,
        .tilemapTop = 2,
        .width = REEL_WIN_W,
        .height = REEL_WIN_H,
        .paletteNum = 15,
        .baseBlock = 0x8,
    };

    sReel.difficulty = GetBaitDifficulty();
    sReel.zonePos = (TRACK_H - ReelZoneHeight()) * SUB;
    sReel.zoneVel = 0;
    sReel.fishPos = (TRACK_H / 2) * SUB;
    sReel.fishTarget = sReel.fishPos;
    sReel.retarget = 30;
    sReel.progress = PROGRESS_MAX * 35 / 100;
    sReel.frames = sReel.framesIn = 0;
    sReel.quality = 0;
    sReel.windowId = AddWindow(&t);
    PutWindowTilemap(sReel.windowId);
    ReelDraw();
    CopyWindowToVram(sReel.windowId, COPYWIN_FULL);
}

static void ReelEnd(void)
{
    sReel.quality = sReel.frames ? (sReel.framesIn * 100) / sReel.frames : 0;
    ClearWindowTilemap(sReel.windowId);
    CopyWindowToVram(sReel.windowId, COPYWIN_MAP);
    RemoveWindow(sReel.windowId);
}

// Returns REEL_RUNNING, REEL_CAUGHT or REEL_ESCAPED.
u32 ReelGame_Update(void)
{
    s32 zh = ReelZoneHeight(), maxZone = (TRACK_H - zh) * SUB, maxFish = (TRACK_H - FISH_H) * SUB;
    s32 fishSpeed = 6 + 3 * sReel.difficulty;
    s32 fy, zy;

    // catch zone: A pulls it up, gravity pulls it down, it bounces softly at the ends
    if (JOY_HELD(A_BUTTON))
        sReel.zoneVel -= 3;
    else
        sReel.zoneVel += 2;
    sReel.zoneVel = max(-32, min(32, sReel.zoneVel));
    sReel.zonePos += sReel.zoneVel;
    if (sReel.zonePos > maxZone)
    {
        sReel.zonePos = maxZone;
        sReel.zoneVel = -sReel.zoneVel / 3;
    }
    else if (sReel.zonePos < 0)
    {
        sReel.zonePos = 0;
        sReel.zoneVel = 0;
    }

    // the Pokémon picks a new spot now and then, sometimes with a quick dart
    if (sReel.retarget == 0 || abs(sReel.fishTarget - sReel.fishPos) < fishSpeed)
    {
        sReel.fishTarget = Random() % (maxFish + 1);
        sReel.retarget = 20 + Random() % (50 - 10 * sReel.difficulty);
    }
    sReel.retarget--;
    {
        s32 speed = fishSpeed;
        if ((Random() % 64) < 2 + 2 * sReel.difficulty)
            speed *= 3;
        if (sReel.fishTarget > sReel.fishPos)
            sReel.fishPos = min(sReel.fishTarget, sReel.fishPos + speed);
        else
            sReel.fishPos = max(sReel.fishTarget, sReel.fishPos - speed);
    }

    fy = sReel.fishPos / SUB;
    zy = sReel.zonePos / SUB;
    sReel.frames++;
    if (fy + FISH_H > zy && fy < zy + zh)
    {
        sReel.framesIn++;
        sReel.progress += 6;
    }
    else
    {
        sReel.progress -= 2 + sReel.difficulty;
    }
    ReelDraw();

    if (sReel.progress >= PROGRESS_MAX)
    {
        ReelEnd();
        return REEL_CAUGHT;
    }
    if (sReel.progress <= 0 || sReel.frames >= REEL_TIME_LIMIT)
    {
        ReelEnd();
        return REEL_ESCAPED;
    }
    return REEL_RUNNING;
}

u32 ReelGame_GetQuality(void)
{
    return sReel.quality;
}

// After a catch, rare Pokémon get more weight the better the player reeled.
static u32 GetRareMultiplier(void)
{
    if (sReel.quality >= REEL_QUALITY_PERFECT)
        return 5;
    if (sReel.quality >= REEL_QUALITY_GOOD)
        return 3;
    if (sReel.quality >= 50)
        return 2;
    return 1;
}
