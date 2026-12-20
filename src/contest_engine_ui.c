// Motor de Concursos - screen (240x160), built from the original Contest graphics.
// The contest interface (BG2: contestant boxes, message box, blue move boxes), the speech-bubble
// symbols and the APPLAUSE meter are the Emerald ones. The stage (BG3) and two of the three judges
// were generated from the original art; the original judge sits in the middle.
// The screen only shows and collects choices; every rule lives in src/contest_engine.c.
#include "global.h"
#include "battle.h"
#include "battle_anim.h"
#include "battle_gfx_sfx_util.h"
#include "bg.h"
#include "contest.h"
#include "contest_engine.h"
#include "contest_engine_items.h"
#include "item.h"
#include "decompress.h"
#include "event_data.h"
#include "field_screen_effect.h"
#include "script.h"
#include "gpu_regs.h"
#include "graphics.h"
#include "main.h"
#include "malloc.h"
#include "menu.h"
#include "menu_helpers.h"
#include "move.h"
#include "overworld.h"
#include "palette.h"
#include "pokemon.h"
#include "random.h"
#include "scanline_effect.h"
#include "sound.h"
#include "sprite.h"
#include "string_util.h"
#include "task.h"
#include "text.h"
#include "trig.h"
#include "trainer_pokemon_sprites.h"
#include "window.h"
#include "data.h"
#include "util.h"
#include "constants/abilities.h"
#include "constants/battle.h"
#include "constants/battle_anim.h"
#include "constants/rgb.h"
#include "constants/songs.h"

extern const u8 gContestApplauseMeterGfx[];
extern const u16 gContestPal[];

enum
{
    WIN_MSG,
    WIN_NAME0, WIN_NAME1, WIN_NAME2, WIN_NAME3,
    WIN_STAT0, WIN_STAT1, WIN_STAT2, WIN_STAT3,
    WIN_ORD0, WIN_ORD1, WIN_ORD2, WIN_ORD3,
    WIN_MLIST,
    WIN_MINFO,
    WIN_MDESC,
    WIN_RESULT,
    WIN_RSIDE,
    WIN_COUNT
};

#define TEXT_PAL    15
#define MSG_COUNT   14
#define MSG_LEN     112
#define MSG_WIDTH   134     // pixels inside the pink message box

// BG2 layouts
enum { LAYOUT_STAGE, LAYOUT_MENU, LAYOUT_RESULTS };

#define TAG_CE_JUDGE        0xCE00  // + judge (sheet and palette)
#define TAG_CE_SYMBOLS      0xCE10
#define TAG_CE_APPLAUSE     0xCE20
#define TAG_CE_HAZARD       0xCE40  // + CE_HAZARD_*

// same VRAM layout as the original Contest, because the move animations write to it directly:
// BG1 (char base 2, map 30, 32x64) is the animation layer, BG3 (map 26, tiles from 256) the stage
static const struct BgTemplate sBgTemplates[] =
{
    { .bg = 0, .charBaseIndex = 0, .mapBaseIndex = 24, .screenSize = 0, .paletteMode = 0, .priority = 0, .baseTile = 0 },
    { .bg = 1, .charBaseIndex = 2, .mapBaseIndex = 30, .screenSize = 2, .paletteMode = 0, .priority = 1, .baseTile = 0 },
    // the interface is above the animation layer, as in the original: effects only show on the stage
    { .bg = 2, .charBaseIndex = 0, .mapBaseIndex = 28, .screenSize = 0, .paletteMode = 0, .priority = 0, .baseTile = 0 },
    { .bg = 3, .charBaseIndex = 0, .mapBaseIndex = 26, .screenSize = 0, .paletteMode = 0, .priority = 3, .baseTile = 0 },
};

// tiles 0-255: interface, 256-511: audience, windows from 512
static const struct WindowTemplate sWindowTemplates[] =
{
    [WIN_MSG]    = { .bg = 0, .tilemapLeft = 1,  .tilemapTop = 15, .width = 17, .height = 4,  .paletteNum = TEXT_PAL, .baseBlock = 512 },
    [WIN_NAME0]  = { .bg = 0, .tilemapLeft = 18, .tilemapTop = 0,  .width = 12, .height = 2,  .paletteNum = TEXT_PAL, .baseBlock = 580 },
    [WIN_NAME1]  = { .bg = 0, .tilemapLeft = 18, .tilemapTop = 5,  .width = 12, .height = 2,  .paletteNum = TEXT_PAL, .baseBlock = 604 },
    [WIN_NAME2]  = { .bg = 0, .tilemapLeft = 18, .tilemapTop = 10, .width = 12, .height = 2,  .paletteNum = TEXT_PAL, .baseBlock = 628 },
    [WIN_NAME3]  = { .bg = 0, .tilemapLeft = 18, .tilemapTop = 15, .width = 12, .height = 2,  .paletteNum = TEXT_PAL, .baseBlock = 652 },
    [WIN_STAT0]  = { .bg = 0, .tilemapLeft = 22, .tilemapTop = 2,  .width = 8,  .height = 2,  .paletteNum = TEXT_PAL, .baseBlock = 676 },
    [WIN_STAT1]  = { .bg = 0, .tilemapLeft = 22, .tilemapTop = 7,  .width = 8,  .height = 2,  .paletteNum = TEXT_PAL, .baseBlock = 692 },
    [WIN_STAT2]  = { .bg = 0, .tilemapLeft = 22, .tilemapTop = 12, .width = 8,  .height = 2,  .paletteNum = TEXT_PAL, .baseBlock = 708 },
    [WIN_STAT3]  = { .bg = 0, .tilemapLeft = 22, .tilemapTop = 17, .width = 8,  .height = 2,  .paletteNum = TEXT_PAL, .baseBlock = 724 },
    [WIN_ORD0]   = { .bg = 0, .tilemapLeft = 20, .tilemapTop = 2,  .width = 2,  .height = 2,  .paletteNum = TEXT_PAL, .baseBlock = 740 },
    [WIN_ORD1]   = { .bg = 0, .tilemapLeft = 20, .tilemapTop = 7,  .width = 2,  .height = 2,  .paletteNum = TEXT_PAL, .baseBlock = 744 },
    [WIN_ORD2]   = { .bg = 0, .tilemapLeft = 20, .tilemapTop = 12, .width = 2,  .height = 2,  .paletteNum = TEXT_PAL, .baseBlock = 748 },
    [WIN_ORD3]   = { .bg = 0, .tilemapLeft = 20, .tilemapTop = 17, .width = 2,  .height = 2,  .paletteNum = TEXT_PAL, .baseBlock = 752 },
    [WIN_MLIST]  = { .bg = 0, .tilemapLeft = 1,  .tilemapTop = 11, .width = 8,  .height = 8,  .paletteNum = TEXT_PAL, .baseBlock = 756 },
    [WIN_MINFO]  = { .bg = 0, .tilemapLeft = 11, .tilemapTop = 11, .width = 18, .height = 2,  .paletteNum = TEXT_PAL, .baseBlock = 820 },
    [WIN_MDESC]  = { .bg = 0, .tilemapLeft = 11, .tilemapTop = 15, .width = 18, .height = 4,  .paletteNum = TEXT_PAL, .baseBlock = 856 },
    // only shown once the cards and the menu are gone, so it reuses their tiles
    [WIN_RESULT] = { .bg = 0, .tilemapLeft = 1,  .tilemapTop = 1,  .width = 28, .height = 12, .paletteNum = TEXT_PAL, .baseBlock = 580 },
    [WIN_RSIDE]  = { .bg = 0, .tilemapLeft = 19, .tilemapTop = 15, .width = 10, .height = 4,  .paletteNum = TEXT_PAL, .baseBlock = 930 },
    DUMMY_WIN_TEMPLATE
};

// text palette (slot 15)
enum
{
    TC_DARK = 1, TC_RED, TC_GREEN, TC_BLUE, TC_YELLOW, TC_LIGHT_GREEN, TC_LIGHT_BLUE,
    TC_SHADOW, TC_NAVY, TC_DISABLED, TC_LIGHT_RED, TC_WHITE, TC_BAR_MID, TC_BAR_HIGH,
};
static const u16 sTextPal[16] =
{
    RGB(0, 0, 0), RGB(9, 9, 9), RGB(27, 6, 6), RGB(4, 18, 4), RGB(5, 9, 27), RGB(31, 28, 10),
    RGB(20, 27, 20), RGB(20, 23, 31), RGB(26, 26, 25), RGB(5, 6, 11), RGB(17, 18, 21),
    RGB(31, 22, 22), RGB(31, 31, 31), RGB(31, 17, 2), RGB(7, 25, 7), RGB(31, 31, 31),
};

// on the yellow / green boxes and the pink message box
static const u8 sColorDark[]  = { TEXT_COLOR_TRANSPARENT, TC_DARK, TC_SHADOW };
static const u8 sColorRed[]   = { TEXT_COLOR_TRANSPARENT, TC_RED, TC_LIGHT_RED };
static const u8 sColorGreen[] = { TEXT_COLOR_TRANSPARENT, TC_GREEN, TC_LIGHT_GREEN };
static const u8 sColorBlue[]  = { TEXT_COLOR_TRANSPARENT, TC_BLUE, TC_LIGHT_BLUE };
// on the blue boxes
static const u8 sColorWhite[]    = { TEXT_COLOR_TRANSPARENT, TC_WHITE, TC_NAVY };
static const u8 sColorYellow[]   = { TEXT_COLOR_TRANSPARENT, TC_YELLOW, TC_NAVY };
static const u8 sColorDisabled[] = { TEXT_COLOR_TRANSPARENT, TC_DISABLED, TC_NAVY };
static const u8 sColorPink[]     = { TEXT_COLOR_TRANSPARENT, TC_LIGHT_RED, TC_NAVY };
static const u8 sColorMint[]     = { TEXT_COLOR_TRANSPARENT, TC_LIGHT_GREEN, TC_NAVY };

// stage drawn with SpriteCook from the original one (dev_scripts/contest_engine/convert_art.py):
// 18x14 tiles in tiles 256-511, palettes 9-12 (1 and 14 are taken by the move animations)
#define STAGE_PAL           9
#define STAGE_PAL_SOURCE    11  // palette numbers stored in stage.bin
static const u32 sStageGfx[] = INCBIN_U32("graphics/contest_engine/stage_tiles.4bpp");
static const u16 sStageTilemap[] = INCBIN_U16("graphics/contest_engine/stage.bin");
static const u16 sStagePal[] = INCBIN_U16("graphics/contest_engine/stage.gbapal");

// the panel: two new judges drawn after the original one, at his sides behind one long desk
static const u32 sJudgeWomanGfx[] = INCBIN_U32("graphics/contest_engine/judge_woman.4bpp");
static const u16 sJudgeWomanPal[] = INCBIN_U16("graphics/contest_engine/judge_woman.gbapal");
static const u32 sJudgeYoungGfx[] = INCBIN_U32("graphics/contest_engine/judge_young.4bpp");
static const u16 sJudgeYoungPal[] = INCBIN_U16("graphics/contest_engine/judge_young.gbapal");
static const s16 sJudgeX[CE_JUDGES] = { 26, 73, 120 };
#define JUDGE_Y     52
#define TAG_CE_RESERVED     0xCE30  // OBJ palettes 0-3: the performer uses 2, as in battle animations

static const struct OamData sOam_Judge =
{
    .shape = SPRITE_SHAPE(64x64), .size = SPRITE_SIZE(64x64), .priority = 3,
};
static const struct OamData sOam_Symbol =
{
    .shape = SPRITE_SHAPE(16x16), .size = SPRITE_SIZE(16x16), .priority = 2,
};
static const struct OamData sOam_Applause =
{
    .shape = SPRITE_SHAPE(64x32), .size = SPRITE_SIZE(64x32), .priority = 2,
};
static const struct CompressedSpriteSheet sSheet_Judge    = { gContestJudgeGfx, 0x800, TAG_CE_JUDGE + 1 };
static const struct SpriteSheet sSheet_JudgeWoman = { sJudgeWomanGfx, 0x800, TAG_CE_JUDGE + 0 };
static const struct SpriteSheet sSheet_JudgeYoung = { sJudgeYoungGfx, 0x800, TAG_CE_JUDGE + 2 };
static const struct SpritePalette sPal_Judges[CE_JUDGES] =
{
    { sJudgeWomanPal, TAG_CE_JUDGE + 0 },
    { gContest2Pal,   TAG_CE_JUDGE + 1 },
    { sJudgeYoungPal, TAG_CE_JUDGE + 2 },
};
static const struct CompressedSpriteSheet sSheet_Symbols  = { gContestJudgeSymbolsGfx, 0x380, TAG_CE_SYMBOLS };
static const struct CompressedSpriteSheet sSheet_Applause = { gContestApplauseGfx, 0x400, TAG_CE_APPLAUSE };
static const struct SpritePalette sPal_Symbols  = { gContestJudgeSymbolsPal, TAG_CE_SYMBOLS };
static const struct SpritePalette sPal_Applause = { gContestPal, TAG_CE_APPLAUSE };
static const struct SpriteTemplate sTemplate_Judge =
{
    .tileTag = TAG_CE_JUDGE, .paletteTag = TAG_CE_JUDGE, .oam = &sOam_Judge,
    .anims = gDummySpriteAnimTable, .affineAnims = gDummySpriteAffineAnimTable, .callback = SpriteCallbackDummy,
};
static const struct SpriteTemplate sTemplate_Symbol =
{
    .tileTag = TAG_CE_SYMBOLS, .paletteTag = TAG_CE_SYMBOLS, .oam = &sOam_Symbol,
    .anims = gDummySpriteAnimTable, .affineAnims = gDummySpriteAffineAnimTable, .callback = SpriteCallbackDummy,
};
static const struct SpriteTemplate sTemplate_Applause =
{
    .tileTag = TAG_CE_APPLAUSE, .paletteTag = TAG_CE_APPLAUSE, .oam = &sOam_Applause,
    .anims = gDummySpriteAnimTable, .affineAnims = gDummySpriteAffineAnimTable, .callback = SpriteCallbackDummy,
};

// judge_symbols.png frames
enum { SYM_SWIRL, SYM_EXCLAIM, SYM_DOUBLE_EXCLAIM, SYM_ONE, SYM_FOUR, SYM_QUESTION, SYM_STAR };

// blue box tiles of the interface (palette 0)
#define BOX_TL 0x008
#define BOX_T  0x009
#define BOX_TR 0x00A
#define BOX_L  0x00B
#define BOX_C  0x00C
#define BOX_R  0x00D
#define BOX_BL 0x00E
#define BOX_B  0x00F
#define BOX_BR 0x010

static const u8 sText_CatCool[]   = _("LEGAL");
static const u8 sText_CatBeauty[] = _("BELO");
static const u8 sText_CatCute[]   = _("FOFO");
static const u8 sText_CatSmart[]  = _("INTELIGENTE");
static const u8 sText_CatTough[]  = _("DURÃO");
static const u8 *const sCategoryNames[CONTEST_CATEGORIES_COUNT] =
{
    sText_CatCool, sText_CatBeauty, sText_CatCute, sText_CatSmart, sText_CatTough
};

// plural, for what the judges and the audience say
static const u8 *const sCategoryPlurals[CONTEST_CATEGORIES_COUNT] =
{
    COMPOUND_STRING("LEGAIS"), COMPOUND_STRING("BELOS"), COMPOUND_STRING("FOFOS"),
    COMPOUND_STRING("INTELIGENTES"), COMPOUND_STRING("DURÕES"),
};

// the panel, from the left: the two new judges beside the original one
static const u8 *const sJudgeNames[CE_JUDGES] =
{
    COMPOUND_STRING("Lis"), COMPOUND_STRING("Otávio"), COMPOUND_STRING("Téo"),
};

// what a judge thought, by CE_JR_* ({STR_VAR_1} = category of the move, plural)
static const u8 *const sJudgeThoughts[CE_JR_COUNT] =
{
    [CE_JR_FAV_CAT]  = COMPOUND_STRING("Adoro golpes {STR_VAR_1}!"),
    [CE_JR_THEME]    = COMPOUND_STRING("Combina com o concurso!"),
    [CE_JR_COMBO]    = COMPOUND_STRING("Que combo bem executado!"),
    [CE_JR_ORIGINAL] = COMPOUND_STRING("Ninguém tinha mostrado isso!"),
    [CE_JR_STRONG]   = COMPOUND_STRING("Que apresentação forte!"),
    [CE_JR_IMPACT]   = COMPOUND_STRING("Que presença de palco!"),
    [CE_JR_BAD_CAT]  = COMPOUND_STRING("Golpes {STR_VAR_1} não me agradam."),
    [CE_JR_REPEATED] = COMPOUND_STRING("Esse golpe de novo?"),
    [CE_JR_RUDE]     = COMPOUND_STRING("Atrapalhar os outros é feio."),
    [CE_JR_WEAK]     = COMPOUND_STRING("Faltou impacto..."),
    [CE_JR_SLIP]     = COMPOUND_STRING("Vi aquele tropeço..."),
    [CE_JR_BROKE]    = COMPOUND_STRING("Largou a sequência no meio..."),
};

static const u8 sText_CondHes[] = _("Hesitação");
static const u8 sText_CondDes[] = _("Desgaste");
static const u8 sText_CondExa[] = _("Exaustão");
static const u8 sText_CondTor[] = _("Torpor");
static const u8 sText_CondRig[] = _("Rigidez");
static const u8 sText_CondDso[] = _("Desorientação");
static const u8 *const sConditionNames[CE_COND_COUNT] =
{
    NULL, sText_CondHes, sText_CondDes, sText_CondExa, sText_CondTor, sText_CondRig, sText_CondDso
};
static const u8 sText_CondShortHes[] = _("HES");
static const u8 sText_CondShortDes[] = _("DSG");
static const u8 sText_CondShortExa[] = _("EXA");
static const u8 sText_CondShortTor[] = _("TOR");
static const u8 sText_CondShortRig[] = _("RIG");
static const u8 sText_CondShortDso[] = _("DSO");
static const u8 *const sConditionShort[CE_COND_COUNT] =
{
    NULL, sText_CondShortHes, sText_CondShortDes, sText_CondShortExa, sText_CondShortTor, sText_CondShortRig, sText_CondShortDso
};

enum
{
    ST_FADE_IN,
    ST_INTRO,
    ST_START_ABILITIES,
    ST_ROUND_INTRO,
    ST_CHOOSE_MOVE,
    ST_SEALED,
    ST_ACTION,
    ST_SLIDE_IN,
    ST_HAZARD,
    ST_MOVE_NAME,
    ST_MOVE_ANIM,
    ST_ACTION_MESSAGES,
    ST_SLIDE_OUT,
    ST_ROUND_END,
    ST_RESULTS,
    ST_RESULTS_WAIT,
    ST_FADE_OUT,
    ST_EXIT,
};

struct CEScreen
{
    u8 state;
    u8 moveCursor;
    u8 msgCount;
    u8 msgIndex;
    u8 paMsgIndex;
    bool8 waitingInput;
    bool8 resultsShown;
    u8 layout;
    bool8 hall;
    u8 toContest[CE_PARTICIPANTS];
    u8 picSpriteId;
    u8 timer;
    u8 flashWho;            // card that shows the result tag of the last action
    bool8 hasComment;
    u8 lastWeather;         // the weather before the last action, to say which one ended
    bool8 hazardMsg;        // the first message tells what the performer stepped on
    u8 hazardSpriteIds[CE_HAZARD_COUNT][3];
    u8 judgeSpriteIds[CE_JUDGES];
    u8 symbolSpriteIds[CE_JUDGES];
    u8 applauseSpriteId;
    u16 iface[32 * 64];  // the whole original interface tilemap
    struct CEActionReport report;
    u8 messages[MSG_COUNT][MSG_LEN];
    u8 buffer[128];
};

static EWRAM_DATA struct CEScreen *sScreen = NULL;

static void CB2_InitContestEngine(void);
static void Task_ContestEngine(u8 taskId);

// ---------------------------------------------------------------- setup of the Contest
static void LoadPlayerParticipant(struct CEParticipant *p, struct Pokemon *mon)
{
    u32 i;
    p->species = GetMonData(mon, MON_DATA_SPECIES);
    p->personality = GetMonData(mon, MON_DATA_PERSONALITY);
    p->isShiny = GetMonData(mon, MON_DATA_IS_SHINY);
    GetMonData(mon, MON_DATA_NICKNAME, p->nickname);
    StringGet_Nickname(p->nickname);
    StringCopy(p->trainerName, gSaveBlock2Ptr->playerName);
    for (i = 0; i < MAX_MON_MOVES; i++)
        p->moves[i] = GetMonData(mon, MON_DATA_MOVE1 + i);
    p->feat[CONTEST_CATEGORY_COOL] = GetMonData(mon, MON_DATA_COOL);
    p->feat[CONTEST_CATEGORY_BEAUTY] = GetMonData(mon, MON_DATA_BEAUTY);
    p->feat[CONTEST_CATEGORY_CUTE] = GetMonData(mon, MON_DATA_CUTE);
    p->feat[CONTEST_CATEGORY_SMART] = GetMonData(mon, MON_DATA_SMART);
    p->feat[CONTEST_CATEGORY_TOUGH] = GetMonData(mon, MON_DATA_TOUGH);
    p->nature = GetNature(mon);
    p->ability = GetMonAbility(mon);
    p->item = GetMonData(mon, MON_DATA_HELD_ITEM);
    // the four trainings are not stored in the save yet: everybody starts at 0
    memset(p->training, 0, sizeof(p->training));
}

static void LoadOpponentParticipant(struct CEParticipant *p, const struct ContestPokemon *o, u8 nature)
{
    u32 i;
    p->species = o->species;
    p->personality = o->personality;
    p->isShiny = FALSE;
    StringCopy(p->nickname, o->nickname);
    StringCopy(p->trainerName, o->trainerName);
    for (i = 0; i < MAX_MON_MOVES; i++)
        p->moves[i] = o->moves[i];
    p->feat[CONTEST_CATEGORY_COOL] = o->cool;
    p->feat[CONTEST_CATEGORY_BEAUTY] = o->beauty;
    p->feat[CONTEST_CATEGORY_CUTE] = o->cute;
    p->feat[CONTEST_CATEGORY_SMART] = o->smart;
    p->feat[CONTEST_CATEGORY_TOUGH] = o->tough;
    p->nature = nature;
    // the rivals' data has no ability: the species' one chosen by the personality, as in the wild
    p->ability = GetAbilityBySpecies(o->species, o->personality & 1);
    if (p->ability == ABILITY_NONE)
        p->ability = GetAbilityBySpecies(o->species, 0);
    memset(p->training, 0, sizeof(p->training));
}

// The Contest Hall: the receptionist already chose the category, the rank's three rivals
// (gContestMons) and the player's Pokémon (gContestMonPartyIndex).
static void SetupHallContest(void)
{
    u32 i, n = 1;
    CE_Init(gContestEngine, gSpecialVar_ContestCategory, gSpecialVar_ContestRank, Random32());
    LoadPlayerParticipant(&gContestEngine->p[CE_PLAYER], &gPlayerParty[gContestMonPartyIndex]);
    StringCopy(gContestEngine->p[CE_PLAYER].trainerName, gSaveBlock2Ptr->playerName);
    sScreen->toContest[CE_PLAYER] = gContestPlayerMonIndex;
    for (i = 0; i < CONTESTANT_COUNT && n < CE_PARTICIPANTS; i++)
    {
        const struct ContestPokemon *o = &gContestMons[i];
        if (i == gContestPlayerMonIndex)
            continue;
        LoadOpponentParticipant(&gContestEngine->p[n], o, GetNatureFromPersonality(o->personality));
        gContestEngine->p[n].item = CEIt_ChooseRivalItem(gContestEngine, n);
        sScreen->toContest[n++] = i;
    }
}

// what the original results screen, ribbons, museum and TV read
static void WriteHallResults(void)
{
    struct ContestEngine *ce = gContestEngine;
    u32 i;
    for (i = 0; i < CE_PARTICIPANTS; i++)
    {
        u8 c = sScreen->toContest[i];
        gContestMonAppealPointTotals[c] = ce->finalPA[i];
        gContestMonRound1Points[c] = (ce->judgeAdjust[i] + 5) * 20;   // judges' evaluation
        gContestMonRound2Points[c] = ce->finalPA[i] * 20;             // appeal points
        gContestMonTotalPoints[c] = gContestMonRound1Points[c] + gContestMonRound2Points[c];
    }
    for (i = 0; i < CE_PARTICIPANTS; i++)
        gContestFinalStandings[sScreen->toContest[ce->ranking[i]]] = i;
}

static void FieldCB_ReturnFromHallContest(void)
{
    UnlockPlayerFieldControls();
    ScriptContext_Enable();
}

// ---------------------------------------------------------------- drawing helpers
// BG2: rows 0-19 of the original interface (boxes + message box); the menu swaps rows 10-19
// for the blue move boxes (rows 30-39), as the original does by scrolling.
static void FillBox(u16 *map, u8 x, u8 y, u8 w, u8 h)
{
    u32 i, j;
    for (j = 0; j < h; j++)
    {
        for (i = 0; i < w; i++)
        {
            u16 t = BOX_C;
            if (j == 0)          t = (i == 0) ? BOX_TL : (i == w - 1) ? BOX_TR : BOX_T;
            else if (j == h - 1) t = (i == 0) ? BOX_BL : (i == w - 1) ? BOX_BR : BOX_B;
            else if (i == 0)     t = BOX_L;
            else if (i == w - 1) t = BOX_R;
            map[(y + j) * 32 + x + i] = t;
        }
    }
}

static void SetLayout(u8 layout)
{
    u16 *map = GetBgTilemapBuffer(2);
    u32 i;
    memcpy(map, sScreen->iface, 32 * 20 * 2);
    if (layout == LAYOUT_MENU)
    {
        memcpy(map + 32 * 10, sScreen->iface + 32 * 30, 32 * 10 * 2);
        // the "/ APPEAL JAM" labels belong to the original heart display: keep the box plain
        for (i = 17; i <= 20; i++)
            map[11 * 32 + i] = map[12 * 32 + i] = BOX_C;
    }
    else if (layout == LAYOUT_RESULTS)
    {
        FillBox(map, 0, 0, 30, 14);
        FillBox(map, 18, 14, 12, 6);
    }
    sScreen->layout = layout;
    CopyBgTilemapBufferToVram(2);
}

static void Print(u8 win, u8 font, const u8 *str, u8 x, u8 y, const u8 *colors)
{
    AddTextPrinterParameterized3(win, font, x, y, colors, TEXT_SKIP_DRAW, str);
}

static void PrintRight(u8 win, u8 font, const u8 *str, u8 right, u8 y, const u8 *colors)
{
    s32 w = GetStringWidth(font, str, 0);
    Print(win, font, str, (w < right) ? right - w : 0, y, colors);
}

// "12,3" from a value where 100 = 1.0
static u8 *FormatPA(u8 *dst, s32 v)
{
    if (v < 0)
    {
        *dst++ = CHAR_HYPHEN;
        v = -v;
    }
    dst = ConvertIntToDecimalStringN(dst, v / 100, STR_CONV_MODE_LEFT_ALIGN, 3);
    *dst++ = CHAR_COMMA;
    dst = ConvertIntToDecimalStringN(dst, (v % 100) / 10, STR_CONV_MODE_LEFT_ALIGN, 1);
    *dst = EOS;
    return dst;
}

// ---------------------------------------------------------------- judges, audience, performer

// ---------------------------------------------------------------- the stage keeps the weather, terrain and hazards
// a tint over the whole stage for the weather, and over the floor (its last palette) for the terrain
static const u16 sWeatherTint[CE_WEATHER_COUNT][2] =
{
    [CE_WEATHER_RAIN] = { RGB(5, 9, 20), 6 },
    [CE_WEATHER_SUN]  = { RGB(31, 23, 6), 6 },
    [CE_WEATHER_SAND] = { RGB(24, 17, 6), 7 },
    [CE_WEATHER_HAIL] = { RGB(26, 29, 31), 6 },
};
static const u16 sTerrainTint[B_TERRAIN_COUNT][2] =
{
    [B_TERRAIN_ELECTRIC] = { RGB(31, 29, 4), 6 },
    [B_TERRAIN_GRASSY]   = { RGB(6, 22, 6), 7 },
    [B_TERRAIN_MISTY]    = { RGB(31, 17, 26), 6 },
    [B_TERRAIN_PSYCHIC]  = { RGB(22, 8, 28), 6 },
};

static u16 BlendColor(u16 c, u16 to, u8 coeff)
{
    s32 r = c & 31, g = (c >> 5) & 31, b = (c >> 10) & 31;
    r += ((to & 31) - r) * coeff / 16;
    g += (((to >> 5) & 31) - g) * coeff / 16;
    b += (((to >> 10) & 31) - b) * coeff / 16;
    return RGB(r, g, b);
}

// the stage palettes with the current weather and terrain (both buffers, so the animations keep them)
static void ApplyStageLook(void)
{
    const struct CEStage *st = &gContestEngine->stage;
    u16 pal[4 * 16];
    u32 i;
    for (i = 0; i < ARRAY_COUNT(pal); i++)
    {
        u16 c = sStagePal[i];
        if (i % 16 == 0)
        {
            pal[i] = c;
            continue;
        }
        if (st->terrain != B_TERRAIN_NONE && i >= 3 * 16)
            c = BlendColor(c, sTerrainTint[st->terrain][0], sTerrainTint[st->terrain][1]);
        if (st->weather != CE_WEATHER_NONE)
            c = BlendColor(c, sWeatherTint[st->weather][0], sWeatherTint[st->weather][1]);
        pal[i] = c;
    }
    LoadPalette(pal, BG_PLTT_ID(STAGE_PAL), sizeof(pal));
}

static const u16 sHazardAnimTags[CE_HAZARD_COUNT] =
{
    [CE_HAZARD_ROCKS]  = ANIM_TAG_STEALTH_ROCK,
    [CE_HAZARD_SPIKES] = ANIM_TAG_SPIKES,
    [CE_HAZARD_TOXIC]  = ANIM_TAG_TOXIC_SPIKES,
    [CE_HAZARD_WEB]    = ANIM_TAG_SPIDER_WEB,
};
// on the stage floor, around the performer: above the APPLAUSE meter and in the right corner
static const s16 sHazardPos[CE_HAZARD_COUNT][3][2] =
{
    [CE_HAZARD_ROCKS]  = { { 10, 60 }, { 136, 58 }, { 136, 58 } },
    [CE_HAZARD_SPIKES] = { { 126, 106 }, { 139, 97 }, { 114, 110 } },
    [CE_HAZARD_TOXIC]  = { { 14, 72 }, { 33, 74 }, { 52, 72 } },
    [CE_HAZARD_WEB]    = { { 131, 76 }, { 131, 76 }, { 131, 76 } },
};
// behind the performer, on the stage floor (the rocks and the web are in front of the desk)
static const struct OamData sOam_Hazard =
{
    .shape = SPRITE_SHAPE(16x16), .size = SPRITE_SIZE(16x16), .priority = 3,
};
static const struct OamData sOam_Web =
{
    .affineMode = ST_OAM_AFFINE_NORMAL, .shape = SPRITE_SHAPE(64x64), .size = SPRITE_SIZE(64x64), .priority = 3,
};
static const union AffineAnimCmd sAffineAnim_WebSmall[] =
{
    AFFINEANIMCMD_FRAME(128, 128, 0, 0),
    AFFINEANIMCMD_END,
};
static const union AffineAnimCmd *const sAffineAnims_Web[] = { sAffineAnim_WebSmall };

// the rocks float
static void SpriteCB_FloatingRock(struct Sprite *sprite)
{
    sprite->data[0] = (sprite->data[0] + 3) & 0xFF;
    sprite->y2 = Sin(sprite->data[0], 3);
}

static void CreateHazardSprites(void)
{
    u32 h, k;
    for (h = 0; h < CE_HAZARD_COUNT; h++)
    {
        const struct BattleAnimation *a = &gBattleAnimTable[GET_TRUE_SPRITE_INDEX(sHazardAnimTags[h])];
        struct CompressedSpriteSheet sheet = a->pic;
        struct SpritePalette pal = a->palette;
        struct SpriteTemplate t =
        {
            .tileTag = TAG_CE_HAZARD + h, .paletteTag = TAG_CE_HAZARD + h, .oam = &sOam_Hazard,
            .anims = gDummySpriteAnimTable, .affineAnims = gDummySpriteAffineAnimTable,
            .callback = (h == CE_HAZARD_ROCKS) ? SpriteCB_FloatingRock : SpriteCallbackDummy,
        };
        // own tags: the move animations load and free the battle ones
        sheet.tag = TAG_CE_HAZARD + h;
        pal.tag = TAG_CE_HAZARD + h;
        LoadCompressedSpriteSheet(&sheet);
        LoadSpritePalette(&pal);
        if (h == CE_HAZARD_WEB)
        {
            t.oam = &sOam_Web;
            t.affineAnims = sAffineAnims_Web;
        }
        for (k = 0; k < 3; k++)
        {
            u8 id = CreateSprite(&t, sHazardPos[h][k][0], sHazardPos[h][k][1], (h == CE_HAZARD_ROCKS || h == CE_HAZARD_WEB) ? 0 : 40 + h);
            gSprites[id].invisible = TRUE;
            gSprites[id].data[0] = k * 90;
            sScreen->hazardSpriteIds[h][k] = id;
        }
    }
}

static void DrawHazards(bool8 visible)
{
    const struct CEStage *st = &gContestEngine->stage;
    u32 h, k, count;
    for (h = 0; h < CE_HAZARD_COUNT; h++)
    {
        if (!visible || !st->hazard[h].pending)
            count = 0;
        else if (h == CE_HAZARD_ROCKS)
            count = 2;
        else if (h == CE_HAZARD_WEB)
            count = 1;
        else
            count = min(3, st->hazard[h].layers + 1);
        for (k = 0; k < 3; k++)
            gSprites[sScreen->hazardSpriteIds[h][k]].invisible = (k >= count);
    }
}

static void DestroyHazardSprites(void)
{
    u32 h, k;
    for (h = 0; h < CE_HAZARD_COUNT; h++)
        for (k = 0; k < 3; k++)
        {
            struct Sprite *sprite = &gSprites[sScreen->hazardSpriteIds[h][k]];
            if (sprite->oam.affineMode != ST_OAM_AFFINE_OFF)
                FreeSpriteOamMatrix(sprite);
            DestroySprite(sprite);
        }
}

static void CreateStageSprites(void)
{
    u32 j;
    for (j = 0; j < 4; j++)
        AllocSpritePalette(TAG_CE_RESERVED + j);
    LoadSpriteSheet(&sSheet_JudgeWoman);
    LoadCompressedSpriteSheet(&sSheet_Judge);
    LoadSpriteSheet(&sSheet_JudgeYoung);
    LoadCompressedSpriteSheet(&sSheet_Symbols);
    LoadCompressedSpriteSheet(&sSheet_Applause);
    LoadSpritePalette(&sPal_Symbols);
    LoadSpritePalette(&sPal_Applause);
    for (j = 0; j < CE_JUDGES; j++)
    {
        struct SpriteTemplate t = sTemplate_Judge;
        u8 id;
        LoadSpritePalette(&sPal_Judges[j]);
        t.tileTag = TAG_CE_JUDGE + j;
        t.paletteTag = TAG_CE_JUDGE + j;
        // drawn from the left so each desk overlaps the previous one, as one long desk
        sScreen->judgeSpriteIds[j] = CreateSprite(&t, sJudgeX[j], JUDGE_Y, 30 - j);
        id = CreateSprite(&sTemplate_Symbol, sJudgeX[j] - 16, JUDGE_Y - 26, 1);
        gSprites[id].invisible = TRUE;
        gSprites[id].data[0] = gSprites[id].oam.tileNum;
        sScreen->symbolSpriteIds[j] = id;
    }
    sScreen->applauseSpriteId = CreateSprite(&sTemplate_Applause, 32, 96, 1);
    CreateHazardSprites();
}

static void DestroyStageSprites(void)
{
    u32 j;
    for (j = 0; j < CE_JUDGES; j++)
    {
        DestroySprite(&gSprites[sScreen->judgeSpriteIds[j]]);
        DestroySprite(&gSprites[sScreen->symbolSpriteIds[j]]);
    }
    DestroySprite(&gSprites[sScreen->applauseSpriteId]);
    DestroyHazardSprites();
}

static void SetStageSpritesVisible(bool8 visible)
{
    u32 j;
    for (j = 0; j < CE_JUDGES; j++)
    {
        gSprites[sScreen->judgeSpriteIds[j]].invisible = !visible;
        if (!visible)
            gSprites[sScreen->symbolSpriteIds[j]].invisible = TRUE;
    }
    gSprites[sScreen->applauseSpriteId].invisible = !visible;
    DrawHazards(visible);
}

// the original APPLAUSE meter: five circles, filled up to the audience level
static void DrawAudience(void)
{
    struct Sprite *sprite = &gSprites[sScreen->applauseSpriteId];
    u32 i;
    for (i = 0; i < 5; i++)
    {
        const u8 *src = (i < gContestEngine->audience) ? &gContestApplauseMeterGfx[64] : gContestApplauseMeterGfx;
        CpuCopy32(src, (void *)(OBJ_VRAM0 + (sprite->oam.tileNum + 17 + i) * 32), 32);
        CpuCopy32(src + 32, (void *)(OBJ_VRAM0 + (sprite->oam.tileNum + 25 + i) * 32), 32);
    }
}

// live reaction of each judge, with the original bubble symbols
static void DrawJudges(const s8 *reactions)
{
    u32 j;
    for (j = 0; j < CE_JUDGES; j++)
    {
        struct Sprite *sprite = &gSprites[sScreen->symbolSpriteIds[j]];
        u8 sym;
        if (reactions == NULL || reactions[j] == 0)
        {
            sprite->invisible = TRUE;
            continue;
        }
        if (reactions[j] >= 2)       sym = SYM_DOUBLE_EXCLAIM;
        else if (reactions[j] == 1)  sym = SYM_EXCLAIM;
        else if (reactions[j] == -1) sym = SYM_QUESTION;
        else                         sym = SYM_SWIRL;
        sprite->oam.tileNum = sprite->data[0] + sym * 4;
        sprite->invisible = FALSE;
    }
}

// ---------------------------------------------------------------- contestant boxes
// Confianca, drawn like an HP bar: green, orange under half, red under a fifth
#define CONF_BAR_X  56
#define CONF_BAR_Y  5
#define CONF_BAR_W  38
static void DrawConfidenceBar(u8 i)
{
    u8 win = WIN_NAME0 + i;
    u32 conf = CE_GetConfidence(gContestEngine, i);
    u32 fill = (conf * (CONF_BAR_W - 2) + 99) / 100;
    u8 color = (conf > 50) ? TC_BAR_HIGH : (conf > 20) ? TC_BAR_MID : TC_RED;
    FillWindowPixelRect(win, PIXEL_FILL(TC_DARK), CONF_BAR_X, CONF_BAR_Y, CONF_BAR_W, 5);
    FillWindowPixelRect(win, PIXEL_FILL(TC_DISABLED), CONF_BAR_X + 1, CONF_BAR_Y + 1, CONF_BAR_W - 2, 3);
    if (fill)
        FillWindowPixelRect(win, PIXEL_FILL(color), CONF_BAR_X + 1, CONF_BAR_Y + 1, fill, 3);
}

static void DrawCard(u8 i)
{
    struct ContestEngine *ce = gContestEngine;
    struct CEParticipant *p = &ce->p[i];
    u8 *s;
    u32 k;

    FillWindowPixelBuffer(WIN_NAME0 + i, PIXEL_FILL(0));
    Print(WIN_NAME0 + i, FONT_NARROW, p->nickname, 5, 1, sColorDark);
    // the points stay hidden until the final scoreboard, for suspense; where they were, the confidence bar
    DrawConfidenceBar(i);
    CopyWindowToVram(WIN_NAME0 + i, COPYWIN_GFX);

    // execution position of this round, inside the small square of the box
    FillWindowPixelBuffer(WIN_ORD0 + i, PIXEL_FILL(0));
    for (k = 0; k < CE_PARTICIPANTS; k++)
    {
        if (ce->order[k] == i && ce->round < CE_ROUNDS && sScreen->state >= ST_SEALED && sScreen->state <= ST_ROUND_END)
        {
            ConvertIntToDecimalStringN(sScreen->buffer, k + 1, STR_CONV_MODE_LEFT_ALIGN, 1);
            Print(WIN_ORD0 + i, FONT_NORMAL, sScreen->buffer, 5, 0, p->acted ? sColorDark : sColorRed);
        }
    }
    CopyWindowToVram(WIN_ORD0 + i, COPYWIN_GFX);

    // one status, by priority: combo, a condition, nervousness
    FillWindowPixelBuffer(WIN_STAT0 + i, PIXEL_FILL(0));
    if (i == sScreen->flashWho && sScreen->report.comboBonus)
    {
        Print(WIN_STAT0 + i, FONT_NARROW, COMPOUND_STRING("COMBO!"), 2, 1, sColorGreen);
    }
    else if (i == sScreen->flashWho && sScreen->report.repeatPenalty)
    {
        Print(WIN_STAT0 + i, FONT_NARROW, COMPOUND_STRING("Repetido"), 2, 1, sColorRed);
    }
    else if (i == sScreen->flashWho && sScreen->report.slip)
    {
        Print(WIN_STAT0 + i, FONT_NARROW, COMPOUND_STRING("Tropeçou"), 2, 1, sColorRed);
    }
    else if (p->combo.active)
    {
        Print(WIN_STAT0 + i, FONT_NARROW, COMPOUND_STRING("COMBO"), 2, 1, sColorGreen);
    }
    else
    {
        for (k = 1; k < CE_COND_COUNT; k++)
            if (p->cond[k].level)
                break;
        if (k < CE_COND_COUNT)
        {
            Print(WIN_STAT0 + i, GetFontIdToFit(sConditionNames[k], FONT_NARROW, 0, 60), sConditionNames[k], 2, 1, sColorRed);
        }
        else if (p->nerv >= 10)
        {
            s = StringCopy(sScreen->buffer, COMPOUND_STRING("Nervos. "));
            ConvertIntToDecimalStringN(s, p->nerv, STR_CONV_MODE_LEFT_ALIGN, 3);
            Print(WIN_STAT0 + i, FONT_NARROW, sScreen->buffer, 2, 1, sColorRed);
        }
    }
    CopyWindowToVram(WIN_STAT0 + i, COPYWIN_GFX);
}

static void DrawCards(void)
{
    u32 i;
    for (i = 0; i < CE_PARTICIPANTS; i++)
        DrawCard(i);
}

static void PutCardWindows(u8 count)
{
    u32 i;
    for (i = 0; i < CE_PARTICIPANTS; i++)
    {
        if (i < count)
        {
            PutWindowTilemap(WIN_NAME0 + i);
            PutWindowTilemap(WIN_STAT0 + i);
            PutWindowTilemap(WIN_ORD0 + i);
        }
        else
        {
            ClearWindowTilemap(WIN_NAME0 + i);
            ClearWindowTilemap(WIN_STAT0 + i);
            ClearWindowTilemap(WIN_ORD0 + i);
        }
    }
}

// The performer is shown from behind, facing the judges, exactly as the original Contest builds it,
// so that the battle animations can use it as their attacker (battler 2, OBJ palette 2).
static void SpriteCB_PerformerSlideIn(struct Sprite *sprite)
{
    if (sprite->x2 > 0)
        sprite->x2 = max(0, sprite->x2 - 6);
    else
        sprite->callback = SpriteCallbackDummy;
}

static void SpriteCB_PerformerSlideOut(struct Sprite *sprite)
{
    sprite->x2 -= 8;
    if (sprite->x + sprite->x2 < -32)
    {
        sprite->invisible = TRUE;
        sprite->callback = SpriteCallbackDummy;
    }
}

static void SetMoveAnimAttacker(u8 who)
{
    struct CEParticipant *p = &gContestEngine->p[who];
    memset(gContestResources->moveAnim, 0, sizeof(*gContestResources->moveAnim));
    gContestResources->moveAnim->contestant = who;
    gContestResources->moveAnim->species = p->species;
    gContestResources->moveAnim->personality = p->personality;
    gContestResources->moveAnim->isShiny = p->isShiny;
}

static void HidePerformer(void)
{
    if (sScreen->picSpriteId != SPRITE_NONE)
    {
        FreeSpriteOamMatrix(&gSprites[sScreen->picSpriteId]);
        DestroySprite(&gSprites[sScreen->picSpriteId]);
    }
    sScreen->picSpriteId = SPRITE_NONE;
}

static void ShowPerformer(u8 who, bool8 slideIn)
{
    struct CEParticipant *p = &gContestEngine->p[who];
    struct Sprite *sprite;
    u8 id;
    HidePerformer();
    SetMoveAnimAttacker(who);
    HandleLoadSpecialPokePic(FALSE, gMonSpritesGfxPtr->spritesGfx[B_POSITION_PLAYER_LEFT], p->species, p->personality);
    LoadPalette(GetMonSpritePalFromSpeciesAndPersonality(p->species, p->isShiny, p->personality), OBJ_PLTT_ID(2), PLTT_SIZE_4BPP);
    SetMultiuseSpriteTemplateToPokemon(p->species, B_POSITION_PLAYER_LEFT);
    id = CreateSprite(&gMultiuseSpriteTemplate, GetBattlerSpriteCoord(B_BATTLER_2, BATTLER_COORD_X), GetBattlerSpriteFinal_Y(B_BATTLER_2, p->species, FALSE), 30);
    sprite = &gSprites[id];
    sprite->oam.paletteNum = 2;
    sprite->oam.priority = 2;  // in front of the judges, behind the boxes
    sprite->subpriority = GetBattlerSpriteSubpriority(2);
    sprite->data[0] = sprite->oam.paletteNum;
    sprite->data[2] = p->species;
    sprite->affineAnims = (p->species != SPECIES_UNOWN) ? gAffineAnims_BattleSpriteContest : gAffineAnims_BattleSpriteOpponentSide;
    StartSpriteAffineAnim(sprite, BATTLER_AFFINE_NORMAL);
    sprite->callback = SpriteCallbackDummy;
    if (slideIn)
    {
        sprite->x2 = 120;
        sprite->callback = SpriteCB_PerformerSlideIn;
    }
    sScreen->picSpriteId = id;
    gBattlerSpriteIds[B_BATTLER_2] = id;
}

// the move's own battle animation, played on the stage
static void StartMoveAnimation(u8 who, u16 move)
{
    struct Sprite *target = &gSprites[gBattlerSpriteIds[B_BATTLER_3]];
    SetMoveAnimAttacker(who);
    ClearBattleAnimationVars();
    switch (move)
    {
    case MOVE_RETURN:      gAnimFriendship = MAX_FRIENDSHIP; break;
    case MOVE_FRUSTRATION: gAnimFriendship = 0; break;
    case MOVE_SOLAR_BEAM:
    case MOVE_RAZOR_WIND:
    case MOVE_SKULL_BASH:
    case MOVE_SKY_ATTACK:  gAnimMoveTurn = 1; break;  // the release only
    }
    target->x2 = target->y2 = 0;
    target->x = GetBattlerSpriteCoord(B_BATTLER_3, BATTLER_COORD_X);
    target->y = GetBattlerSpriteCoord(B_BATTLER_3, BATTLER_COORD_Y);
    target->invisible = TRUE;
    gBattlerAttacker = B_BATTLER_2;
    // the effect goes towards the panel (upper left), or stays on the performer
    gBattlerTarget = (GetMoveTarget(move) == TARGET_USER) ? B_BATTLER_2 : B_BATTLER_3;
    DoMoveAnim(move);
}

// after an animation that changed the background (LoadContestBgAfterMoveAnim calls this)
void CE_RestoreStageAfterMoveAnim(void)
{
    LoadBgTiles(3, sStageGfx, sizeof(sStageGfx), 256);
    CopyBgTilemapBufferToVram(3);
    ApplyStageLook();
}

// ---------------------------------------------------------------- message box
// back to the stage view: pink message box and the four boxes
static void ShowStageLayout(void)
{
    if (sScreen->layout != LAYOUT_MENU)  // the results keep their own layout
        return;
    ClearWindowTilemap(WIN_MLIST);
    ClearWindowTilemap(WIN_MINFO);
    ClearWindowTilemap(WIN_MDESC);
    PutCardWindows(CE_PARTICIPANTS);
    PutWindowTilemap(WIN_MSG);
    SetLayout(LAYOUT_STAGE);
    CopyBgTilemapBufferToVram(0);
}

// word wrap for the narrow original box: two lines per page, then a prompt
static void WrapMessage(u8 *dst, const u8 *src)
{
    u8 word[40];
    s32 lineW = 0, spaceW = GetStringWidth(FONT_NORMAL, COMPOUND_STRING(" "), 0);
    u32 lines = 1, n;
    u8 *start = dst;

    bool8 forceBreak = FALSE;

    while (*src != EOS)
    {
        while (*src == CHAR_SPACE || *src == CHAR_NEWLINE)
        {
            if (*src == CHAR_NEWLINE)
                forceBreak = TRUE;      // an explicit line break is kept
            src++;
        }
        if (*src == EOS)
            break;
        for (n = 0; *src != EOS && *src != CHAR_SPACE && *src != CHAR_NEWLINE && n < sizeof(word) - 1; n++)
            word[n] = *src++;
        word[n] = EOS;
        {
            s32 w = GetStringWidth(FONT_NORMAL, word, 0);
            if (dst != start)
            {
                if (forceBreak || lineW + spaceW + w > MSG_WIDTH)
                {
                    *dst++ = (lines % 2 == 0) ? CHAR_PROMPT_CLEAR : CHAR_NEWLINE;
                    lines++;
                    lineW = 0;
                }
                else
                {
                    *dst++ = CHAR_SPACE;
                    lineW += spaceW;
                }
            }
            dst = StringCopy(dst, word);
            lineW += w;
            forceBreak = FALSE;
        }
    }
    *dst = EOS;
}

static void ShowMessage(const u8 *str)
{
    ShowStageLayout();
    StringExpandPlaceholders(gStringVar3, str);
    WrapMessage(gStringVar4, gStringVar3);
    FillWindowPixelBuffer(WIN_MSG, PIXEL_FILL(0));
    AddTextPrinterParameterized2(WIN_MSG, FONT_NORMAL, gStringVar4, min(GetPlayerTextSpeedDelay(), 1), NULL, TC_DARK, TEXT_COLOR_TRANSPARENT, TC_SHADOW);
    PutWindowTilemap(WIN_MSG);
    CopyWindowToVram(WIN_MSG, COPYWIN_FULL);
    CopyBgTilemapBufferToVram(0);
    sScreen->waitingInput = TRUE;
}

static bool8 MessageDone(void)
{
    if (IsTextPrinterActiveOnWindow(WIN_MSG))
        return FALSE;
    if (JOY_NEW(A_BUTTON | B_BUTTON) || JOY_HELD(B_BUTTON))
    {
        PlaySE(SE_SELECT);
        sScreen->waitingInput = FALSE;
        return TRUE;
    }
    return FALSE;
}

// ---------------------------------------------------------------- choice menus (original blue boxes)
static void DrawMoveMenu(void)
{
    struct CEParticipant *p = &gContestEngine->p[CE_PLAYER];
    u16 move = p->moves[sScreen->moveCursor];
    s32 stageMod;
    u32 i;
    u8 *s;

    FillWindowPixelBuffer(WIN_MLIST, PIXEL_FILL(0));
    for (i = 0; i < MAX_MON_MOVES; i++)
    {
        u8 y = 1 + i * 16;
        if (i == sScreen->moveCursor)
            Print(WIN_MLIST, FONT_NARROW, COMPOUND_STRING("▶"), 0, y, sColorWhite);
        if (p->moves[i] == MOVE_NONE)
            Print(WIN_MLIST, FONT_NARROW, COMPOUND_STRING("-"), 8, y, sColorDisabled);
        else if (!CE_IsMoveSelectable(gContestEngine, CE_PLAYER, i))
            Print(WIN_MLIST, FONT_NARROW, GetMoveName(p->moves[i]), 8, y, sColorDisabled);
        else
            Print(WIN_MLIST, FONT_NARROW, GetMoveName(p->moves[i]), 8, y,
                  CE_MoveContinuesCombo(gContestEngine, CE_PLAYER, p->moves[i]) ? sColorMint : sColorWhite);
    }
    CopyWindowToVram(WIN_MLIST, COPYWIN_GFX);

    FillWindowPixelBuffer(WIN_MINFO, PIXEL_FILL(0));
    FillWindowPixelBuffer(WIN_MDESC, PIXEL_FILL(0));
    if (move != MOVE_NONE)
    {
        const struct CEMoveCondition *mc = CE_GetMoveCondition(move);
        u8 cat = CE_GetMoveCategory(move);
        Print(WIN_MINFO, FONT_NORMAL, sCategoryNames[cat], 2, 0, cat == gContestEngine->category ? sColorYellow : sColorWhite);
        // what the Pokemon's Nature thinks of this move
        {
            u8 sides = CE_GetNatureSides(gContestEngine, CE_PLAYER, move);
            if (sides == 1)
                PrintRight(WIN_MINFO, FONT_NORMAL, COMPOUND_STRING("Natureza +"), 142, 0, sColorMint);
            else if (sides == 2)
                PrintRight(WIN_MINFO, FONT_NORMAL, COMPOUND_STRING("Natureza -"), 142, 0, sColorPink);
            else if (sides == 3)
                PrintRight(WIN_MINFO, FONT_NORMAL, COMPOUND_STRING("Natureza +/-"), 142, 0, sColorWhite);
        }

        if (!CE_IsMoveSelectable(gContestEngine, CE_PLAYER, sScreen->moveCursor))
            Print(WIN_MDESC, FONT_NORMAL, p->abLocked == 2 ? COMPOUND_STRING("Preso a outro golpe!") : COMPOUND_STRING("Bloqueado nesta rodada!"), 2, 0, sColorPink);
        else if (move == p->lastMove && p->abLocked != 2 && CE_GetItem(gContestEngine, CE_PLAYER) != ITEM_LEPPA_BERRY)
            Print(WIN_MDESC, FONT_NORMAL, COMPOUND_STRING("Repetido: metade dos PA!"), 2, 0, sColorPink);
        else if (CE_MoveContinuesCombo(gContestEngine, CE_PLAYER, move))
            Print(WIN_MDESC, FONT_NORMAL, COMPOUND_STRING("COMBO! Continua a sequência."), 2, 0, sColorMint);
        else if (CE_GetComboKey(move))
            Print(WIN_MDESC, FONT_NORMAL, COMPOUND_STRING("Pode iniciar um combo."), 2, 0, sColorWhite);
        else
            Print(WIN_MDESC, FONT_NORMAL, COMPOUND_STRING("Não inicia combos."), 2, 0, sColorDisabled);
        stageMod = CE_GetStageModifier(gContestEngine, CE_PLAYER, move, NULL, NULL, NULL);
        if (CE_GetMoveWeather(move) != CE_WEATHER_NONE)
            Print(WIN_MDESC, FONT_NORMAL, COMPOUND_STRING("Muda o clima do palco."), 2, 16, sColorYellow);
        else if (CE_GetMoveTerrain(move) != B_TERRAIN_NONE)
            Print(WIN_MDESC, FONT_NORMAL, COMPOUND_STRING("Muda o terreno do palco."), 2, 16, sColorYellow);
        else if (CE_GetMoveHazard(move) != CE_HAZARD_COUNT)
            Print(WIN_MDESC, FONT_NORMAL, COMPOUND_STRING("Arma uma armadilha."), 2, 16, sColorPink);
        else if (stageMod > 0)
            Print(WIN_MDESC, FONT_NORMAL, COMPOUND_STRING("O palco favorece o golpe!"), 2, 16, sColorMint);
        else if (stageMod < 0)
            Print(WIN_MDESC, FONT_NORMAL, COMPOUND_STRING("O palco atrapalha o golpe."), 2, 16, sColorPink);
        else if (mc != NULL && (gContestEngine->features & CE_FEAT_CONDITIONS))
        {
            s = StringCopy(sScreen->buffer, COMPOUND_STRING("Causa "));
            s = StringCopy(s, sConditionNames[mc->condition]);
            *s++ = CHAR_SPACE;
            s = ConvertIntToDecimalStringN(s, mc->chance, STR_CONV_MODE_LEFT_ALIGN, 3);
            StringCopy(s, COMPOUND_STRING("%"));
            Print(WIN_MDESC, FONT_NORMAL, sScreen->buffer, 2, 16, sColorPink);
        }
        else if (CE_GetInterference(move))
        {
            Print(WIN_MDESC, FONT_NORMAL, COMPOUND_STRING("Atrapalha os rivais."), 2, 16, sColorPink);
        }
    }
    CopyWindowToVram(WIN_MINFO, COPYWIN_GFX);
    CopyWindowToVram(WIN_MDESC, COPYWIN_GFX);
}

static void OpenChoiceWindows(void)
{
    ClearWindowTilemap(WIN_MSG);
    PutCardWindows(2);  // as in the original, the move boxes cover the lower two contestants
    SetLayout(LAYOUT_MENU);
    PutWindowTilemap(WIN_MLIST);
    PutWindowTilemap(WIN_MINFO);
    PutWindowTilemap(WIN_MDESC);
    CopyBgTilemapBufferToVram(0);
}

// ---------------------------------------------------------------- action messages
static u8 *AppendName(u8 *s, u8 who)
{
    return StringCopy(s, gContestEngine->p[who].nickname);
}

static void AddMessage(const u8 *str)
{
    if (sScreen->msgCount < MSG_COUNT)
        StringCopy(sScreen->messages[sScreen->msgCount++], str);
}

// "Lis", "Lis e Téo", "Os jurados"
static u8 *AppendJudgeNames(u8 *s, u8 mask)
{
    u32 j, n = 0, count = 0;
    if (mask == (1 << CE_JUDGES) - 1)
        return StringCopy(s, COMPOUND_STRING("Os jurados"));
    for (j = 0; j < CE_JUDGES; j++)
        if (mask & (1 << j))
            count++;
    for (j = 0; j < CE_JUDGES; j++)
    {
        if (!(mask & (1 << j)))
            continue;
        if (n > 0)
            s = StringCopy(s, (n == count - 1) ? COMPOUND_STRING(" e ") : COMPOUND_STRING(", "));
        s = StringCopy(s, sJudgeNames[j]);
        n++;
    }
    return s;
}


// ---------------------------------------------------------------- stage messages
static const u8 *const sWeatherStart[CE_WEATHER_COUNT] =
{
    [CE_WEATHER_RAIN] = COMPOUND_STRING("Começou a chover no palco!"),
    [CE_WEATHER_SUN]  = COMPOUND_STRING("O sol brilha forte no palco!"),
    [CE_WEATHER_SAND] = COMPOUND_STRING("Uma tempestade de areia cobre o palco!"),
    [CE_WEATHER_HAIL] = COMPOUND_STRING("Começou a cair granizo no palco!"),
};
static const u8 *const sWeatherEnd[CE_WEATHER_COUNT] =
{
    [CE_WEATHER_RAIN] = COMPOUND_STRING("A chuva parou."),
    [CE_WEATHER_SUN]  = COMPOUND_STRING("O sol voltou ao normal."),
    [CE_WEATHER_SAND] = COMPOUND_STRING("A areia baixou."),
    [CE_WEATHER_HAIL] = COMPOUND_STRING("O granizo parou."),
};
// "A chuva", "O sol"... as the subject of a sentence
static const u8 *const sWeatherName[CE_WEATHER_COUNT] =
{
    [CE_WEATHER_RAIN] = COMPOUND_STRING("A chuva"),
    [CE_WEATHER_SUN]  = COMPOUND_STRING("O sol"),
    [CE_WEATHER_SAND] = COMPOUND_STRING("A areia"),
    [CE_WEATHER_HAIL] = COMPOUND_STRING("O granizo"),
};
static const u8 *const sWeatherIn[CE_WEATHER_COUNT] =
{
    [CE_WEATHER_RAIN] = COMPOUND_STRING(" brilhou na chuva!"),
    [CE_WEATHER_SUN]  = COMPOUND_STRING(" brilhou ao sol!"),
    [CE_WEATHER_SAND] = COMPOUND_STRING(" brilhou na areia!"),
    [CE_WEATHER_HAIL] = COMPOUND_STRING(" brilhou no granizo!"),
};
static const u8 *const sTerrainStart[B_TERRAIN_COUNT] =
{
    [B_TERRAIN_ELECTRIC] = COMPOUND_STRING("Uma corrente elétrica cobre o palco!"),
    [B_TERRAIN_GRASSY]   = COMPOUND_STRING("A grama cresceu no palco!"),
    [B_TERRAIN_MISTY]    = COMPOUND_STRING("Uma névoa cobre o palco!"),
    [B_TERRAIN_PSYCHIC]  = COMPOUND_STRING("Uma energia psíquica cobre o palco!"),
};
static const u8 *const sHazardStart[CE_HAZARD_COUNT] =
{
    [CE_HAZARD_ROCKS]  = COMPOUND_STRING("Pedras flutuam pelo palco!"),
    [CE_HAZARD_SPIKES] = COMPOUND_STRING("Espinhos cobrem o palco!"),
    [CE_HAZARD_TOXIC]  = COMPOUND_STRING("Espinhos tóxicos cobrem o palco!"),
    [CE_HAZARD_WEB]    = COMPOUND_STRING("Uma teia cobre o palco!"),
};
static const u8 *const sHazardHit[CE_HAZARD_COUNT] =
{
    [CE_HAZARD_ROCKS]  = COMPOUND_STRING(" foi atingido pelas pedras!"),
    [CE_HAZARD_SPIKES] = COMPOUND_STRING(" pisou nos espinhos!"),
    [CE_HAZARD_TOXIC]  = COMPOUND_STRING(" pisou nos espinhos tóxicos!"),
    [CE_HAZARD_WEB]    = COMPOUND_STRING(" ficou preso na teia!"),
};

static u8 *AppendSentence(u8 *s, u8 *start, const u8 *str)
{
    if (s != start)
        *s++ = CHAR_SPACE;
    return StringCopy(s, str);
}

// ---------------------------------------------------------------- ability messages
static u8 *AppendAbility(u8 *s, u16 ability, u8 who)
{
    s = StringCopy(s, CE_GetAbilityName(ability));
    s = StringCopy(s, COMPOUND_STRING(" de "));
    return AppendName(s, who);
}

// the held items: "<Item> de <nome>!" and what it did
static const u8 *const sItemLines[CE_ITL_COUNT] =
{
    [CE_ITL_NONE]      = COMPOUND_STRING(""),
    [CE_ITL_PA]        = COMPOUND_STRING("\nBrilhou mais!"),
    [CE_ITL_FOCO]      = COMPOUND_STRING("\nRecuperou o foco!"),
    [CE_ITL_ESTAB]     = COMPOUND_STRING("\nFicou mais firme!"),
    [CE_ITL_CALM]      = COMPOUND_STRING("\nAcalmou-se!"),
    [CE_ITL_CURE]      = COMPOUND_STRING("\nCondição curada!"),
    [CE_ITL_FAST]      = COMPOUND_STRING("\nSaiu na frente!"),
    [CE_ITL_LAST]      = COMPOUND_STRING("\nEsperou a vez!"),
    [CE_ITL_POP]       = COMPOUND_STRING("\nO balão estourou!"),
    [CE_ITL_KEPT]      = COMPOUND_STRING("\nManteve o combo!"),
    [CE_ITL_RETALIATE] = COMPOUND_STRING(" levou o troco!"),
    [CE_ITL_CHARGE]    = COMPOUND_STRING("\nGuardou energia!"),
    [CE_ITL_STAGE]     = COMPOUND_STRING("\nO cenário vai durar!"),
    [CE_ITL_TENSE]     = COMPOUND_STRING(" ficou tenso!"),
    [CE_ITL_SOFTEN]    = COMPOUND_STRING("\nAmorteceu o golpe!"),
    [CE_ITL_CUT]       = COMPOUND_STRING("\nCortou o efeito!"),
    [CE_ITL_FREE]      = COMPOUND_STRING("\nFicou livre!"),
    [CE_ITL_EAT]       = COMPOUND_STRING("\nComeu a fruta!"),
    [CE_ITL_REGROW]    = COMPOUND_STRING("\nA fruta brotou de novo!"),
    [CE_ITL_TIRED]     = COMPOUND_STRING("\nCansou um pouco..."),
    [CE_ITL_HURT]      = COMPOUND_STRING("\nPerdeu a firmeza..."),
    [CE_ITL_RECOVER]   = COMPOUND_STRING("\nRetomou o ritmo!"),
    [CE_ITL_TASTE]     = COMPOUND_STRING("\nAdorou o sabor!"),
    [CE_ITL_HALVE]     = COMPOUND_STRING("\nO golpe perdeu força!"),
    [CE_ITL_SURE]      = COMPOUND_STRING("\nFicou confiante!"),
    [CE_ITL_POWER]     = COMPOUND_STRING("\nGanhou força!"),
    [CE_ITL_FORGIVE]   = COMPOUND_STRING("\nRepetiu sem perder PA!"),
};

static u8 *BuildItemEvent(u8 *s, const struct CEAbEvent *e)
{
    u8 line = e->arg & 0xFF, rival = e->arg >> 8;
    s = StringCopy(s, GetItemName(e->ability));
    s = StringCopy(s, COMPOUND_STRING(" de "));
    s = AppendName(s, e->who);
    s = StringCopy(s, COMPOUND_STRING("!"));
    if (line == CE_ITL_RETALIATE || line == CE_ITL_TENSE)
    {
        s = StringCopy(s, COMPOUND_STRING("\n"));
        s = AppendName(s, rival);
    }
    if (line < CE_ITL_COUNT)
        s = StringCopy(s, sItemLines[line]);
    return s;
}

// one page per ability: "<Ability> de <nome>!" and, when needed, a short second line
static u8 *BuildAbilityEvent(u8 *s, const struct CEAbEvent *e)
{
    switch (e->kind)
    {
    case CE_ABEV_ITEM:
        return BuildItemEvent(s, e);
    case CE_ABEV_DODGE:
        s = AppendName(s, e->who);
        s = StringCopy(s, COMPOUND_STRING(" se esquivou com "));
        s = StringCopy(s, CE_GetAbilityName(e->ability));
        return StringCopy(s, COMPOUND_STRING("!"));
    case CE_ABEV_COPY:
        s = AppendName(s, e->who);
        s = StringCopy(s, COMPOUND_STRING(" copiou "));
        s = StringCopy(s, CE_GetAbilityName(e->arg));
        return StringCopy(s, COMPOUND_STRING("!"));
    case CE_ABEV_IMITATE:
        s = AppendName(s, e->who);
        s = StringCopy(s, COMPOUND_STRING(" imitou "));
        s = AppendName(s, e->arg);
        return StringCopy(s, COMPOUND_STRING("!"));
    case CE_ABEV_SLOW:
        s = AppendName(s, e->who);
        return StringCopy(s, COMPOUND_STRING(" vai começar devagar..."));
    case CE_ABEV_REPEAT:
        s = AppendName(s, e->who);
        return StringCopy(s, COMPOUND_STRING(" dançou junto!"));
    case CE_ABEV_LAUGH:
        s = AppendName(s, e->who);
        return StringCopy(s, COMPOUND_STRING(" tropeçou...\nA plateia riu junto!"));
    }
    s = AppendAbility(s, e->ability, e->who);
    s = StringCopy(s, COMPOUND_STRING("!"));
    switch (e->kind)
    {
    case CE_ABEV_BLOCK:    return StringCopy(s, COMPOUND_STRING("\nNada o atingiu!"));
    case CE_ABEV_REFLECT:  return StringCopy(s, COMPOUND_STRING("\nDevolveu o golpe!"));
    case CE_ABEV_IMMUNE:   return StringCopy(s, COMPOUND_STRING("\nCondição evitada!"));
    case CE_ABEV_NERVOUS:  return StringCopy(s, COMPOUND_STRING("\nOs rivais tremeram!"));
    case CE_ABEV_CURE:     return StringCopy(s, COMPOUND_STRING("\nCondição curada!"));
    case CE_ABEV_REDIRECT: return StringCopy(s, COMPOUND_STRING("\nAtraiu o golpe!"));
    case CE_ABEV_STEADY:   return StringCopy(s, COMPOUND_STRING("\nEvitou o erro!"));
    case CE_ABEV_ILLUSION: return StringCopy(s, COMPOUND_STRING("\nEra só uma ilusão!"));
    case CE_ABEV_SOFTEN:   return StringCopy(s, COMPOUND_STRING("\nA plateia nem ligou!"));
    case CE_ABEV_SNACK:    return StringCopy(s, COMPOUND_STRING("\nComeu um lanche!"));
    case CE_ABEV_FLOAT:    return StringCopy(s, COMPOUND_STRING("\nPassou flutuando!"));
    case CE_ABEV_RETALIATE:
        s = StringCopy(s, COMPOUND_STRING("\n"));
        s = AppendName(s, e->arg);
        return StringCopy(s, COMPOUND_STRING(" levou o troco!"));
    case CE_ABEV_FOREWARN:
        s = StringCopy(s, COMPOUND_STRING("\nPreviu "));
        s = StringCopy(s, GetMoveName(e->arg));
        return StringCopy(s, COMPOUND_STRING("!"));
    }
    return s;
}

static void AddAbilityMessages(const struct CEAbEvent *events, u8 count)
{
    u32 i;
    for (i = 0; i < count; i++)
    {
        BuildAbilityEvent(sScreen->buffer, &events[i]);
        AddMessage(sScreen->buffer);
        // the stage change it caused, on the next page
        if (events[i].kind == CE_ABEV_WEATHER)
            AddMessage(sWeatherStart[events[i].arg]);
        else if (events[i].kind == CE_ABEV_TERRAIN)
            AddMessage(sTerrainStart[events[i].arg]);
    }
}

// what the stage did: the performer walking over the rivals' hazards (before the move)
static void BuildHazardMessage(const struct CEActionReport *r)
{
    u8 *b = sScreen->buffer, *s = b;
    u32 h;
    sScreen->hazardMsg = FALSE;
    for (h = 0; h < CE_HAZARD_COUNT; h++)
    {
        if (!(r->hazardHits & (1 << h)))
            continue;
        if (s == b)
            s = AppendName(s, r->actor);
        else
            s = StringCopy(s, COMPOUND_STRING(" E"));
        s = StringCopy(s, sHazardHit[h]);
    }
    if (r->floated)
    {
        if (s != b)
            *s++ = CHAR_SPACE;
        s = StringCopy(s, CE_GetAbilityName(ABILITY_LEVITATE));
        s = StringCopy(s, COMPOUND_STRING(" de "));
        s = AppendName(s, r->actor);
        s = StringCopy(s, COMPOUND_STRING("!\nPassou flutuando!"));
    }
    if (r->balloonPopped)
    {
        if (s != b)
            *s++ = CHAR_SPACE;
        s = StringCopy(s, GetItemName(ITEM_AIR_BALLOON));
        s = StringCopy(s, COMPOUND_STRING(" de "));
        s = AppendName(s, r->actor);
        s = StringCopy(s, COMPOUND_STRING("!\nO balão estourou!"));
    }
    if (r->hazardAbsorbed)
    {
        if (s != b)
            *s++ = CHAR_SPACE;
        s = AppendName(s, r->actor);
        s = StringCopy(s, COMPOUND_STRING(" absorveu os espinhos tóxicos!"));
    }
    if (s != b)
    {
        AddMessage(b);
        sScreen->hazardMsg = TRUE;
    }
}

// what the move left on the stage, and what the stage did to the move
static void BuildStageMessage(const struct CEActionReport *r)
{
    u8 *b = sScreen->buffer, *s = b;
    s32 big = 0;
    u8 which = 0;

    if (r->setWeather != CE_WEATHER_NONE)
        s = AppendSentence(s, b, sWeatherStart[r->setWeather]);
    if (r->setTerrain != B_TERRAIN_NONE)
        s = AppendSentence(s, b, sTerrainStart[r->setTerrain]);
    if (r->setHazard != CE_HAZARD_COUNT)
        s = AppendSentence(s, b, sHazardStart[r->setHazard]);
    if (r->hazardsCleared)
        s = AppendSentence(s, b, COMPOUND_STRING("O palco ficou limpo!"));

    // the strongest effect of the weather or terrain on this action
    if (abs(r->weatherMove) > abs(big)) { big = r->weatherMove; which = 1; }
    if (abs(r->terrainMove) > abs(big)) { big = r->terrainMove; which = 2; }
    if (abs(r->weatherMon) > abs(big)) { big = r->weatherMon; which = 3; }
    if (which != 0 && s != b)
        *s++ = CHAR_SPACE;
    // the weather that acted is the one before this move changed it (it may have just ended)
    {
        u8 weather = sScreen->lastWeather;
        switch (which)
        {
        case 1:
            if (weather == 0xFF || weather == CE_WEATHER_NONE)
                s = StringCopy(s, big > 0 ? COMPOUND_STRING("O clima realçou o golpe!") : COMPOUND_STRING("O clima atrapalhou o golpe..."));
            else
            {
                s = StringCopy(s, sWeatherName[weather]);
                s = StringCopy(s, big > 0 ? COMPOUND_STRING(" realçou o golpe!") : COMPOUND_STRING(" atrapalhou o golpe..."));
            }
            break;
        case 2:
            s = StringCopy(s, big > 0 ? COMPOUND_STRING("O terreno fortaleceu o golpe!") : COMPOUND_STRING("O terreno enfraqueceu o golpe..."));
            break;
        case 3:
            if (weather == 0xFF || weather == CE_WEATHER_NONE)
            {
                s = StringCopy(s, COMPOUND_STRING("O clima "));
                s = StringCopy(s, big > 0 ? COMPOUND_STRING("ajudou ") : COMPOUND_STRING("atrapalhou "));
                s = AppendName(s, r->actor);
                s = StringCopy(s, COMPOUND_STRING("!"));
            }
            else if (big > 0)
            {
                s = AppendName(s, r->actor);
                s = StringCopy(s, sWeatherIn[weather]);
            }
            else
            {
                s = StringCopy(s, sWeatherName[weather]);
                s = StringCopy(s, COMPOUND_STRING(" atrapalhou "));
                s = AppendName(s, r->actor);
                s = StringCopy(s, COMPOUND_STRING("!"));
            }
            break;
        }
    }
    if (s != b)
        AddMessage(b);
}

// The move name comes first; after the animation, one short page with the points and the reaction
// that mattered most. The rest (combo opened, who liked what) is shown by the cards, the bubbles,
// the APPLAUSE meter and the sounds.
static void BuildActionMessages(const struct CEActionReport *r)
{
    struct ContestEngine *ce = gContestEngine;
    u8 *b = sScreen->buffer, *s;
    u8 cat = CE_GetMoveCategory(r->move);
    u8 best = 0xFF, mask = 0, theme = 0;
    u32 j, k;
    sScreen->msgCount = 0;
    sScreen->msgIndex = 0;

    BuildHazardMessage(r);
    s = AppendName(b, r->actor);
    s = StringCopy(s, COMPOUND_STRING(" usou "));
    s = StringCopy(s, GetMoveName(r->move));
    StringCopy(s, COMPOUND_STRING("!"));
    AddMessage(b);
    BuildStageMessage(r);
    AddAbilityMessages(r->abEvents, r->abEventCount);

    // the points are shown by the card; the text only says what the panel or the audience thought
    s = b;

    // one comment: the audience going wild, else the strongest judge, else the audience's mood
    for (j = 0; j < CE_JUDGES; j++)
    {
        if (r->judgeReaction[j] != 0 && r->judgeReason[j] != CE_JR_NONE
         && (best == 0xFF || abs(r->judgeReaction[j]) > abs(r->judgeReaction[best])))
            best = j;
        if (r->judgeReaction[j] > 0 && r->judgeReason[j] == CE_JR_THEME)
            theme |= 1 << j;
    }
    if (best != 0xFF)
        for (k = 0; k < CE_JUDGES; k++)
            if (r->judgeReaction[k] != 0 && r->judgeReason[k] == r->judgeReason[best])
                mask |= 1 << k;
    StringCopy(gStringVar1, sCategoryPlurals[cat]);
    if (r->audienceFull)
        s = StringCopy(s, COMPOUND_STRING("A plateia foi ao delírio!"));
    else if (best != 0xFF && r->judgeReason[best] == CE_JR_THEME && r->audienceDelta > 0)
        s = StringCopy(s, (theme == (1 << CE_JUDGES) - 1) ? COMPOUND_STRING("Todos amaram: é o tema!") : COMPOUND_STRING("A plateia vibrou: é o tema!"));
    else if (best != 0xFF)
    {
        s = AppendJudgeNames(s, mask);
        s = StringCopy(s, COMPOUND_STRING(": "));
        s = StringExpandPlaceholders(s, sJudgeThoughts[r->judgeReason[best]]);
    }
    else if (r->audienceDelta > 0)
        s = StringCopy(s, COMPOUND_STRING("A plateia vibrou: é o tema!"));
    else if (r->audienceDelta < 0)
        s = StringCopy(s, COMPOUND_STRING("A plateia esfriou..."));
    sScreen->hasComment = (s != b);
    if (sScreen->hasComment)
        AddMessage(b);

    // effects on the others, all in one line
    s = b;
    for (k = 0; k < CE_PARTICIPANTS; k++)
    {
        if (!((r->hitMask | r->blockedMask) & (1 << k)))
            continue;
        if (s != b)
            s = StringCopy(s, COMPOUND_STRING(" "));
        s = AppendName(s, k);
        if (r->blockedMask & (1 << k))
            s = StringCopy(s, COMPOUND_STRING(" se protegeu!"));
        else if (r->brokenMask & (1 << k))
            s = StringCopy(s, COMPOUND_STRING(" perdeu o combo!"));
        else
            s = StringCopy(s, COMPOUND_STRING(" se assustou!"));
    }
    if (r->condApplied != CE_COND_NONE)
    {
        if (s != b)
            s = StringCopy(s, COMPOUND_STRING(" "));
        s = AppendName(s, r->condTarget);
        s = StringCopy(s, COMPOUND_STRING(": "));
        s = StringCopy(s, sConditionNames[r->condApplied]);
        s = StringCopy(s, COMPOUND_STRING("!"));
    }
    if (r->mistyBlocked)
    {
        if (s != b)
            s = StringCopy(s, COMPOUND_STRING(" "));
        s = StringCopy(s, COMPOUND_STRING("A névoa protegeu "));
        s = AppendName(s, r->condTarget);
        s = StringCopy(s, COMPOUND_STRING("!"));
    }
    if (s != b)
        AddMessage(b);

    // the stage going back to normal
    s = b;
    if (r->weatherEnded)
        s = AppendSentence(s, b, sWeatherEnd[sScreen->lastWeather]);
    if (r->terrainEnded)
        s = AppendSentence(s, b, COMPOUND_STRING("O terreno voltou ao normal."));
    if (s != b)
        AddMessage(b);
}

// ---------------------------------------------------------------- results
static void DrawResults(void)
{
    struct ContestEngine *ce = gContestEngine;
    u32 i;
    u8 *s;
    HidePerformer();
    SetStageSpritesVisible(FALSE);
    sScreen->resultsShown = TRUE;
    PutCardWindows(0);
    ClearWindowTilemap(WIN_MLIST);
    ClearWindowTilemap(WIN_MINFO);
    ClearWindowTilemap(WIN_MDESC);
    SetLayout(LAYOUT_RESULTS);

    FillWindowPixelBuffer(WIN_RESULT, PIXEL_FILL(0));
    Print(WIN_RESULT, FONT_NORMAL, COMPOUND_STRING("RESULTADO"), 4, 2, sColorYellow);
    Print(WIN_RESULT, FONT_SMALL, COMPOUND_STRING("PA"), 112, 4, sColorWhite);
    Print(WIN_RESULT, FONT_SMALL, COMPOUND_STRING("Jurados"), 140, 4, sColorWhite);
    Print(WIN_RESULT, FONT_SMALL, COMPOUND_STRING("Total"), 190, 4, sColorWhite);
    for (i = 0; i < CE_PARTICIPANTS; i++)
    {
        u8 who = ce->ranking[i];
        u8 y = 22 + i * 17;
        const u8 *colors = (who == CE_PLAYER) ? sColorMint : sColorWhite;
        s = ConvertIntToDecimalStringN(sScreen->buffer, i + 1, STR_CONV_MODE_LEFT_ALIGN, 1);
        StringCopy(s, COMPOUND_STRING("º"));
        Print(WIN_RESULT, FONT_NORMAL, sScreen->buffer, 4, y, i == 0 ? sColorYellow : colors);
        Print(WIN_RESULT, FONT_NORMAL, ce->p[who].nickname, 22, y, colors);
        ConvertIntToDecimalStringN(sScreen->buffer, ce->finalPA[who], STR_CONV_MODE_LEFT_ALIGN, 3);
        Print(WIN_RESULT, FONT_NORMAL, sScreen->buffer, 112, y, colors);
        s = sScreen->buffer;
        if (ce->judgeAdjust[who] > 0)
            *s++ = CHAR_PLUS;
        else if (ce->judgeAdjust[who] < 0)
            *s++ = CHAR_HYPHEN;
        ConvertIntToDecimalStringN(s, ce->judgeAdjust[who] < 0 ? -ce->judgeAdjust[who] : ce->judgeAdjust[who], STR_CONV_MODE_LEFT_ALIGN, 1);
        Print(WIN_RESULT, FONT_NORMAL, sScreen->buffer, 148, y, ce->judgeAdjust[who] < 0 ? sColorPink : colors);
        ConvertIntToDecimalStringN(sScreen->buffer, ce->finalTotal[who], STR_CONV_MODE_LEFT_ALIGN, 3);
        Print(WIN_RESULT, FONT_NORMAL, sScreen->buffer, 192, y, colors);
    }
    PutWindowTilemap(WIN_RESULT);
    CopyWindowToVram(WIN_RESULT, COPYWIN_FULL);

    // the player's place, in the small box beside the message
    FillWindowPixelBuffer(WIN_RSIDE, PIXEL_FILL(0));
    for (i = 0; i < CE_PARTICIPANTS; i++)
        if (ce->ranking[i] == CE_PLAYER)
            break;
    Print(WIN_RSIDE, FONT_NORMAL, ce->p[CE_PLAYER].nickname, 2, 0, sColorWhite);
    s = ConvertIntToDecimalStringN(sScreen->buffer, i + 1, STR_CONV_MODE_LEFT_ALIGN, 1);
    StringCopy(s, COMPOUND_STRING("º lugar"));
    Print(WIN_RSIDE, FONT_NORMAL, sScreen->buffer, 2, 16, i == 0 ? sColorYellow : sColorMint);
    PutWindowTilemap(WIN_RSIDE);
    CopyWindowToVram(WIN_RSIDE, COPYWIN_FULL);
    CopyBgTilemapBufferToVram(0);
}

// ---------------------------------------------------------------- main loop
static void CB2_ContestEngine(void)
{
    RunTasks();
    AnimateSprites();
    BuildOamBuffer();
    RunTextPrinters();
    DoScheduledBgTilemapCopiesToVram();
    UpdatePaletteFade();
}

static void VBlankCB_ContestEngine(void)
{
    // the move animations scroll BG1/BG3 and use the windows through these globals
    SetGpuReg(REG_OFFSET_BG0HOFS, gBattle_BG0_X);
    SetGpuReg(REG_OFFSET_BG0VOFS, gBattle_BG0_Y);
    SetGpuReg(REG_OFFSET_BG1HOFS, gBattle_BG1_X);
    SetGpuReg(REG_OFFSET_BG1VOFS, gBattle_BG1_Y);
    SetGpuReg(REG_OFFSET_BG2HOFS, gBattle_BG2_X);
    SetGpuReg(REG_OFFSET_BG2VOFS, gBattle_BG2_Y);
    SetGpuReg(REG_OFFSET_BG3HOFS, gBattle_BG3_X);
    SetGpuReg(REG_OFFSET_BG3VOFS, gBattle_BG3_Y);
    SetGpuReg(REG_OFFSET_WIN0H, gBattle_WIN0H);
    SetGpuReg(REG_OFFSET_WIN0V, gBattle_WIN0V);
    SetGpuReg(REG_OFFSET_WIN1H, gBattle_WIN1H);
    SetGpuReg(REG_OFFSET_WIN1V, gBattle_WIN1V);
    LoadOam();
    ProcessSpriteCopyRequests();
    TransferPlttBuffer();
    ScanlineEffect_InitHBlankDmaTransfer();
}

// what the battle animation code expects to find when it runs outside a battle
static void SetupMoveAnimations(void)
{
    gContestResources = AllocZeroed(sizeof(*gContestResources));
    gContestResources->moveAnim = AllocZeroed(sizeof(*gContestResources->moveAnim));
    gBattleAnimBgTileBuffer = AllocZeroed(0x2000);
    gBattleAnimBgTilemapBuffer = AllocZeroed(BG_SCREEN_SIZE * 2);
    AllocateMonSpritesGfx();
    FREE_AND_SET_NULL(gMonSpritesGfxPtr->firstDecompressed);
    gMonSpritesGfxPtr->firstDecompressed = AllocZeroed(0x4000);
    gBattleTypeFlags = 0;
    gBattlersCount = MAX_BATTLERS_COUNT;
    gBattlerPositions[B_BATTLER_0] = B_POSITION_PLAYER_LEFT;
    gBattlerPositions[B_BATTLER_1] = B_POSITION_OPPONENT_LEFT;
    gBattlerPositions[B_BATTLER_2] = B_POSITION_OPPONENT_RIGHT;
    gBattlerPositions[B_BATTLER_3] = B_POSITION_PLAYER_RIGHT;
    gBattlerAttacker = B_BATTLER_2;
    gBattlerTarget = B_BATTLER_3;
    gBattle_BG0_X = gBattle_BG0_Y = gBattle_BG1_X = gBattle_BG1_Y = 0;
    gBattle_BG2_X = gBattle_BG2_Y = gBattle_BG3_X = gBattle_BG3_Y = 0;
    gBattle_WIN0H = gBattle_WIN0V = gBattle_WIN1H = gBattle_WIN1V = 0;
}

static void FreeMoveAnimations(void)
{
    FreeMonSpritesGfx();
    TRY_FREE_AND_SET_NULL(gBattleAnimBgTileBuffer);
    gBattleAnimBgTilemapBuffer = NULL;     // freed with the BG1 tilemap buffer
    TRY_FREE_AND_SET_NULL(gContestResources->moveAnim);
    TRY_FREE_AND_SET_NULL(gContestResources);
}

static void Task_ContestEngine(u8 taskId)
{
    struct ContestEngine *ce = gContestEngine;
    u32 i;

    switch (sScreen->state)
    {
    case ST_FADE_IN:
        if (!gPaletteFade.active)
        {
            StringCopy(gStringVar1, sCategoryNames[ce->category]);
            ShowMessage(COMPOUND_STRING("Concurso {STR_VAR_1}! 5 rodadas.\nGolpes em sequência fazem combos!"));
            sScreen->state = ST_INTRO;
        }
        break;
    case ST_INTRO:
        if (MessageDone())
        {
            // what this rank adds to the previous one
            static const u8 *const sRankNews[] =
            {
                [CONTEST_RANK_SUPER]  = COMPOUND_STRING("Super: quem se assusta pode errar, e os jurados têm temperamento."),
                [CONTEST_RANK_HYPER]  = COMPOUND_STRING("Hyper: alguns golpes enfraquecem os rivais."),
                [CONTEST_RANK_MASTER] = COMPOUND_STRING("Master: cada jurado tem uma especialidade."),
            };
            if (ce->rank >= CONTEST_RANK_SUPER && ce->rank <= CONTEST_RANK_MASTER && sScreen->msgIndex == 0)
            {
                sScreen->msgIndex = 1;
                ShowMessage(sRankNews[ce->rank]);
                break;
            }
            // the abilities that act as soon as the Contest starts
            sScreen->msgCount = 0;
            sScreen->msgIndex = 0;
            AddAbilityMessages(ce->startEvents, ce->startEventCount);
            sScreen->state = ST_START_ABILITIES;
        }
        break;
    case ST_START_ABILITIES:
        if (sScreen->msgIndex > 0 && !MessageDone())
            break;
        if (sScreen->msgIndex < sScreen->msgCount)
        {
            ShowMessage(sScreen->messages[sScreen->msgIndex++]);
            break;
        }
        sScreen->msgIndex = 0;
        sScreen->msgCount = 0;
        sScreen->state = ST_ROUND_INTRO;
        break;
    case ST_ROUND_INTRO:
        sScreen->flashWho = 0xFF;
        DrawAudience();
        DrawJudges(NULL);
        DrawCards();
        ShowPerformer(CE_PLAYER, FALSE);
        ConvertIntToDecimalStringN(gStringVar1, ce->round + 1, STR_CONV_MODE_LEFT_ALIGN, 1);
        StringCopy(gStringVar2, ce->p[CE_PLAYER].nickname);
        ShowMessage(COMPOUND_STRING("Rodada {STR_VAR_1}! Escolha o golpe de {STR_VAR_2}."));
        sScreen->state = ST_CHOOSE_MOVE;
        sScreen->waitingInput = TRUE;
        break;
    case ST_CHOOSE_MOVE:
        if (sScreen->waitingInput)
        {
            if (MessageDone())
            {
                OpenChoiceWindows();
                DrawMoveMenu();
            }
            break;
        }
        if (JOY_NEW(DPAD_UP | DPAD_DOWN))
        {
            // vertical list, as in the original: skip empty slots and wrap around
            u8 c = sScreen->moveCursor;
            for (i = 0; i < MAX_MON_MOVES; i++)
            {
                c = (c + (JOY_NEW(DPAD_DOWN) ? 1 : MAX_MON_MOVES - 1)) % MAX_MON_MOVES;
                if (ce->p[CE_PLAYER].moves[c] != MOVE_NONE)
                    break;
            }
            if (c != sScreen->moveCursor)
            {
                PlaySE(SE_SELECT);
                sScreen->moveCursor = c;
                DrawMoveMenu();
            }
        }
        else if (JOY_NEW(A_BUTTON) && !CE_IsMoveSelectable(ce, CE_PLAYER, sScreen->moveCursor))
        {
            PlaySE(SE_FAILURE);
        }
        else if (JOY_NEW(A_BUTTON))
        {
            PlaySE(SE_SELECT);
            ce->p[CE_PLAYER].moveSlot = sScreen->moveCursor;
            // the rivals choose at the same time, without seeing this choice
            for (i = 1; i < CE_PARTICIPANTS; i++)
                CE_ChooseForAI(ce, i);
            CE_StartRound(ce);
            sScreen->state = ST_SEALED;
            DrawCards();
            ShowMessage(COMPOUND_STRING("Vamos lá!"));
        }
        break;
    case ST_SEALED:
        if (MessageDone())
            sScreen->state = ST_ACTION;
        break;
    case ST_ACTION:
        sScreen->lastWeather = ce->stage.weather;
        if (!CE_ResolveNext(ce, &sScreen->report))
        {
            sScreen->state = ST_ROUND_END;
            break;
        }
        BuildActionMessages(&sScreen->report);
        sScreen->flashWho = sScreen->report.actor;
        DrawJudges(NULL);
        ShowPerformer(sScreen->report.actor, TRUE);
        PlaySE(SE_CONTEST_MONS_TURN);
        sScreen->state = ST_SLIDE_IN;
        break;
    case ST_SLIDE_IN:
        if (gSprites[sScreen->picSpriteId].callback == SpriteCallbackDummy)
        {
            ShowMessage(sScreen->messages[sScreen->msgIndex++]);
            sScreen->state = ST_MOVE_NAME;
            if (sScreen->hazardMsg)
            {
                // the hazards strike as the performer arrives
                PlaySE(sScreen->report.hazardAbsorbed && !sScreen->report.hazardHits ? SE_M_ABSORB : SE_M_COMET_PUNCH);
                gSprites[sScreen->picSpriteId].data[3] = 0;
                DrawHazards(TRUE);
                sScreen->state = ST_HAZARD;
            }
        }
        break;
    case ST_HAZARD:
        if (MessageDone())
        {
            ShowMessage(sScreen->messages[sScreen->msgIndex++]);
            sScreen->state = ST_MOVE_NAME;
        }
        break;
    case ST_MOVE_NAME:
        // the animation starts as soon as the move name is written, as in the original
        if (!IsTextPrinterActiveOnWindow(WIN_MSG))
        {
            PlayCry_Normal(ce->p[sScreen->report.actor].species, 0);
            StartMoveAnimation(sScreen->report.actor, sScreen->report.move);
            sScreen->state = ST_MOVE_ANIM;
        }
        break;
    case ST_MOVE_ANIM:
    {
        const struct CEActionReport *r = &sScreen->report;
        gAnimScriptCallback();
        if (gAnimScriptActive)
            break;
        memset(gContestResources->moveAnim, 0, sizeof(*gContestResources->moveAnim));
        // the stage keeps what the move left on it
        ApplyStageLook();
        DrawHazards(TRUE);
        // the result, told by the stage first
        DrawAudience();
        DrawCards();
        DrawJudges(r->judgeReaction);
        if (r->comboBonus)
            PlaySE(SE_M_HEAL_BELL);
        else if (r->comboEvent == CE_COMBO_EVENT_PREPARED)
            PlaySE(SE_EXP_MAX);
        else if (r->repeatPenalty || r->slip || r->audienceDelta < 0)
            PlaySE(SE_BOO);
        else
            PlaySE(SE_CONTEST_HEART);
        if (r->audienceFull)
            PlaySE(SE_M_ENCORE2);
        if (sScreen->msgIndex < sScreen->msgCount)
        {
            ShowMessage(sScreen->messages[sScreen->msgIndex++]);
        }
        else
        {
            // nothing to say: let the stage speak for a moment
            sScreen->timer = 40;
            sScreen->waitingInput = FALSE;
        }
        sScreen->state = ST_ACTION_MESSAGES;
        break;
    }
    case ST_ACTION_MESSAGES:
        if (sScreen->timer != 0 && --sScreen->timer != 0)
            break;
        if (!sScreen->waitingInput || MessageDone())
        {
            if (sScreen->msgIndex < sScreen->msgCount)
            {
                if (sScreen->report.hitMask || sScreen->report.condApplied)
                    PlaySE(SE_CONTEST_CONDITION_LOSE);
                ShowMessage(sScreen->messages[sScreen->msgIndex++]);
            }
            else
            {
                gSprites[sScreen->picSpriteId].callback = SpriteCB_PerformerSlideOut;
                sScreen->state = ST_SLIDE_OUT;
            }
        }
        break;
    case ST_SLIDE_OUT:
        if (gSprites[sScreen->picSpriteId].callback == SpriteCallbackDummy)
            sScreen->state = ST_ACTION;
        break;
    case ST_ROUND_END:
        CE_EndRound(ce);
        DrawJudges(NULL);
        if (ce->round >= CE_ROUNDS)
        {
            CE_Finish(ce);
            DrawResults();
            StringCopy(gStringVar1, ce->p[ce->ranking[0]].nickname);
            ShowMessage(COMPOUND_STRING("{STR_VAR_1} venceu o Concurso!\nPA + avaliação dos jurados."));
            sScreen->state = ST_RESULTS_WAIT;
        }
        else if (ce->startEventCount)
        {
            sScreen->msgCount = 0;
            sScreen->msgIndex = 0;
            AddAbilityMessages(ce->startEvents, ce->startEventCount);
            sScreen->state = ST_START_ABILITIES;
        }
        else
        {
            sScreen->state = ST_ROUND_INTRO;
        }
        break;
    case ST_RESULTS_WAIT:
        if (MessageDone())
        {
            gSpecialVar_Result = (ce->ranking[0] == CE_PLAYER);
            if (sScreen->hall)
                WriteHallResults();
            BeginNormalPaletteFade(PALETTES_ALL, 0, 0, 16, RGB_BLACK);
            sScreen->state = ST_FADE_OUT;
        }
        break;
    case ST_FADE_OUT:
        if (!gPaletteFade.active)
        {
            HidePerformer();
            DestroyStageSprites();
            DestroySprite(&gSprites[gBattlerSpriteIds[B_BATTLER_3]]);
            FreeMoveAnimations();
            FreeAllSpritePalettes();
            ResetSpriteData();
            FreeAllWindowBuffers();
            for (i = 0; i < ARRAY_COUNT(sBgTemplates); i++)
                Free(GetBgTilemapBuffer(sBgTemplates[i].bg));
            TRY_FREE_AND_SET_NULL(gContestEngine);
            TRY_FREE_AND_SET_NULL(sScreen);
            DestroyTask(taskId);
            if (gMain.savedCallback == CB2_ReturnToField)
                gFieldCallback = FieldCB_ReturnFromHallContest;
            SetMainCallback2(gMain.savedCallback);
        }
        break;
    }
}

static void CB2_InitContestEngine(void)
{
    u32 i;
    SetVBlankCallback(NULL);
    ResetVramOamAndBgCntRegs();
    ResetBgsAndClearDma3BusyFlags(0);
    InitBgsFromTemplates(0, sBgTemplates, ARRAY_COUNT(sBgTemplates));
    SetupMoveAnimations();
    for (i = 0; i < ARRAY_COUNT(sBgTemplates); i++)
    {
        if (sBgTemplates[i].bg == 1)
            SetBgTilemapBuffer(1, gBattleAnimBgTilemapBuffer);
        else
            SetBgTilemapBuffer(sBgTemplates[i].bg, AllocZeroed(BG_SCREEN_SIZE));
    }
    ResetAllBgsCoordinates();
    ScanlineEffect_Stop();
    ResetTasks();
    ResetSpriteData();
    ResetPaletteFade();
    FreeAllSpritePalettes();
    DmaClearLarge16(3, (void *)VRAM, VRAM_SIZE, 0x1000);

    // stage (BG3) and the original interface boxes (BG2)
    DecompressDataWithHeaderVram(gContestInterfaceGfx, (void *)BG_CHAR_ADDR(0));
    LoadBgTiles(3, sStageGfx, sizeof(sStageGfx), 256);
    CopyToBgTilemapBuffer(3, sStageTilemap, sizeof(sStageTilemap), 0);
    {
        u16 *map = GetBgTilemapBuffer(3);
        u32 x;
        for (i = 0; i < 32 * 32; i++)
            if (map[i] >> 12 >= STAGE_PAL_SOURCE)
                map[i] -= (STAGE_PAL_SOURCE - STAGE_PAL) << 12;
        // the stage is 18 tiles wide: repeat its edges so that shaking moves (Earthquake...)
        // never show the empty part of the map, on either side
        for (i = 0; i < 32; i++)
            for (x = 18; x < 32; x++)
                map[i * 32 + x] = map[i * 32 + (x < 25 ? 17 : 0)];
    }
    CopyBgTilemapBufferToVram(3);
    DecompressDataWithHeaderWram(gContestInterfaceTilemap, sScreen->iface);
    LoadPalette(gContestInterfaceAudiencePalette, BG_PLTT_OFFSET, BG_PLTT_SIZE);
    // box rows use palettes 5-8 and the green one (8) marks the player: the player is the first box
    CpuCopy16(&gPlttBufferUnfaded[BG_PLTT_ID(5)], &gPlttBufferUnfaded[BG_PLTT_ID(8)], PLTT_SIZE_4BPP);
    CpuCopy16(&gPlttBufferFaded[BG_PLTT_ID(8)], &gPlttBufferUnfaded[BG_PLTT_ID(5)], PLTT_SIZE_4BPP);
    ApplyStageLook();
    LoadPalette(sTextPal, BG_PLTT_ID(TEXT_PAL), PLTT_SIZE_4BPP);
    SetLayout(LAYOUT_STAGE);

    InitWindows(sWindowTemplates);
    DeactivateAllTextPrinters();
    for (i = 0; i < WIN_COUNT; i++)
        FillWindowPixelBuffer(i, PIXEL_FILL(0));
    PutCardWindows(CE_PARTICIPANTS);
    PutWindowTilemap(WIN_MSG);
    CopyBgTilemapBufferToVram(0);

    CreateStageSprites();
    sScreen->picSpriteId = SPRITE_NONE;
    DrawAudience();

    gTextFlags.canABSpeedUpPrint = TRUE;
    SetGpuReg(REG_OFFSET_BLDCNT, 0);
    SetGpuReg(REG_OFFSET_BLDALPHA, 0);
    SetGpuReg(REG_OFFSET_BLDY, 0);
    SetGpuReg(REG_OFFSET_WININ, WININ_WIN0_ALL | WININ_WIN1_ALL);
    SetGpuReg(REG_OFFSET_WINOUT, WINOUT_WIN01_ALL | WINOUT_WINOBJ_ALL);
    SetGpuReg(REG_OFFSET_DISPCNT, DISPCNT_MODE_0 | DISPCNT_OBJ_ON | DISPCNT_OBJ_1D_MAP | DISPCNT_WIN0_ON | DISPCNT_WIN1_ON);
    // the target of the animations: invisible, at the panel
    gBattlerSpriteIds[B_BATTLER_3] = CreateInvisibleSpriteWithCallback(SpriteCallbackDummy);
    InitSpriteAffineAnim(&gSprites[gBattlerSpriteIds[B_BATTLER_3]]);
    ShowBg(0);
    ShowBg(1);
    ShowBg(2);
    ShowBg(3);
    BeginNormalPaletteFade(PALETTES_ALL, 0, 16, 0, RGB_BLACK);
    SetVBlankCallback(VBlankCB_ContestEngine);
    CreateTask(Task_ContestEngine, 0);
    SetMainCallback2(CB2_ContestEngine);
}

static void Task_StartContestEngine(u8 taskId)
{
    if (!gPaletteFade.active)
    {
        CleanupOverworldWindowsAndTilemaps();
        SetMainCallback2(CB2_InitContestEngine);
        DestroyTask(taskId);
    }
}

// startcontest (Contest Hall, not link): the new engine replaces the original appeals
void StartContestEngine(void)
{
    LockPlayerFieldControls();
    gContestEngine = AllocZeroed(sizeof(*gContestEngine));
    sScreen = AllocZeroed(sizeof(*sScreen));
    sScreen->state = ST_FADE_IN;
    sScreen->flashWho = 0xFF;
    sScreen->hall = TRUE;
    SetupHallContest();
    CE_BeginContest(gContestEngine);
    gMain.savedCallback = CB2_ReturnToField;
    BeginNormalPaletteFade(PALETTES_ALL, 0, 0, 16, RGB_BLACK);
    CreateTask(Task_StartContestEngine, 10);
}
