// Motor de Concursos - screen (240x160), built from the original Contest graphics.
// The contest interface (BG2: contestant boxes, message box, blue move boxes), the speech-bubble
// symbols and the APPLAUSE meter are the Emerald ones. The stage (BG3) and two of the three judges
// were generated from the original art; the original judge sits in the middle.
// The screen only shows and collects choices; every rule lives in src/contest_engine.c.
#include "global.h"
#include "bg.h"
#include "contest.h"
#include "contest_engine.h"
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
#include "trainer_pokemon_sprites.h"
#include "window.h"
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

static const struct BgTemplate sBgTemplates[] =
{
    { .bg = 0, .charBaseIndex = 0, .mapBaseIndex = 30, .screenSize = 0, .paletteMode = 0, .priority = 0, .baseTile = 0 },
    { .bg = 2, .charBaseIndex = 0, .mapBaseIndex = 28, .screenSize = 0, .paletteMode = 0, .priority = 1, .baseTile = 0 },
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
    TC_SHADOW, TC_NAVY, TC_DISABLED, TC_LIGHT_RED, TC_WHITE,
};
static const u16 sTextPal[16] =
{
    RGB(0, 0, 0), RGB(9, 9, 9), RGB(27, 6, 6), RGB(4, 18, 4), RGB(5, 9, 27), RGB(31, 28, 10),
    RGB(20, 27, 20), RGB(20, 23, 31), RGB(26, 26, 25), RGB(5, 6, 11), RGB(17, 18, 21),
    RGB(31, 22, 22), RGB(31, 31, 31), RGB(31, 31, 31), RGB(31, 31, 31), RGB(31, 31, 31),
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
// 18x14 tiles in tiles 256-511, palettes 11-14
#define STAGE_PAL   11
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
#define PERFORMER_X 100
#define PERFORMER_Y 88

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
    ST_ROUND_INTRO,
    ST_CHOOSE_MOVE,
    ST_SEALED,
    ST_ACTION,
    ST_ACTION_MESSAGES,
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
    u16 picSpecies;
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
static void CreateStageSprites(void)
{
    u32 j;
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
static void DrawCard(u8 i)
{
    struct ContestEngine *ce = gContestEngine;
    struct CEParticipant *p = &ce->p[i];
    u8 *s;
    u32 k;

    FillWindowPixelBuffer(WIN_NAME0 + i, PIXEL_FILL(0));
    Print(WIN_NAME0 + i, FONT_NARROW, p->nickname, 5, 1, sColorDark);
    s = FormatPA(sScreen->buffer, p->pa);
    StringCopy(s, COMPOUND_STRING(" PA"));
    PrintRight(WIN_NAME0 + i, FONT_NARROW, sScreen->buffer, 94, 1, i == CE_PLAYER ? sColorBlue : sColorDark);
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
    if (p->combo.active)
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

static void ShowPerformer(u8 who)
{
    struct CEParticipant *p = &gContestEngine->p[who];
    if (sScreen->picSpriteId != SPRITE_NONE && sScreen->picSpecies == p->species)
        return;
    if (sScreen->picSpriteId != SPRITE_NONE)
        FreeAndDestroyMonPicSprite(sScreen->picSpriteId);
    sScreen->picSpriteId = CreateMonPicSprite(p->species, p->isShiny, p->personality, TRUE, PERFORMER_X, PERFORMER_Y, 15, TAG_NONE);
    sScreen->picSpecies = p->species;
    if (sScreen->picSpriteId != SPRITE_NONE)
        gSprites[sScreen->picSpriteId].oam.priority = 2;  // in front of the judges, behind the boxes
}

static void HidePerformer(void)
{
    if (sScreen->picSpriteId != SPRITE_NONE)
        FreeAndDestroyMonPicSprite(sScreen->picSpriteId);
    sScreen->picSpriteId = SPRITE_NONE;
    sScreen->picSpecies = SPECIES_NONE;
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

    while (*src != EOS)
    {
        while (*src == CHAR_SPACE || *src == CHAR_NEWLINE)
            src++;
        if (*src == EOS)
            break;
        for (n = 0; *src != EOS && *src != CHAR_SPACE && *src != CHAR_NEWLINE && n < sizeof(word) - 1; n++)
            word[n] = *src++;
        word[n] = EOS;
        {
            s32 w = GetStringWidth(FONT_NORMAL, word, 0);
            if (dst != start)
            {
                if (lineW + spaceW + w > MSG_WIDTH)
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
        s = StringCopy(sScreen->buffer, COMPOUND_STRING("PA "));
        s = ConvertIntToDecimalStringN(s, CE_GetPABase(move), STR_CONV_MODE_LEFT_ALIGN, 1);
        if (CE_GetInterference(move))
        {
            s = StringCopy(s, COMPOUND_STRING("  Interf. "));
            s = ConvertIntToDecimalStringN(s, CE_GetInterference(move), STR_CONV_MODE_LEFT_ALIGN, 1);
        }
        PrintRight(WIN_MINFO, FONT_NORMAL, sScreen->buffer, 142, 0, sColorWhite);

        if (move == p->lastMove)
            Print(WIN_MDESC, FONT_NORMAL, COMPOUND_STRING("Repetido: perde metade dos PA!"), 2, 0, sColorPink);
        else if (CE_MoveContinuesCombo(gContestEngine, CE_PLAYER, move))
            Print(WIN_MDESC, FONT_NORMAL, COMPOUND_STRING("COMBO! Continua a sequência."), 2, 0, sColorMint);
        else if (CE_GetComboKey(move))
            Print(WIN_MDESC, FONT_NORMAL, COMPOUND_STRING("Pode iniciar um combo."), 2, 0, sColorWhite);
        else
            Print(WIN_MDESC, FONT_NORMAL, COMPOUND_STRING("Não inicia combos."), 2, 0, sColorDisabled);
        if (mc != NULL && (gContestEngine->features & CE_FEAT_CONDITIONS))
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

static void BuildActionMessages(const struct CEActionReport *r)
{
    struct ContestEngine *ce = gContestEngine;
    u8 *b = sScreen->buffer, *s;
    u8 cat = CE_GetMoveCategory(r->move);
    u8 done = 0;
    u32 j, k;
    sScreen->msgCount = 0;
    sScreen->msgIndex = 0;

    // "X usou MOVE!" and what the move did to the sequence
    s = AppendName(b, r->actor);
    s = StringCopy(s, COMPOUND_STRING(" usou "));
    s = StringCopy(s, GetMoveName(r->move));
    s = StringCopy(s, COMPOUND_STRING("!"));
    switch (r->comboEvent)
    {
    case CE_COMBO_EVENT_PREPARED:    s = StringCopy(s, COMPOUND_STRING("\nAbriu um combo!")); break;
    case CE_COMBO_EVENT_FINISHED:    s = StringCopy(s, COMPOUND_STRING("\nCOMBO!")); break;
    case CE_COMBO_EVENT_LOST_THREAD: s = StringCopy(s, COMPOUND_STRING("\nPerdeu o fio do combo!")); break;
    case CE_COMBO_EVENT_ABANDONED:   s = StringCopy(s, COMPOUND_STRING("\nLargou o combo anterior.")); break;
    }
    AddMessage(b);
    if (r->slip)
        AddMessage(COMPOUND_STRING("O nervosismo atrapalhou a execução!"));

    // appeal points, with where they came from; the cards are refreshed on this message
    sScreen->paMsgIndex = sScreen->msgCount;
    s = AppendName(b, r->actor);
    s = StringCopy(s, COMPOUND_STRING(" ganhou "));
    s = FormatPA(s, r->paGained);
    s = StringCopy(s, COMPOUND_STRING(" PA!\nGolpe "));
    s = FormatPA(s, r->paMove);
    if (r->repeatPenalty)
    {
        s = StringCopy(s, COMPOUND_STRING(", repetido -"));
        s = FormatPA(s, r->repeatPenalty);
    }
    if (r->comboBonus)
    {
        s = StringCopy(s, COMPOUND_STRING(", combo +"));
        s = FormatPA(s, r->comboBonus);
    }
    if (r->audienceBonus)
    {
        s = StringCopy(s, COMPOUND_STRING(", plateia +"));
        s = FormatPA(s, r->audienceBonus);
    }
    AddMessage(b);

    // what the audience thought
    StringCopy(gStringVar1, sCategoryNames[cat]);
    StringCopy(gStringVar2, sCategoryNames[ce->category]);
    s = NULL;
    if (r->audienceFull)
        s = StringExpandPlaceholders(b, COMPOUND_STRING("A plateia foi ao delírio! Golpe {STR_VAR_1} num concurso {STR_VAR_2}!"));
    else if (r->audienceDelta > 0)
    {
        // the judges who only liked the theme say it together with the audience
        u8 theme = 0;
        for (j = 0; j < CE_JUDGES; j++)
            if (r->judgeReaction[j] > 0 && r->judgeReason[j] == CE_JR_THEME)
                theme |= 1 << j;
        done |= theme;
        if (theme == 0)
            s = StringCopy(b, COMPOUND_STRING("A plateia vibrou: é o tema do concurso!"));
        else if (theme == (1 << CE_JUDGES) - 1)
            s = StringCopy(b, COMPOUND_STRING("Plateia e jurados: é o tema do concurso!"));
        else
        {
            s = StringCopy(b, COMPOUND_STRING("Plateia"));
            s = StringCopy(s, (theme & (theme - 1)) ? COMPOUND_STRING(", ") : COMPOUND_STRING(" e "));
            s = AppendJudgeNames(s, theme);
            s = StringCopy(s, COMPOUND_STRING(": é o tema do concurso!"));
        }
    }
    else if (r->audienceDelta < 0)
        s = StringExpandPlaceholders(b, COMPOUND_STRING("A plateia esfriou: golpe {STR_VAR_1} não combina com um concurso {STR_VAR_2}."));
    if (s != NULL)
        AddMessage(b);

    // what each judge thought (one line per reason, judges with the same reason together)
    for (j = 0; j < CE_JUDGES; j++)
    {
        u8 mask = 0, reason = r->judgeReason[j];
        if ((done & (1 << j)) || r->judgeReaction[j] == 0 || reason == CE_JR_NONE)
            continue;
        for (k = j; k < CE_JUDGES; k++)
        {
            if (r->judgeReaction[k] != 0 && r->judgeReason[k] == reason)
                mask |= 1 << k;
        }
        done |= mask;
        StringCopy(gStringVar1, sCategoryPlurals[cat]);
        s = AppendJudgeNames(b, mask);
        s = StringCopy(s, COMPOUND_STRING(": "));
        StringExpandPlaceholders(s, sJudgeThoughts[reason]);
        AddMessage(b);
    }

    if (r->shieldUp)
        AddMessage(COMPOUND_STRING("Está protegido de interferências\nnesta rodada."));
    if (r->turnBoost)
        AddMessage(COMPOUND_STRING("Ganhou impulso: age antes na\npróxima rodada."));
    if (r->worsen)
        AddMessage(COMPOUND_STRING("Os próximos ficaram nervosos!"));
    for (k = 0; k < CE_PARTICIPANTS; k++)
    {
        if (r->blockedMask & (1 << k))
        {
            s = AppendName(b, k);
            StringCopy(s, COMPOUND_STRING(" estava protegido!"));
            AddMessage(b);
        }
        else if (r->hitMask & (1 << k))
        {
            s = AppendName(b, k);
            s = StringCopy(s, COMPOUND_STRING(" foi atrapalhado!"));
            if (r->brokenMask & (1 << k))
                s = StringCopy(s, COMPOUND_STRING("\nO combo dele foi rompido!"));
            AddMessage(b);
        }
    }
    if (r->condApplied != CE_COND_NONE)
    {
        s = AppendName(b, r->condTarget);
        s = StringCopy(s, COMPOUND_STRING(" ficou com\n"));
        s = StringCopy(s, sConditionNames[r->condApplied]);
        s = StringCopy(s, COMPOUND_STRING(" (nível "));
        s = ConvertIntToDecimalStringN(s, r->condLevel, STR_CONV_MODE_LEFT_ALIGN, 1);
        StringCopy(s, COMPOUND_STRING(")!"));
        AddMessage(b);
    }
    else if (r->condResisted && r->condTarget < CE_PARTICIPANTS)
    {
        s = AppendName(b, r->condTarget);
        StringCopy(s, COMPOUND_STRING(" resistiu à condição."));
        AddMessage(b);
    }
    if (r->condRecovered)
    {
        s = AppendName(b, r->actor);
        s = StringCopy(s, COMPOUND_STRING(" se livrou de\n"));
        s = StringCopy(s, sConditionNames[r->condRecovered]);
        StringCopy(s, COMPOUND_STRING("."));
        AddMessage(b);
    }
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
    LoadOam();
    ProcessSpriteCopyRequests();
    TransferPlttBuffer();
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
            ShowMessage(COMPOUND_STRING("Concurso {STR_VAR_1}! 5 rodadas: escolha um golpe por rodada. Golpes em sequência formam combos!"));
            sScreen->state = ST_INTRO;
        }
        break;
    case ST_INTRO:
        if (MessageDone())
        {
            // what this rank adds to the previous one
            static const u8 *const sRankNews[] =
            {
                [CONTEST_RANK_SUPER]  = COMPOUND_STRING("Novo no Super: quem é atrapalhado fica nervoso e pode errar, e cada jurado tem o seu temperamento."),
                [CONTEST_RANK_HYPER]  = COMPOUND_STRING("Novo no Hyper: alguns golpes causam condições que enfraquecem os rivais."),
                [CONTEST_RANK_MASTER] = COMPOUND_STRING("Novo no Master: cada jurado tem uma especialidade. Observe as reações!"),
            };
            if (ce->rank >= CONTEST_RANK_SUPER && ce->rank <= CONTEST_RANK_MASTER && sScreen->msgIndex == 0)
            {
                sScreen->msgIndex = 1;
                ShowMessage(sRankNews[ce->rank]);
                break;
            }
            sScreen->msgIndex = 0;
            sScreen->state = ST_ROUND_INTRO;
        }
        break;
    case ST_ROUND_INTRO:
        DrawAudience();
        DrawJudges(NULL);
        DrawCards();
        ShowPerformer(CE_PLAYER);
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
            ShowMessage(COMPOUND_STRING("Escolhas seladas! A ordem da\nrodada está nos cartões."));
        }
        break;
    case ST_SEALED:
        if (MessageDone())
            sScreen->state = ST_ACTION;
        break;
    case ST_ACTION:
        if (!CE_ResolveNext(ce, &sScreen->report))
        {
            sScreen->state = ST_ROUND_END;
            break;
        }
        ShowPerformer(sScreen->report.actor);
        PlayCry_Normal(ce->p[sScreen->report.actor].species, 0);
        BuildActionMessages(&sScreen->report);
        DrawJudges(sScreen->report.judgeReaction);
        ShowMessage(sScreen->messages[sScreen->msgIndex++]);
        sScreen->state = ST_ACTION_MESSAGES;
        break;
    case ST_ACTION_MESSAGES:
        if (MessageDone())
        {
            if (sScreen->msgIndex == sScreen->paMsgIndex)
            {
                DrawAudience();
                DrawCards();
            }
            if (sScreen->msgIndex < sScreen->msgCount)
                ShowMessage(sScreen->messages[sScreen->msgIndex++]);
            else
                sScreen->state = ST_ACTION;
        }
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
    for (i = 0; i < ARRAY_COUNT(sBgTemplates); i++)
        SetBgTilemapBuffer(sBgTemplates[i].bg, AllocZeroed(BG_SCREEN_SIZE));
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
    CopyBgTilemapBufferToVram(3);
    DecompressDataWithHeaderWram(gContestInterfaceTilemap, sScreen->iface);
    LoadPalette(gContestInterfaceAudiencePalette, BG_PLTT_OFFSET, BG_PLTT_SIZE);
    // box rows use palettes 5-8 and the green one (8) marks the player: the player is the first box
    CpuCopy16(&gPlttBufferUnfaded[BG_PLTT_ID(5)], &gPlttBufferUnfaded[BG_PLTT_ID(8)], PLTT_SIZE_4BPP);
    CpuCopy16(&gPlttBufferFaded[BG_PLTT_ID(8)], &gPlttBufferUnfaded[BG_PLTT_ID(5)], PLTT_SIZE_4BPP);
    LoadPalette(sStagePal, BG_PLTT_ID(STAGE_PAL), 4 * PLTT_SIZE_4BPP);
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
    SetGpuReg(REG_OFFSET_DISPCNT, DISPCNT_MODE_0 | DISPCNT_OBJ_ON | DISPCNT_OBJ_1D_MAP);
    ShowBg(0);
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
    sScreen->hall = TRUE;
    SetupHallContest();
    gMain.savedCallback = CB2_ReturnToField;
    BeginNormalPaletteFade(PALETTES_ALL, 0, 0, 16, RGB_BLACK);
    CreateTask(Task_StartContestEngine, 10);
}
