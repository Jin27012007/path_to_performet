// Path to Performer: New Game opening.
// A TV on a dark background shows a performer on stage while a news ticker
// scrolls along the bottom of the screen and a narration is typed below.
// Then the season's registration form is filled in on the same screen:
// field 1 is the gender (Ele / Ela), field 2 the name (naming screen).
// After that the game starts (CB2_NewGame), in the boat cabin.
#include "global.h"
#include "bg.h"
#include "decompress.h"
#include "gpu_regs.h"
#include "intro_tv.h"
#include "main.h"
#include "main_menu.h"
#include "naming_screen.h"
#include "overworld.h"
#include "random.h"
#include "menu.h"
#include "palette.h"
#include "scanline_effect.h"
#include "sound.h"
#include "sprite.h"
#include "task.h"
#include "text.h"
#include "window.h"
#include "constants/rgb.h"
#include "constants/songs.h"

// TV screen and its ticker band, in screen pixels (see dev_scripts/intro_tv)
#define TV_X0       41
#define TV_X1       199
#define TICKER_Y0   81
#define TICKER_Y1   93

#define PAL_TEXT    14

enum {
    WIN_TICKER,
    WIN_NARRATION,
};

static const u32 sIntroTvGfx[] = INCGFX_U32("graphics/intro_tv/intro_tv.png", ".4bpp.smol");
static const u32 sIntroTvTilemap[] = INCGFX_U32("graphics/intro_tv/intro_tv.bin", ".smolTM");
static const u16 sIntroTvPal[] = INCGFX_U16("graphics/intro_tv/intro_tv.pal", ".gbapal");

static const u16 sTextPal[16] = {
    [0] = RGB(0, 0, 0),
    [1] = RGB(31, 31, 31),   // white
    [2] = RGB(3, 3, 9),      // shadow
    [3] = RGB(31, 26, 8),    // gold
    [4] = RGB(9, 9, 18),     // gold shadow
};

static const u8 sColor_Narration[] = {TEXT_COLOR_TRANSPARENT, 1, 2};
static const u8 sColor_Ticker[] = {TEXT_COLOR_TRANSPARENT, 3, 4};

static const struct BgTemplate sBgTemplates[] = {
    { .bg = 0, .charBaseIndex = 0, .mapBaseIndex = 31, .screenSize = 0, .paletteMode = 0, .priority = 3, .baseTile = 0 },
    { .bg = 1, .charBaseIndex = 2, .mapBaseIndex = 30, .screenSize = 0, .paletteMode = 0, .priority = 1, .baseTile = 0 },
    { .bg = 2, .charBaseIndex = 2, .mapBaseIndex = 29, .screenSize = 0, .paletteMode = 0, .priority = 0, .baseTile = 0 },
};

static const struct WindowTemplate sWindowTemplates[] = {
    [WIN_TICKER] = {
        .bg = 1, .tilemapLeft = 0, .tilemapTop = 10, .width = 32, .height = 2,
        .paletteNum = PAL_TEXT, .baseBlock = 1,
    },
    [WIN_NARRATION] = {
        .bg = 2, .tilemapLeft = 1, .tilemapTop = 15, .width = 28, .height = 5,
        .paletteNum = PAL_TEXT, .baseBlock = 1 + 32 * 2,
    },
    DUMMY_WIN_TEMPLATE
};

static const u8 sText_Ticker[] = _("AO VIVO · CONCURSOS POKÉMON · LILYCOVE, HOENN · ");

static const u8 sText_Line1[] = _("Em todo o mundo, Pokémon e seus\nCoordenadores sobem ao palco.");
static const u8 sText_Line2[] = _("Graça, força, fofura, esperteza e\nbeleza… tudo conta diante dos jurados.");
static const u8 sText_Line3[] = _("Nesta temporada, todos os olhares\nestão voltados para Lilycove.");
static const u8 sText_Line4[] = _("E o seu caminho até o palco\ncomeça agora.");

static const u8 *const sNarration[] = {
    sText_Line1,
    sText_Line2,
    sText_Line3,
    sText_Line4,
};

static const u8 sText_Form1[] = _("{COLOR 3}{SHADOW 4}REGISTRO DE PARTICIPANTE\nTEMPORADA MUNDIAL DE CONCURSOS");
static const u8 sText_Form2[] = _("Preencha os campos para concluir\nsua inscrição na temporada.");
static const u8 sText_Form3[] = _("CAMPO 1 - APRESENTAÇÃO\nComo você se apresenta?");
static const u8 sText_Form4[] = _("CAMPO 2 - NOME\nDigite o nome do participante.");
static const u8 sText_Cursor[] = _("▶");
static const u8 sText_He[] = _("Ele");
static const u8 sText_She[] = _("Ela");

// the gender choice, on the second line of the form, after the question
#define CHOICE_Y    20
static const u8 sChoiceX[] = {150, 188};

#define tState      data[0]
#define tLine       data[1]
#define tTimer      data[2]
#define tScroll     data[3]
#define tChoice     data[4]

static void Task_IntroTv(u8 taskId);

static void VBlankCB_IntroTv(void)
{
    LoadOam();
    ProcessSpriteCopyRequests();
    TransferPlttBuffer();
}

static void CB2_IntroTv(void)
{
    RunTasks();
    RunTextPrinters();
    AnimateSprites();
    BuildOamBuffer();
    UpdatePaletteFade();
}

void CB2_InitIntroTv(void)
{
    switch (gMain.state)
    {
    default:
    case 0:
        SetVBlankCallback(NULL);
        SetGpuReg(REG_OFFSET_DISPCNT, 0);
        SetGpuReg(REG_OFFSET_BLDCNT, 0);
        SetGpuReg(REG_OFFSET_BLDALPHA, 0);
        SetGpuReg(REG_OFFSET_BLDY, 0);
        DmaFill16(3, 0, (void *)VRAM, VRAM_SIZE);
        DmaFill32(3, 0, (void *)OAM, OAM_SIZE);
        DmaFill16(3, 0, (void *)PLTT, PLTT_SIZE);
        ScanlineEffect_Stop();
        ResetTasks();
        ResetSpriteData();
        FreeAllSpritePalettes();
        ResetPaletteFade();
        gMain.state++;
        break;
    case 1:
        ResetBgsAndClearDma3BusyFlags(0);
        InitBgsFromTemplates(0, sBgTemplates, ARRAY_COUNT(sBgTemplates));
        ChangeBgX(0, 0, BG_COORD_SET);
        ChangeBgY(0, 0, BG_COORD_SET);
        ChangeBgX(1, 0, BG_COORD_SET);
        ChangeBgY(1, 0, BG_COORD_SET);
        ChangeBgX(2, 0, BG_COORD_SET);
        ChangeBgY(2, 0, BG_COORD_SET);
        InitWindows(sWindowTemplates);
        DeactivateAllTextPrinters();
        gMain.state++;
        break;
    case 2:
        DecompressDataWithHeaderVram(sIntroTvGfx, (void *)BG_CHAR_ADDR(0));
        DecompressDataWithHeaderVram(sIntroTvTilemap, (void *)BG_SCREEN_ADDR(31));
        LoadPalette(sIntroTvPal, BG_PLTT_ID(0), 12 * PLTT_SIZE_4BPP);
        LoadPalette(sTextPal, BG_PLTT_ID(PAL_TEXT), PLTT_SIZE_4BPP);
        gMain.state++;
        break;
    case 3:
        FillWindowPixelBuffer(WIN_TICKER, PIXEL_FILL(0));
        AddTextPrinterParameterized4(WIN_TICKER, FONT_SMALL, 0, 0, 0, 0, sColor_Ticker, TEXT_SKIP_DRAW, sText_Ticker);
        PutWindowTilemap(WIN_TICKER);
        CopyWindowToVram(WIN_TICKER, COPYWIN_FULL);
        FillWindowPixelBuffer(WIN_NARRATION, PIXEL_FILL(0));
        PutWindowTilemap(WIN_NARRATION);
        CopyWindowToVram(WIN_NARRATION, COPYWIN_FULL);
        gMain.state++;
        break;
    case 4:
        // Ticker only inside the TV screen; everything else outside it.
        SetGpuReg(REG_OFFSET_WIN0H, WIN_RANGE(TV_X0, TV_X1));
        SetGpuReg(REG_OFFSET_WIN0V, WIN_RANGE(TICKER_Y0, TICKER_Y1));
        SetGpuReg(REG_OFFSET_WININ, WININ_WIN0_BG0 | WININ_WIN0_BG1 | WININ_WIN0_BG2 | WININ_WIN0_OBJ);
        SetGpuReg(REG_OFFSET_WINOUT, WINOUT_WIN01_BG0 | WINOUT_WIN01_BG2 | WINOUT_WIN01_OBJ);
        ShowBg(0);
        ShowBg(1);
        ShowBg(2);
        SetGpuReg(REG_OFFSET_DISPCNT, DISPCNT_MODE_0 | DISPCNT_OBJ_1D_MAP | DISPCNT_OBJ_ON
                                    | DISPCNT_BG0_ON | DISPCNT_BG1_ON | DISPCNT_BG2_ON | DISPCNT_WIN0_ON);
        BeginNormalPaletteFade(PALETTES_ALL, 0, 16, 0, RGB_BLACK);
        SetVBlankCallback(VBlankCB_IntroTv);
        EnableInterrupts(INTR_FLAG_VBLANK);
        PlayBGM(MUS_CONTEST_LOBBY);
        CreateTask(Task_IntroTv, 0);
        SetMainCallback2(CB2_IntroTv);
        break;
    }
}

enum {
    STATE_FADE_IN,
    STATE_PRINT,
    STATE_WAIT_PRINT,
    STATE_HOLD,
    STATE_FORM_1,
    STATE_FORM_2,
    STATE_FORM_GENDER,
    STATE_FORM_CHOOSE,
    STATE_FORM_NAME,
    STATE_WAIT_A,
    STATE_FADE_OUT,
    STATE_EXIT,
};

static void PrintForm(s16 *data, const u8 *str, s16 next)
{
    FillWindowPixelBuffer(WIN_NARRATION, PIXEL_FILL(0));
    CopyWindowToVram(WIN_NARRATION, COPYWIN_GFX);
    AddTextPrinterParameterized4(WIN_NARRATION, FONT_NORMAL, 0, 3, 0, 1, sColor_Narration, 1, str);
    tLine = next;            // state to go to once A is pressed
    tState = STATE_WAIT_A;
}

static void DrawGenderChoice(s16 *data)
{
    u32 i;

    FillWindowPixelRect(WIN_NARRATION, PIXEL_FILL(0), sChoiceX[0] - 2, CHOICE_Y, 224 - sChoiceX[0] + 2, 16);
    for (i = 0; i < ARRAY_COUNT(sChoiceX); i++)
    {
        if (i == tChoice)
            AddTextPrinterParameterized4(WIN_NARRATION, FONT_NORMAL, sChoiceX[i], CHOICE_Y, 0, 0, sColor_Ticker, TEXT_SKIP_DRAW, sText_Cursor);
        AddTextPrinterParameterized4(WIN_NARRATION, FONT_NORMAL, sChoiceX[i] + 8, CHOICE_Y, 0, 0,
                                     i == tChoice ? sColor_Ticker : sColor_Narration, TEXT_SKIP_DRAW, i == 0 ? sText_He : sText_She);
    }
    CopyWindowToVram(WIN_NARRATION, COPYWIN_GFX);
}

static void CB2_IntroTv_AfterNaming(void)
{
    if (gSaveBlock2Ptr->playerName[0] == EOS)
        NewGame_SetRandomDefaultPlayerName();
    gMain.state = 0;
    SetMainCallback2(CB2_NewGame);
}

static void Task_IntroTv(u8 taskId)
{
    s16 *data = gTasks[taskId].data;

    // the ticker scrolls right-to-left all the time
    if (++tScroll % 2 == 0)
        ChangeBgX(1, 1 << 8, BG_COORD_ADD);

    // A / START during the narration skips to the form
    if (tState >= STATE_PRINT && tState <= STATE_HOLD && JOY_NEW(A_BUTTON | START_BUTTON))
    {
        DeactivateAllTextPrinters();
        tState = STATE_FORM_1;
        return;
    }

    switch (tState)
    {
    case STATE_FADE_IN:
        if (!gPaletteFade.active && ++tTimer > 30)
            tState = STATE_PRINT;
        break;
    case STATE_PRINT:
        FillWindowPixelBuffer(WIN_NARRATION, PIXEL_FILL(0));
        CopyWindowToVram(WIN_NARRATION, COPYWIN_GFX);
        AddTextPrinterParameterized4(WIN_NARRATION, FONT_NORMAL, 0, 3, 0, 1, sColor_Narration, 2, sNarration[tLine]);
        tState = STATE_WAIT_PRINT;
        break;
    case STATE_WAIT_PRINT:
        if (!IsTextPrinterActiveOnWindow(WIN_NARRATION))
        {
            tTimer = 0;
            tState = STATE_HOLD;
        }
        break;
    case STATE_HOLD:
        if (++tTimer > 110)
        {
            if (++tLine < (s16)ARRAY_COUNT(sNarration))
                tState = STATE_PRINT;
            else
                tState = STATE_FORM_1;
        }
        break;
    case STATE_FORM_1:
        PlaySE(SE_SELECT);
        PrintForm(data, sText_Form1, STATE_FORM_2);
        break;
    case STATE_FORM_2:
        PrintForm(data, sText_Form2, STATE_FORM_GENDER);
        break;
    case STATE_FORM_GENDER:
        PrintForm(data, sText_Form3, STATE_FORM_CHOOSE);
        tState = STATE_FORM_CHOOSE;   // no A needed: the choice appears right after the question
        tChoice = (gSaveBlock2Ptr->playerGender == FEMALE);
        tTimer = 0;
        break;
    case STATE_FORM_CHOOSE:
        if (IsTextPrinterActiveOnWindow(WIN_NARRATION))
            break;
        if (tTimer == 0)
        {
            tTimer = 1;
            DrawGenderChoice(data);
        }
        else if (JOY_NEW(DPAD_LEFT | DPAD_RIGHT | DPAD_UP | DPAD_DOWN))
        {
            PlaySE(SE_SELECT);
            tChoice ^= 1;
            DrawGenderChoice(data);
        }
        else if (JOY_NEW(A_BUTTON))
        {
            u8 gender = tChoice ? FEMALE : MALE;

            PlaySE(SE_SELECT);
            if (gSaveBlock2Ptr->playerGender != gender)
            {
                gSaveBlock2Ptr->playerGender = gender;
                NewGame_SetRandomDefaultPlayerName();
            }
            tState = STATE_FORM_NAME;
        }
        break;
    case STATE_FORM_NAME:
        PrintForm(data, sText_Form4, STATE_FADE_OUT);
        break;
    case STATE_WAIT_A:
        if (!IsTextPrinterActiveOnWindow(WIN_NARRATION) && JOY_NEW(A_BUTTON | B_BUTTON))
        {
            PlaySE(SE_SELECT);
            tState = tLine;
        }
        break;
    case STATE_FADE_OUT:
        BeginNormalPaletteFade(PALETTES_ALL, 0, 0, 16, RGB_BLACK);
        FadeOutBGM(4);
        tState = STATE_EXIT;
        break;
    case STATE_EXIT:
        if (!gPaletteFade.active)
        {
            DeactivateAllTextPrinters();
            FreeAllWindowBuffers();
            SetGpuReg(REG_OFFSET_DISPCNT, 0);
            SetGpuReg(REG_OFFSET_WIN0H, 0);
            SetGpuReg(REG_OFFSET_WIN0V, 0);
            SetGpuReg(REG_OFFSET_WININ, 0);
            SetGpuReg(REG_OFFSET_WINOUT, 0);
            SetVBlankCallback(NULL);
            DestroyTask(taskId);
            DoNamingScreen(NAMING_SCREEN_PLAYER, gSaveBlock2Ptr->playerName, gSaveBlock2Ptr->playerGender, 0, 0, CB2_IntroTv_AfterNaming);
        }
        break;
    }
}
