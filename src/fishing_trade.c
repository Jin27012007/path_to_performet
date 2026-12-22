// Lilycove fishing trade.
//  * Baits: using one from the bag puts it on the hook (VAR_FISHING_BAIT). While the player
//    still has that bait, every rod cast bites for sure and the Pokémon comes from the
//    bait's own table; one bait is spent per encounter.
//    Each bait has a day table (morning and day) and a night table (evening and night);
//    some Pokémon only bite at night.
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
#include "rtc.h"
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

// The first entry of each table is the common one; the others get rarer and are boosted by the
// reel minigame. Day = morning and day; night = evening and night.
static const struct BaitMon sBaitCommon[] = {
    {SPECIES_MAGIKARP,  5, 10, 60},
    {SPECIES_TENTACOOL, 5, 10, 30},
    {SPECIES_GOLDEEN,   8, 12, 10},
    {0},
};
static const struct BaitMon sBaitCommonNight[] = {
    {SPECIES_MAGIKARP,  5, 10, 50},
    {SPECIES_TENTACOOL, 5, 10, 30},
    {SPECIES_CHINCHOU,  8, 12, 20},
    {0},
};
static const struct BaitMon sBaitSeaweed[] = {
    {SPECIES_LOTAD,   5, 10, 50},
    {SPECIES_WINGULL, 6, 10, 35},
    {SPECIES_SURSKIT, 6, 10, 15},
    {0},
};
static const struct BaitMon sBaitSeaweedNight[] = {
    {SPECIES_LOTAD,   5, 10, 45},
    {SPECIES_SURSKIT, 6, 10, 30},
    {SPECIES_PSYDUCK, 8, 12, 25},
    {0},
};
static const struct BaitMon sBaitShiny[] = {
    {SPECIES_LUVDISC, 6, 12, 60},
    {SPECIES_HORSEA,  6, 12, 30},
    {SPECIES_FEEBAS,  6, 12, 10},
    {0},
};
static const struct BaitMon sBaitShinyNight[] = {
    {SPECIES_LUVDISC, 6, 12, 45},
    {SPECIES_STARYU,  8, 12, 40},
    {SPECIES_FEEBAS,  6, 12, 15},
    {0},
};
static const struct BaitMon sBaitSpicy[] = {
    {SPECIES_CORPHISH, 6, 12, 50},
    {SPECIES_BARBOACH, 6, 12, 35},
    {SPECIES_CARVANHA, 8, 12, 15},
    {0},
};
static const struct BaitMon sBaitSpicyNight[] = {
    {SPECIES_CARVANHA, 8, 12, 45},
    {SPECIES_BARBOACH, 6, 12, 30},
    {SPECIES_QWILFISH, 8, 12, 25},
    {0},
};

static u32 GetRareMultiplier(void);

static bool32 IsFishingNight(void)
{
    enum TimeOfDay time = GetTimeOfDay();
    return time == TIME_EVENING || time == TIME_NIGHT;
}

static const struct BaitMon *GetBaitTable(u16 item)
{
    bool32 night = IsFishingNight();
    switch (item)
    {
    case ITEM_BAIT_COMMON:  return night ? sBaitCommonNight : sBaitCommon;
    case ITEM_BAIT_SEAWEED: return night ? sBaitSeaweedNight : sBaitSeaweed;
    case ITEM_BAIT_SHINY:   return night ? sBaitShinyNight : sBaitShiny;
    case ITEM_BAIT_SPICY:   return night ? sBaitSpicyNight : sBaitSpicy;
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
    // night only
    {SPECIES_CHINCHOU,   550},
    {SPECIES_PSYDUCK,    450},
    {SPECIES_STARYU,     600},
    {SPECIES_QWILFISH,   650},
};
STATIC_ASSERT(ARRAY_COUNT(sFishPrices) <= 16, FishSoldMaskHas16Bits);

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
#include "palette.h"
#include "window.h"
#include "constants/rgb.h"

#define REEL_WIN_W       5  // tiles
#define REEL_WIN_H       12
#define REEL_PAL         13 // BG palette slot free on the field (tilesets use 0-12)
#define TRACK_X          4
#define TRACK_Y          4
#define TRACK_W          22
#define TRACK_H          88
#define METER_X          29
#define METER_W          7
#define FISH_H           6  // hit box; the Magikarp is drawn centered on it
#define FISH_MARGIN      3  // keeps the drawing inside the water
#define MAGIKARP_W       18
#define MAGIKARP_H       12
#define PROGRESS_MAX     1000
#define REEL_TIME_LIMIT  (30 * 60)
#define SUB              16  // positions in 1/16 px

// palette and Magikarp from dev_scripts/fishing/reel_art.py
enum {
    C_CLEAR, C_WATER_1, C_WATER_2, C_WATER_3, C_WOOD, C_WOOD_DARK, C_OUTLINE,
    C_ZONE_LIGHT, C_ZONE, C_ZONE_DARK, C_KARP, C_KARP_DARK, C_GOLD, C_WHITE, C_SLOT, C_LOW,
};
static const u16 sReelPalette[16] = {
    RGB(0, 0, 0), RGB(21, 28, 31), RGB(14, 23, 30), RGB(9, 17, 27), RGB(28, 22, 14), RGB(20, 13, 7), RGB(6, 5, 7), RGB(23, 31, 19), RGB(13, 26, 12), RGB(5, 18, 9), RGB(30, 14, 8), RGB(22, 7, 6), RGB(31, 27, 11), RGB(31, 31, 31), RGB(11, 9, 12), RGB(29, 9, 9),
};
static const u8 sMagikarpPixels[MAGIKARP_H][MAGIKARP_W] = {
    { 0,  0,  0,  0,  0,  0, 12,  0,  0, 12,  0,  0, 12,  0,  0,  0,  0,  0},
    { 0,  0,  0,  0,  0, 12, 12, 12, 12, 12, 12, 12, 12, 12,  0,  0,  0,  0},
    { 0,  0,  0,  0,  6,  6,  6,  6,  6,  6,  6,  6,  6,  6,  0,  0,  0,  0},
    { 0,  0,  0,  6, 10, 13, 13, 13, 10, 10, 10, 10, 10, 10, 10,  6, 12, 12},
    { 0,  0,  6, 10, 13,  6,  6, 13, 10, 11, 10, 10, 11, 10, 10,  6, 12, 12},
    { 0,  6, 10, 10, 13, 13, 13, 10, 10, 10, 10, 10, 10, 10, 10, 10, 12, 12},
    { 6, 13, 13, 10, 10, 10, 10, 10, 10, 11, 10, 10, 11, 10, 10,  6, 12, 12},
    {13,  6,  6, 13, 10, 10, 10, 10, 10, 10, 10, 10, 10, 10, 10,  6, 12, 12},
    { 6, 13, 13, 10, 13, 13, 13, 13, 10, 10, 10, 11, 10, 10,  6,  0, 12, 12},
    {12,  6, 10, 13, 13, 13, 13, 13, 13, 13, 10, 10, 10,  6,  0,  0,  0,  0},
    {12,  0,  6,  6,  6,  6,  6,  6,  6,  6,  6,  6,  6,  0,  0,  0,  0,  0},
    { 0,  0,  0,  0, 12, 12,  0,  0,  0,  0,  0, 12, 12,  0,  0,  0,  0,  0},
};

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
    u8 tick;        // animation counter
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

#define RECT(c, x, y, w, h) FillWindowPixelRect(win, PIXEL_FILL(c), x, y, w, h)

// a rectangle with its corners cut, for the frame, the zone and the meter
static void RoundRect(u8 win, u8 color, u32 x, u32 y, u32 w, u32 h)
{
    RECT(color, x + 1, y, w - 2, h);
    RECT(color, x, y + 1, w, h - 2);
}

static void DrawMagikarp(u8 win, s32 x, s32 y, bool32 wiggle)
{
    s32 i, j;
    for (j = 0; j < MAGIKARP_H; j++)
    {
        for (i = 0; i < MAGIKARP_W; i++)
        {
            u8 c = sMagikarpPixels[j][i];
            // the tail (last 3 columns) flaps one pixel up and down
            s32 dy = (wiggle && i >= MAGIKARP_W - 3) ? -1 : 0;
            if (c)
                RECT(c, x + i, y + j + dy, 1, 1);
        }
    }
}

static void ReelDraw(void)
{
    u8 win = sReel.windowId;
    s32 zh = ReelZoneHeight();
    s32 zy = sReel.zonePos / SUB, fy = sReel.fishPos / SUB;
    s32 meter = (TRACK_H * sReel.progress) / PROGRESS_MAX;
    bool32 inside = (fy + FISH_H > zy) && (fy < zy + zh);
    u32 i, t = sReel.tick;

    FillWindowPixelBuffer(win, PIXEL_FILL(C_CLEAR));
    // wooden frame with a dark rim and lighter planks
    RoundRect(win, C_OUTLINE, 0, 0, REEL_WIN_W * 8, REEL_WIN_H * 8);
    RoundRect(win, C_WOOD_DARK, 1, 1, REEL_WIN_W * 8 - 2, REEL_WIN_H * 8 - 2);
    RoundRect(win, C_WOOD, 2, 2, REEL_WIN_W * 8 - 4, REEL_WIN_H * 8 - 4);
    for (i = 12; i < REEL_WIN_H * 8 - 4; i += 16)
        RECT(C_WOOD_DARK, 2, i, REEL_WIN_W * 8 - 4, 1);
    // water: three bands getting deeper, a wavy surface and a few rising bubbles
    RECT(C_OUTLINE, TRACK_X - 1, TRACK_Y - 1, TRACK_W + 2, TRACK_H + 2);
    RECT(C_WATER_1, TRACK_X, TRACK_Y, TRACK_W, TRACK_H / 3);
    RECT(C_WATER_2, TRACK_X, TRACK_Y + TRACK_H / 3, TRACK_W, TRACK_H / 3);
    RECT(C_WATER_3, TRACK_X, TRACK_Y + 2 * (TRACK_H / 3), TRACK_W, TRACK_H - 2 * (TRACK_H / 3));
    for (i = 0; i < TRACK_W; i++)
        if (((i + t / 8) % 6) < 3)
            RECT(C_WHITE, TRACK_X + i, TRACK_Y, 1, 1);
    for (i = 0; i < 3; i++)
    {
        u32 by = (TRACK_H - 1) - ((t / 2 + i * 31) % (TRACK_H - 2));
        u32 bx = 3 + i * 7 + ((t / 16 + i) % 2);
        RECT(C_WHITE, TRACK_X + bx, TRACK_Y + by, 1, 1);
    }
    // catch zone: rounded, with a light top edge; brighter while the Magikarp is inside
    RoundRect(win, C_ZONE_DARK, TRACK_X, TRACK_Y + zy, TRACK_W, zh);
    RoundRect(win, inside ? C_ZONE_LIGHT : C_ZONE, TRACK_X + 1, TRACK_Y + zy + 1, TRACK_W - 2, zh - 2);
    RECT(C_WHITE, TRACK_X + 3, TRACK_Y + zy + 2, TRACK_W - 6, 1);
    // Magikarp, centered on its hit box
    DrawMagikarp(win, TRACK_X + (TRACK_W - MAGIKARP_W) / 2, TRACK_Y + fy + FISH_H / 2 - MAGIKARP_H / 2,
                 (t / (inside ? 4 : 8)) % 2);
    // meter: dark slot, filled from the bottom (green, red when almost empty), with ticks
    RoundRect(win, C_OUTLINE, METER_X - 1, TRACK_Y - 1, METER_W + 2, TRACK_H + 2);
    RECT(C_SLOT, METER_X, TRACK_Y, METER_W, TRACK_H);
    if (meter > 0)
    {
        u8 c = sReel.progress > PROGRESS_MAX / 4 ? C_ZONE : C_LOW;
        RECT(c, METER_X, TRACK_Y + TRACK_H - meter, METER_W, meter);
        RECT(sReel.progress > PROGRESS_MAX / 4 ? C_ZONE_LIGHT : C_WHITE, METER_X + 1, TRACK_Y + TRACK_H - meter, 1, meter);
    }
    for (i = 1; i < 4; i++)
        RECT(C_OUTLINE, METER_X + METER_W - 2, TRACK_Y + (TRACK_H * i) / 4, 2, 1);
    CopyWindowToVram(win, COPYWIN_GFX);
    sReel.tick++;
}

#undef RECT

void ReelGame_Start(void)
{
    struct WindowTemplate t = {
        .bg = 0,
        .tilemapLeft = 22,
        .tilemapTop = 2,
        .width = REEL_WIN_W,
        .height = REEL_WIN_H,
        .paletteNum = REEL_PAL,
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
    sReel.tick = 0;
    LoadPalette(sReelPalette, BG_PLTT_ID(REEL_PAL), PLTT_SIZE_4BPP);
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
    s32 zh = ReelZoneHeight(), maxZone = (TRACK_H - zh) * SUB, maxFish = (TRACK_H - FISH_H - FISH_MARGIN * 2) * SUB;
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
        sReel.fishTarget = FISH_MARGIN * SUB + Random() % (maxFish + 1);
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
