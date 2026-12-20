// Motor de Concursos - screen (240x160).
// Stage with the active performer and the three judges on the left, four participant cards on the
// right, header with category / round / audience, and the bottom box for messages and choices.
// The screen only shows and collects choices; every rule lives in src/contest_engine.c.
#include "global.h"
#include "bg.h"
#include "contest.h"
#include "contest_engine.h"
#include "event_data.h"
#include "gpu_regs.h"
#include "main.h"
#include "malloc.h"
#include "menu.h"
#include "menu_helpers.h"
#include "move.h"
#include "overworld.h"
#include "palette.h"
#include "pokemon.h"
#include "pokemon_icon.h"
#include "random.h"
#include "scanline_effect.h"
#include "sound.h"
#include "sprite.h"
#include "string_util.h"
#include "task.h"
#include "text.h"
#include "text_window.h"
#include "trainer_pokemon_sprites.h"
#include "window.h"
#include "constants/rgb.h"
#include "constants/songs.h"

extern const struct ContestPokemon gContestOpponents[];
u32 GetContestOpponentsCount(void);

enum
{
    WIN_HEADER,
    WIN_JUDGES,
    WIN_CARD0,
    WIN_CARD1,
    WIN_CARD2,
    WIN_CARD3,
    WIN_MSG,
    WIN_LEFT,
    WIN_RIGHT,
    WIN_RESULT,
    WIN_COUNT
};

#define FRAME_TILE  1
#define FRAME_PAL   14
#define TEXT_PAL    15
#define MSG_COUNT   10
#define MSG_LEN     96

static const struct BgTemplate sBgTemplates[] =
{
    { .bg = 0, .charBaseIndex = 0, .mapBaseIndex = 30, .screenSize = 0, .paletteMode = 0, .priority = 0, .baseTile = 0 },
    { .bg = 3, .charBaseIndex = 2, .mapBaseIndex = 31, .screenSize = 0, .paletteMode = 0, .priority = 3, .baseTile = 0 },
};

static const struct WindowTemplate sWindowTemplates[] =
{
    [WIN_HEADER] = { .bg = 0, .tilemapLeft = 0,  .tilemapTop = 0,  .width = 30, .height = 2,  .paletteNum = TEXT_PAL, .baseBlock = 16 },
    [WIN_JUDGES] = { .bg = 0, .tilemapLeft = 0,  .tilemapTop = 7,  .width = 17, .height = 2,  .paletteNum = TEXT_PAL, .baseBlock = 740 },
    [WIN_CARD0]  = { .bg = 0, .tilemapLeft = 21, .tilemapTop = 2,  .width = 8,  .height = 3,  .paletteNum = TEXT_PAL, .baseBlock = 93 },
    [WIN_CARD1]  = { .bg = 0, .tilemapLeft = 21, .tilemapTop = 5,  .width = 8,  .height = 3,  .paletteNum = TEXT_PAL, .baseBlock = 117 },
    [WIN_CARD2]  = { .bg = 0, .tilemapLeft = 21, .tilemapTop = 8,  .width = 8,  .height = 3,  .paletteNum = TEXT_PAL, .baseBlock = 141 },
    [WIN_CARD3]  = { .bg = 0, .tilemapLeft = 21, .tilemapTop = 11, .width = 8,  .height = 3,  .paletteNum = TEXT_PAL, .baseBlock = 165 },
    [WIN_MSG]    = { .bg = 0, .tilemapLeft = 1,  .tilemapTop = 15, .width = 28, .height = 4,  .paletteNum = TEXT_PAL, .baseBlock = 189 },
    [WIN_LEFT]   = { .bg = 0, .tilemapLeft = 1,  .tilemapTop = 13, .width = 16, .height = 6,  .paletteNum = TEXT_PAL, .baseBlock = 301 },
    [WIN_RIGHT]  = { .bg = 0, .tilemapLeft = 19, .tilemapTop = 13, .width = 10, .height = 6,  .paletteNum = TEXT_PAL, .baseBlock = 397 },
    [WIN_RESULT] = { .bg = 0, .tilemapLeft = 1,  .tilemapTop = 3,  .width = 28, .height = 10, .paletteNum = TEXT_PAL, .baseBlock = 460 },
    DUMMY_WIN_TEMPLATE
};

static const u32 sStageGfx[] = INCBIN_U32("graphics/contest_engine/stage.4bpp");
static const u16 sStageTilemap[] = INCBIN_U16("graphics/contest_engine/stage.bin");
static const u16 sStagePal[] = INCBIN_U16("graphics/contest_engine/stage.gbapal");

// text colours: background, foreground, shadow
static const u8 sColorLight[] = { TEXT_COLOR_TRANSPARENT, TEXT_COLOR_WHITE, TEXT_COLOR_DARK_GRAY };
static const u8 sColorDark[]  = { TEXT_COLOR_TRANSPARENT, TEXT_COLOR_DARK_GRAY, TEXT_COLOR_LIGHT_GRAY };
static const u8 sColorBox[]   = { TEXT_COLOR_WHITE, TEXT_COLOR_DARK_GRAY, TEXT_COLOR_LIGHT_GRAY };
static const u8 sColorGrey[]  = { TEXT_COLOR_WHITE, TEXT_COLOR_LIGHT_GRAY, TEXT_COLOR_WHITE };
static const u8 sColorRed[]   = { TEXT_COLOR_TRANSPARENT, TEXT_COLOR_RED, TEXT_COLOR_LIGHT_RED };
static const u8 sColorGreen[] = { TEXT_COLOR_TRANSPARENT, TEXT_COLOR_GREEN, TEXT_COLOR_LIGHT_GREEN };
static const u8 sColorBlue[]  = { TEXT_COLOR_TRANSPARENT, TEXT_COLOR_BLUE, TEXT_COLOR_LIGHT_BLUE };
static const u8 sColorBoxRed[] = { TEXT_COLOR_WHITE, TEXT_COLOR_RED, TEXT_COLOR_LIGHT_RED };
static const u8 sColorBoxBlue[] = { TEXT_COLOR_WHITE, TEXT_COLOR_BLUE, TEXT_COLOR_LIGHT_BLUE };
static const u8 sColorBoxGreen[] = { TEXT_COLOR_WHITE, TEXT_COLOR_GREEN, TEXT_COLOR_LIGHT_GREEN };

static const u8 sText_CatCool[]   = _("LEGAL");
static const u8 sText_CatBeauty[] = _("BELO");
static const u8 sText_CatCute[]   = _("FOFO");
static const u8 sText_CatSmart[]  = _("INTELIGENTE");
static const u8 sText_CatTough[]  = _("DURÃO");
static const u8 *const sCategoryNames[CONTEST_CATEGORIES_COUNT] =
{
    sText_CatCool, sText_CatBeauty, sText_CatCute, sText_CatSmart, sText_CatTough
};

static const u8 sText_IntApresentar[] = _("Apresentar");
static const u8 sText_IntPreparar[]   = _("Preparar");
static const u8 sText_IntManter[]     = _("Manter");
static const u8 sText_IntArriscar[]   = _("Arriscar");
static const u8 sText_IntFinalizar[]  = _("Finalizar");
static const u8 *const sIntentNames[CE_INTENT_COUNT] =
{
    sText_IntApresentar, sText_IntPreparar, sText_IntManter, sText_IntArriscar, sText_IntFinalizar
};
static const u8 sText_DescApresentar[] = _("Apelo simples,\nsem estratégia.");
static const u8 sText_DescPreparar[]   = _("Abre um combo\npara a próxima\nação.");
static const u8 sText_DescManter[]     = _("Prolonga o\ncombo: +1 PA.");
static const u8 sText_DescArriscar[]   = _("+50% PA ou a\nmetade (e mais\nnervosismo).");
static const u8 sText_DescFinalizar[]  = _("Fecha o combo:\n+2 PA, +1 por\netapa.");
static const u8 *const sIntentDescs[CE_INTENT_COUNT] =
{
    sText_DescApresentar, sText_DescPreparar, sText_DescManter, sText_DescArriscar, sText_DescFinalizar
};
static const u8 sText_ReasonNotStarter[]   = _("Este movimento\nnão inicia combos.");
static const u8 sText_ReasonNoCombo[]      = _("Nenhum combo\npreparado.");
static const u8 sText_ReasonNotContinuer[] = _("Não continua\no seu combo.");
static const u8 sText_ReasonMaxStages[]    = _("O combo já\nestá no limite.");
static const u8 sText_ReasonLastRound[]    = _("Não há ação\ndepois desta.");
static const u8 *const sReasons[] =
{
    NULL, sText_ReasonNotStarter, sText_ReasonNoCombo, sText_ReasonNotContinuer, sText_ReasonMaxStages, sText_ReasonLastRound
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
    ST_CHOOSE_INTENT,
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
    u8 intentCursor;
    u8 msgCount;
    u8 msgIndex;
    u8 paMsgIndex;
    bool8 waitingInput;
    bool8 resultsShown;
    u8 picSpriteId;
    u16 picSpecies;
    u8 iconSpriteIds[CE_PARTICIPANTS];
    struct CEActionReport report;
    u8 messages[MSG_COUNT][MSG_LEN];
    u8 buffer[128];
};

static EWRAM_DATA struct CEScreen *sScreen = NULL;

static void CB2_InitContestEngine(void);
static void Task_ContestEngine(u8 taskId);

// ---------------------------------------------------------------- setup of the Contest
static void LoadPlayerParticipant(struct CEParticipant *p)
{
    u32 i;
    struct Pokemon *mon = &gPlayerParty[0];
    for (i = 0; i < PARTY_SIZE; i++)
    {
        if (GetMonData(&gPlayerParty[i], MON_DATA_SPECIES) != SPECIES_NONE && !GetMonData(&gPlayerParty[i], MON_DATA_IS_EGG))
        {
            mon = &gPlayerParty[i];
            break;
        }
    }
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

static bool8 OpponentFits(const struct ContestPokemon *o, u8 category)
{
    if (o->whichRank != CONTEST_RANK_NORMAL || o->filter == CONTEST_FILTER_ONLY_POSTGAME || o->species == SPECIES_NONE)
        return FALSE;
    switch (category)
    {
    case CONTEST_CATEGORY_COOL:   return o->aiPool_Cool;
    case CONTEST_CATEGORY_BEAUTY: return o->aiPool_Beauty;
    case CONTEST_CATEGORY_CUTE:   return o->aiPool_Cute;
    case CONTEST_CATEGORY_SMART:  return o->aiPool_Smart;
    default:                      return o->aiPool_Tough;
    }
}

static void SetupContest(u8 category)
{
    u32 i, n = 0, count = GetContestOpponentsCount();
    u8 pool[64];
    u32 seed = Random32();

    CE_Init(gContestEngine, category, seed);
    LoadPlayerParticipant(&gContestEngine->p[CE_PLAYER]);
    for (i = 0; i < count && n < ARRAY_COUNT(pool); i++)
        if (OpponentFits(&gContestOpponents[i], category))
            pool[n++] = i;
    for (i = 1; i < CE_PARTICIPANTS; i++)
    {
        u32 k = (n > 0) ? Random() % n : 0;
        LoadOpponentParticipant(&gContestEngine->p[i], &gContestOpponents[pool[k]], Random() % NUM_NATURES);
        pool[k] = pool[--n];
    }
}

// ---------------------------------------------------------------- drawing helpers
static void Print(u8 win, u8 font, const u8 *str, u8 x, u8 y, const u8 *colors)
{
    AddTextPrinterParameterized3(win, font, x, y, colors, TEXT_SKIP_DRAW, str);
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

static void DrawHeader(void)
{
    struct ContestEngine *ce = gContestEngine;
    u8 *s = sScreen->buffer;
    u32 i;
    FillWindowPixelBuffer(WIN_HEADER, PIXEL_FILL(0));
    s = StringCopy(s, sCategoryNames[ce->category]);
    s = StringCopy(s, COMPOUND_STRING("  RODADA "));
    s = ConvertIntToDecimalStringN(s, min(ce->round + 1, CE_ROUNDS), STR_CONV_MODE_LEFT_ALIGN, 1);
    s = StringCopy(s, COMPOUND_STRING("/5"));
    Print(WIN_HEADER, FONT_SMALL, sScreen->buffer, 4, 2, sColorLight);
    Print(WIN_HEADER, FONT_SMALL, COMPOUND_STRING("PLATEIA"), 150, 2, sColorLight);
    for (i = 0; i < 5; i++)
    {
        FillWindowPixelRect(WIN_HEADER, PIXEL_FILL(TEXT_COLOR_DARK_GRAY), 190 + i * 9, 4, 7, 7);
        FillWindowPixelRect(WIN_HEADER, PIXEL_FILL(i < ce->audience ? TEXT_COLOR_RED : TEXT_COLOR_LIGHT_GRAY), 191 + i * 9, 5, 5, 5);
    }
    CopyWindowToVram(WIN_HEADER, COPYWIN_FULL);
}

static void DrawJudges(const s8 *reactions)
{
    static const u8 sJudgeX[CE_JUDGES] = { 26, 60, 94 };
    u32 j;
    FillWindowPixelBuffer(WIN_JUDGES, PIXEL_FILL(0));
    if (reactions != NULL)
    {
        for (j = 0; j < CE_JUDGES; j++)
        {
            u8 *s = sScreen->buffer;
            const u8 *colors = sColorBox;
            s8 v = reactions[j];
            if (v > 0)
            {
                *s++ = CHAR_PLUS;
                colors = sColorBoxGreen;
            }
            else if (v < 0)
            {
                *s++ = CHAR_HYPHEN;
                colors = sColorBoxRed;
            }
            s = ConvertIntToDecimalStringN(s, v < 0 ? -v : v, STR_CONV_MODE_LEFT_ALIGN, 1);
            // a small speech bubble under each judge
            FillWindowPixelRect(WIN_JUDGES, PIXEL_FILL(TEXT_COLOR_DARK_GRAY), sJudgeX[j] - 3, 0, 17, 12);
            FillWindowPixelRect(WIN_JUDGES, PIXEL_FILL(TEXT_COLOR_WHITE), sJudgeX[j] - 2, 1, 15, 10);
            Print(WIN_JUDGES, FONT_SMALL, sScreen->buffer, sJudgeX[j] + (v == 0 ? 2 : 0), 0, colors);
        }
    }
    CopyWindowToVram(WIN_JUDGES, COPYWIN_FULL);
}

static void DrawCard(u8 i)
{
    struct ContestEngine *ce = gContestEngine;
    struct CEParticipant *p = &ce->p[i];
    u8 win = WIN_CARD0 + i;
    u8 *s;
    u32 k;

    FillWindowPixelBuffer(win, PIXEL_FILL(0));
    Print(win, FONT_SMALL, p->nickname, 0, 0, i == CE_PLAYER ? sColorBlue : sColorDark);
    // execution position of this round
    for (k = 0; k < CE_PARTICIPANTS; k++)
    {
        if (ce->order[k] == i && ce->round < CE_ROUNDS && sScreen->state >= ST_SEALED && sScreen->state <= ST_ROUND_END)
        {
            s = ConvertIntToDecimalStringN(sScreen->buffer, k + 1, STR_CONV_MODE_LEFT_ALIGN, 1);
            StringCopy(s, COMPOUND_STRING("º"));
            Print(win, FONT_SMALL, sScreen->buffer, 51, 0, p->acted ? sColorDark : sColorRed);
        }
    }
    s = FormatPA(sScreen->buffer, p->pa);
    StringCopy(s, COMPOUND_STRING(" PA"));
    Print(win, FONT_SMALL, sScreen->buffer, 0, 12, sColorDark);
    // one status, by priority: combo, a condition, nervousness
    if (p->combo.active)
    {
        Print(win, FONT_SMALL, COMPOUND_STRING("COMBO"), 38, 12, sColorGreen);
    }
    else
    {
        for (k = 1; k < CE_COND_COUNT; k++)
            if (p->cond[k].level)
                break;
        if (k < CE_COND_COUNT)
        {
            Print(win, FONT_SMALL, sConditionShort[k], 44, 12, sColorRed);
        }
        else if (p->nerv >= 10)
        {
            s = StringCopy(sScreen->buffer, COMPOUND_STRING("N"));
            ConvertIntToDecimalStringN(s, p->nerv, STR_CONV_MODE_LEFT_ALIGN, 3);
            Print(win, FONT_SMALL, sScreen->buffer, 44, 12, sColorRed);
        }
    }
    CopyWindowToVram(win, COPYWIN_FULL);
}

static void DrawCards(void)
{
    u32 i;
    for (i = 0; i < CE_PARTICIPANTS; i++)
        DrawCard(i);
}

static void ShowPerformer(u8 who)
{
    struct CEParticipant *p = &gContestEngine->p[who];
    if (sScreen->picSpriteId != SPRITE_NONE && sScreen->picSpecies == p->species)
        return;
    if (sScreen->picSpriteId != SPRITE_NONE)
        FreeAndDestroyMonPicSprite(sScreen->picSpriteId);
    sScreen->picSpriteId = CreateMonPicSprite(p->species, p->isShiny, p->personality, TRUE, 68, 82, 15, TAG_NONE);
    sScreen->picSpecies = p->species;
    if (sScreen->picSpriteId != SPRITE_NONE)
        gSprites[sScreen->picSpriteId].oam.priority = 1;
}

static void HidePerformer(void)
{
    if (sScreen->picSpriteId != SPRITE_NONE)
        FreeAndDestroyMonPicSprite(sScreen->picSpriteId);
    sScreen->picSpriteId = SPRITE_NONE;
    sScreen->picSpecies = SPECIES_NONE;
}

static void ClearBottom(void)
{
    u32 i;
    ClearStdWindowAndFrameToTransparent(WIN_MSG, FALSE);
    if (!sScreen->resultsShown)  // the choice frames share row 12 with the results box
    {
        ClearStdWindowAndFrameToTransparent(WIN_LEFT, FALSE);
        ClearStdWindowAndFrameToTransparent(WIN_RIGHT, FALSE);
        for (i = WIN_CARD0; i <= WIN_CARD3; i++)  // the choice frames overlap the last card
            PutWindowTilemap(i);
        PutWindowTilemap(WIN_JUDGES);
    }
    CopyBgTilemapBufferToVram(0);
}

static void ShowMessage(const u8 *str)
{
    ClearBottom();
    DrawStdFrameWithCustomTileAndPalette(WIN_MSG, FALSE, FRAME_TILE, FRAME_PAL);
    FillWindowPixelBuffer(WIN_MSG, PIXEL_FILL(TEXT_COLOR_WHITE));
    StringExpandPlaceholders(gStringVar4, str);
    AddTextPrinterParameterized(WIN_MSG, FONT_NORMAL, gStringVar4, 0, 1, min(GetPlayerTextSpeedDelay(), 1), NULL);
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

// ---------------------------------------------------------------- choice menus
static void DrawMoveMenu(void)
{
    struct CEParticipant *p = &gContestEngine->p[CE_PLAYER];
    u16 move = p->moves[sScreen->moveCursor];
    u32 i;
    u8 *s;

    FillWindowPixelBuffer(WIN_LEFT, PIXEL_FILL(TEXT_COLOR_WHITE));
    for (i = 0; i < MAX_MON_MOVES; i++)
    {
        u8 x = (i % 2) * 64, y = 4 + (i / 2) * 22;
        if (p->moves[i] == MOVE_NONE)
        {
            Print(WIN_LEFT, FONT_NARROW, COMPOUND_STRING("-"), x + 8, y, sColorBox);
            continue;
        }
        if (i == sScreen->moveCursor)
            Print(WIN_LEFT, FONT_NARROW, COMPOUND_STRING("▶"), x, y, sColorBox);
        Print(WIN_LEFT, FONT_NARROW, GetMoveName(p->moves[i]), x + 8, y, sColorBox);
    }
    CopyWindowToVram(WIN_LEFT, COPYWIN_GFX);

    FillWindowPixelBuffer(WIN_RIGHT, PIXEL_FILL(TEXT_COLOR_WHITE));
    if (move != MOVE_NONE)
    {
        const struct CEMoveCondition *mc = CE_GetMoveCondition(move);
        u8 cat = CE_GetMoveCategory(move);
        Print(WIN_RIGHT, FONT_SMALL, sCategoryNames[cat], 0, 0, cat == gContestEngine->category ? sColorBoxRed : sColorBox);
        s = StringCopy(sScreen->buffer, COMPOUND_STRING("PA "));
        ConvertIntToDecimalStringN(s, CE_GetPABase(move), STR_CONV_MODE_LEFT_ALIGN, 1);
        Print(WIN_RIGHT, FONT_SMALL, sScreen->buffer, 56, 0, sColorBox);
        if (CE_GetInterference(move))
        {
            s = StringCopy(sScreen->buffer, COMPOUND_STRING("Interf. "));
            ConvertIntToDecimalStringN(s, CE_GetInterference(move), STR_CONV_MODE_LEFT_ALIGN, 1);
            Print(WIN_RIGHT, FONT_SMALL, sScreen->buffer, 0, 12, sColorBox);
        }
        else
        {
            Print(WIN_RIGHT, FONT_SMALL, COMPOUND_STRING("Sem interferência"), 0, 12, sColorGrey);
        }
        if (CE_MoveContinuesCombo(gContestEngine, CE_PLAYER, move))
            Print(WIN_RIGHT, FONT_SMALL, COMPOUND_STRING("Continua o combo!"), 0, 24, sColorBoxBlue);
        else if (CE_GetComboKey(move))
            Print(WIN_RIGHT, FONT_SMALL, COMPOUND_STRING("Pode iniciar combo"), 0, 24, sColorBox);
        if (mc != NULL)
        {
            s = StringCopy(sScreen->buffer, sConditionNames[mc->condition]);
            *s++ = CHAR_SPACE;
            s = ConvertIntToDecimalStringN(s, mc->chance, STR_CONV_MODE_LEFT_ALIGN, 3);
            StringCopy(s, COMPOUND_STRING("%"));
            Print(WIN_RIGHT, FONT_SMALL, sScreen->buffer, 0, 36, sColorBoxRed);
        }
    }
    CopyWindowToVram(WIN_RIGHT, COPYWIN_GFX);
}

static void DrawIntentMenu(void)
{
    u32 i;
    u8 reason;
    u8 *s;
    FillWindowPixelBuffer(WIN_LEFT, PIXEL_FILL(TEXT_COLOR_WHITE));
    for (i = 0; i < CE_INTENT_COUNT; i++)
    {
        u8 x = (i % 2) * 64, y = 2 + (i / 2) * 15;
        bool8 ok = CE_CheckIntent(gContestEngine, CE_PLAYER, sScreen->moveCursor, i) == CE_REASON_OK;
        if (i == sScreen->intentCursor)
            Print(WIN_LEFT, FONT_SMALL, COMPOUND_STRING("▶"), x, y, sColorBox);
        Print(WIN_LEFT, FONT_SMALL, sIntentNames[i], x + 8, y, ok ? sColorBox : sColorGrey);
    }
    CopyWindowToVram(WIN_LEFT, COPYWIN_GFX);

    FillWindowPixelBuffer(WIN_RIGHT, PIXEL_FILL(TEXT_COLOR_WHITE));
    reason = CE_CheckIntent(gContestEngine, CE_PLAYER, sScreen->moveCursor, sScreen->intentCursor);
    if (reason != CE_REASON_OK)
    {
        Print(WIN_RIGHT, FONT_SMALL, sReasons[reason], 0, 0, sColorBoxRed);
    }
    else
    {
        s16 eff = CE_PreviewEfficiency(gContestEngine, CE_PLAYER, sScreen->moveCursor, sScreen->intentCursor);
        Print(WIN_RIGHT, FONT_SMALL, sIntentDescs[sScreen->intentCursor], 0, 0, sColorBox);
        s = StringCopy(sScreen->buffer, COMPOUND_STRING("Efic. "));
        if (eff >= 0)
            *s++ = CHAR_PLUS;
        s = FormatPA(s, eff);
        StringCopy(s, COMPOUND_STRING("%"));
        Print(WIN_RIGHT, FONT_SMALL, sScreen->buffer, 0, 36, eff < 0 ? sColorBoxRed : sColorBoxBlue);
    }
    CopyWindowToVram(WIN_RIGHT, COPYWIN_GFX);
}

static void OpenChoiceWindows(void)
{
    ClearBottom();
    DrawStdFrameWithCustomTileAndPalette(WIN_LEFT, FALSE, FRAME_TILE, FRAME_PAL);
    DrawStdFrameWithCustomTileAndPalette(WIN_RIGHT, FALSE, FRAME_TILE, FRAME_PAL);
    PutWindowTilemap(WIN_LEFT);
    PutWindowTilemap(WIN_RIGHT);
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

static void BuildActionMessages(const struct CEActionReport *r)
{
    u8 *b = sScreen->buffer, *s;
    u32 k;
    sScreen->msgCount = 0;
    sScreen->msgIndex = 0;

    // "X usou MOVE! (intent)"
    s = AppendName(b, r->actor);
    s = StringCopy(s, COMPOUND_STRING(" usou "));
    s = StringCopy(s, GetMoveName(r->move));
    s = StringCopy(s, COMPOUND_STRING("!\n"));
    if (r->intentDropped)
        s = StringCopy(s, COMPOUND_STRING("O combo caiu: virou apresentação."));
    else
    {
        s = StringCopy(s, COMPOUND_STRING("Intenção: "));
        s = StringCopy(s, sIntentNames[r->intent]);
        s = StringCopy(s, COMPOUND_STRING("."));
    }
    AddMessage(b);

    if (r->comboEvent == CE_COMBO_EVENT_ABANDONED)
        AddMessage(COMPOUND_STRING("O combo anterior foi abandonado."));
    if (r->slip)
        AddMessage(COMPOUND_STRING("O nervosismo atrapalhou a execução!"));
    if (r->riskSuccess)
        AddMessage(COMPOUND_STRING("O risco valeu a pena!"));
    if (r->riskFail)
        AddMessage(COMPOUND_STRING("O risco falhou... a apresentação\nperdeu força."));
    switch (r->comboEvent)
    {
    case CE_COMBO_EVENT_PREPARED:  AddMessage(COMPOUND_STRING("Combo preparado! A próxima ação\npode mantê-lo ou finalizá-lo.")); break;
    case CE_COMBO_EVENT_MAINTAINED: AddMessage(COMPOUND_STRING("Combo mantido!")); break;
    case CE_COMBO_EVENT_FINISHED:  AddMessage(COMPOUND_STRING("COMBO FINALIZADO!")); break;
    case CE_COMBO_EVENT_LOST_THREAD: AddMessage(COMPOUND_STRING("Perdeu o fio do combo!")); break;
    }
    if (r->audienceFull)
        AddMessage(COMPOUND_STRING("A plateia foi ao delírio! +2 PA"));

    // appeal points: the cards are refreshed when this message is shown
    sScreen->paMsgIndex = sScreen->msgCount;
    s = AppendName(b, r->actor);
    s = StringCopy(s, COMPOUND_STRING(" ganhou "));
    s = FormatPA(s, r->paGained);
    s = StringCopy(s, COMPOUND_STRING(" PA."));
    if (r->comboBonus)
    {
        s = StringCopy(s, COMPOUND_STRING("\n(combo +"));
        s = FormatPA(s, r->comboBonus);
        s = StringCopy(s, COMPOUND_STRING(")"));
    }
    AddMessage(b);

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
            s = StringCopy(s, COMPOUND_STRING(" sofreu interferência!"));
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
    sScreen->resultsShown = TRUE;
    for (i = 0; i < CE_PARTICIPANTS; i++)
        if (sScreen->iconSpriteIds[i] != SPRITE_NONE)
            gSprites[sScreen->iconSpriteIds[i]].invisible = TRUE;
    ClearWindowTilemap(WIN_JUDGES);
    DrawStdFrameWithCustomTileAndPalette(WIN_RESULT, FALSE, FRAME_TILE, FRAME_PAL);
    FillWindowPixelBuffer(WIN_RESULT, PIXEL_FILL(TEXT_COLOR_WHITE));
    Print(WIN_RESULT, FONT_SMALL, COMPOUND_STRING("RESULTADO"), 4, 2, sColorBoxRed);
    Print(WIN_RESULT, FONT_SMALL, COMPOUND_STRING("PA"), 110, 2, sColorBox);
    Print(WIN_RESULT, FONT_SMALL, COMPOUND_STRING("Jurados"), 136, 2, sColorBox);
    Print(WIN_RESULT, FONT_SMALL, COMPOUND_STRING("Total"), 184, 2, sColorBox);
    for (i = 0; i < CE_PARTICIPANTS; i++)
    {
        u8 who = ce->ranking[i];
        u8 y = 18 + i * 14;
        const u8 *colors = (who == CE_PLAYER) ? sColorBoxBlue : sColorBox;
        s = ConvertIntToDecimalStringN(sScreen->buffer, i + 1, STR_CONV_MODE_LEFT_ALIGN, 1);
        StringCopy(s, COMPOUND_STRING("º"));
        Print(WIN_RESULT, FONT_NORMAL, sScreen->buffer, 4, y, colors);
        Print(WIN_RESULT, FONT_NORMAL, ce->p[who].nickname, 22, y, colors);
        ConvertIntToDecimalStringN(sScreen->buffer, ce->finalPA[who], STR_CONV_MODE_LEFT_ALIGN, 3);
        Print(WIN_RESULT, FONT_NORMAL, sScreen->buffer, 110, y, colors);
        s = sScreen->buffer;
        if (ce->judgeAdjust[who] > 0)
            *s++ = CHAR_PLUS;
        else if (ce->judgeAdjust[who] < 0)
            *s++ = CHAR_HYPHEN;
        ConvertIntToDecimalStringN(s, ce->judgeAdjust[who] < 0 ? -ce->judgeAdjust[who] : ce->judgeAdjust[who], STR_CONV_MODE_LEFT_ALIGN, 1);
        Print(WIN_RESULT, FONT_NORMAL, sScreen->buffer, 146, y, ce->judgeAdjust[who] < 0 ? sColorBoxRed : colors);
        ConvertIntToDecimalStringN(sScreen->buffer, ce->finalTotal[who], STR_CONV_MODE_LEFT_ALIGN, 3);
        Print(WIN_RESULT, FONT_NORMAL, sScreen->buffer, 188, y, colors);
    }
    PutWindowTilemap(WIN_RESULT);
    CopyWindowToVram(WIN_RESULT, COPYWIN_FULL);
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
            u8 *s = StringCopy(gStringVar1, sCategoryNames[ce->category]);
            *s = EOS;
            ShowMessage(COMPOUND_STRING("Concurso {STR_VAR_1}! Novo motor:\nmovimento + intenção, 5 rodadas."));
            sScreen->state = ST_INTRO;
        }
        break;
    case ST_INTRO:
        if (MessageDone())
            sScreen->state = ST_ROUND_INTRO;
        break;
    case ST_ROUND_INTRO:
        DrawHeader();
        DrawJudges(NULL);
        DrawCards();
        ShowPerformer(CE_PLAYER);
        ConvertIntToDecimalStringN(gStringVar1, ce->round + 1, STR_CONV_MODE_LEFT_ALIGN, 1);
        StringCopy(gStringVar2, ce->p[CE_PLAYER].nickname);
        ShowMessage(COMPOUND_STRING("Rodada {STR_VAR_1}! Escolha o movimento\ne a intenção de {STR_VAR_2}."));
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
        if (JOY_NEW(DPAD_LEFT | DPAD_RIGHT | DPAD_UP | DPAD_DOWN))
        {
            u8 c = sScreen->moveCursor;
            if (JOY_NEW(DPAD_LEFT | DPAD_RIGHT))
                c ^= 1;
            else
                c ^= 2;
            if (ce->p[CE_PLAYER].moves[c] != MOVE_NONE)
            {
                PlaySE(SE_SELECT);
                sScreen->moveCursor = c;
                DrawMoveMenu();
            }
        }
        else if (JOY_NEW(A_BUTTON))
        {
            PlaySE(SE_SELECT);
            // default cursor on the strongest valid intent
            sScreen->intentCursor = CE_INTENT_APRESENTAR;
            if (CE_CheckIntent(ce, CE_PLAYER, sScreen->moveCursor, CE_INTENT_FINALIZAR) == CE_REASON_OK)
                sScreen->intentCursor = CE_INTENT_FINALIZAR;
            DrawIntentMenu();
            sScreen->state = ST_CHOOSE_INTENT;
        }
        break;
    case ST_CHOOSE_INTENT:
        if (JOY_NEW(DPAD_LEFT | DPAD_RIGHT | DPAD_UP | DPAD_DOWN))
        {
            s8 c = sScreen->intentCursor;
            if (JOY_NEW(DPAD_LEFT)) c -= 1;
            if (JOY_NEW(DPAD_RIGHT)) c += 1;
            if (JOY_NEW(DPAD_UP)) c -= 2;
            if (JOY_NEW(DPAD_DOWN)) c += 2;
            if (c >= 0 && c < CE_INTENT_COUNT)
            {
                PlaySE(SE_SELECT);
                sScreen->intentCursor = c;
                DrawIntentMenu();
            }
        }
        else if (JOY_NEW(B_BUTTON))
        {
            PlaySE(SE_SELECT);
            DrawMoveMenu();
            sScreen->state = ST_CHOOSE_MOVE;
        }
        else if (JOY_NEW(A_BUTTON))
        {
            if (CE_CheckIntent(ce, CE_PLAYER, sScreen->moveCursor, sScreen->intentCursor) != CE_REASON_OK)
            {
                PlaySE(SE_FAILURE);
                break;
            }
            PlaySE(SE_SELECT);
            ce->p[CE_PLAYER].moveSlot = sScreen->moveCursor;
            ce->p[CE_PLAYER].intent = sScreen->intentCursor;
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
                DrawHeader();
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
            DrawHeader();
            DrawCards();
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
            BeginNormalPaletteFade(PALETTES_ALL, 0, 0, 16, RGB_BLACK);
            sScreen->state = ST_FADE_OUT;
        }
        break;
    case ST_FADE_OUT:
        if (!gPaletteFade.active)
        {
            HidePerformer();
            for (i = 0; i < CE_PARTICIPANTS; i++)
                if (sScreen->iconSpriteIds[i] != SPRITE_NONE)
                    FreeAndDestroyMonIconSprite(&gSprites[sScreen->iconSpriteIds[i]]);
            FreeMonIconPalettes();
            FreeAllWindowBuffers();
            Free(GetBgTilemapBuffer(0));
            TRY_FREE_AND_SET_NULL(gContestEngine);
            TRY_FREE_AND_SET_NULL(sScreen);
            DestroyTask(taskId);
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
    SetBgTilemapBuffer(0, AllocZeroed(BG_SCREEN_SIZE));
    ResetAllBgsCoordinates();
    ScanlineEffect_Stop();
    ResetTasks();
    ResetSpriteData();
    ResetPaletteFade();
    FreeAllSpritePalettes();
    DmaClearLarge16(3, (void *)VRAM, VRAM_SIZE, 0x1000);

    LoadBgTiles(3, sStageGfx, sizeof(sStageGfx), 0);
    LoadBgTilemap(3, sStageTilemap, sizeof(sStageTilemap), 0);
    LoadPalette(sStagePal, BG_PLTT_ID(0), PLTT_SIZE_4BPP);
    LoadPalette(sStagePal, BG_PLTT_ID(1), PLTT_SIZE_4BPP);
    InitWindows(sWindowTemplates);
    DeactivateAllTextPrinters();
    LoadUserWindowBorderGfx(WIN_MSG, FRAME_TILE, BG_PLTT_ID(FRAME_PAL));
    LoadPalette(GetOverworldTextboxPalettePtr(), BG_PLTT_ID(TEXT_PAL), PLTT_SIZE_4BPP);
    for (i = 0; i < WIN_COUNT; i++)
        FillWindowPixelBuffer(i, PIXEL_FILL(0));
    for (i = WIN_HEADER; i <= WIN_CARD3; i++)
        PutWindowTilemap(i);
    CopyBgTilemapBufferToVram(0);

    LoadMonIconPalettes();
    for (i = 0; i < CE_PARTICIPANTS; i++)
    {
        struct CEParticipant *p = &gContestEngine->p[i];
        sScreen->iconSpriteIds[i] = CreateMonIcon(p->species, SpriteCB_MonIcon, 151, 28 + i * 24, 0, p->personality);
    }
    sScreen->picSpriteId = SPRITE_NONE;

    gTextFlags.canABSpeedUpPrint = TRUE;
    SetGpuReg(REG_OFFSET_DISPCNT, DISPCNT_MODE_0 | DISPCNT_OBJ_ON | DISPCNT_OBJ_1D_MAP);
    ShowBg(0);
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

// special StartContestEngineDemo: VAR_0x8004 = category. VAR_RESULT = TRUE if the player won.
void StartContestEngineDemo(void)
{
    gContestEngine = AllocZeroed(sizeof(*gContestEngine));
    sScreen = AllocZeroed(sizeof(*sScreen));
    sScreen->state = ST_FADE_IN;
    SetupContest(gSpecialVar_0x8004 % CONTEST_CATEGORIES_COUNT);
    gMain.savedCallback = CB2_ReturnToFieldContinueScriptPlayMapMusic;
    BeginNormalPaletteFade(PALETTES_ALL, 0, 0, 16, RGB_BLACK);
    CreateTask(Task_StartContestEngine, 10);
}
