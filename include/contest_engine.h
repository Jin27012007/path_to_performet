#ifndef GUARD_CONTEST_ENGINE_H
#define GUARD_CONTEST_ENGINE_H

// Motor de Concursos (guia master v14).
// The engine is kept apart from the screen (src/contest_engine_ui.c) and from battle data:
// it only reads the Contest fields of each move and the Pokemon's Contest characteristics,
// and all of its state is temporary (discarded when the Contest ends).

#define CE_PARTICIPANTS 4
#define CE_ROUNDS       5
#define CE_JUDGES       3
#define CE_PLAYER       0

enum CEIntent
{
    CE_INTENT_APRESENTAR,   // plain appeal, no strategic intent
    CE_INTENT_PREPARAR,
    CE_INTENT_MANTER,
    CE_INTENT_ARRISCAR,
    CE_INTENT_FINALIZAR,
    CE_INTENT_COUNT
};

// Why an intent cannot be used with a move (shown to the player instead of failing silently)
enum CEIntentReason
{
    CE_REASON_OK,
    CE_REASON_NOT_STARTER,      // Preparar: the move does not start a sequence
    CE_REASON_NO_COMBO,         // Manter/Finalizar: no prepared sequence
    CE_REASON_NOT_CONTINUER,    // Manter/Finalizar: the move does not continue the sequence
    CE_REASON_MAX_STAGES,       // Manter: the sequence cannot be extended further
    CE_REASON_LAST_ROUND,       // Preparar/Manter: no action left to finish the sequence
};

enum CECondition
{
    CE_COND_NONE,
    CE_COND_HESITACAO,      // Paralysis  - Cool / Tough
    CE_COND_DESGASTE,       // Poison     - Beauty / Tough
    CE_COND_EXAUSTAO,       // Burn       - Tough / Beauty
    CE_COND_TORPOR,         // Sleep      - Cute / Smart
    CE_COND_RIGIDEZ,        // Freeze     - Beauty / Cool
    CE_COND_DESORIENTACAO,  // Confusion  - Smart / Cute
    CE_COND_COUNT
};

enum CETendency
{
    CE_TEND_NONE,
    CE_TEND_CORAGEM,
    CE_TEND_ESTABILIDADE,
    CE_TEND_EXPRESSIVIDADE,
    CE_TEND_CONCENTRACAO,
    CE_TEND_RITMO,
};

enum CETraining
{
    CE_TRAIN_CONTROLE,
    CE_TRAIN_EXPRESSIVIDADE,
    CE_TRAIN_TECNICA,
    CE_TRAIN_CORAGEM,
    CE_TRAIN_COUNT
};

enum CETemperament { CE_TEMP_CONSERVADOR, CE_TEMP_OUSADO, CE_TEMP_ARTISTICO, CE_TEMP_EXIGENTE, CE_TEMP_COUNT };
enum CESpecialty { CE_SPEC_TECNICA, CE_SPEC_ORIGINALIDADE, CE_SPEC_CONTINUIDADE, CE_SPEC_RISCO, CE_SPEC_COUNT };

struct CEMoveCondition
{
    u16 move;
    u8 condition;
    u8 chance;      // base chance, %
    u8 level;       // intensity 1..3, fixed by the move
    u8 duration;    // own actions of the target, 1..3
};

struct CEConditionState
{
    u8 level;
    u8 actionsLeft;
};

struct CECombo
{
    bool8 active;
    u8 key;             // combo starter id of the preparing move
    u8 stage;           // number of valid maintenances
    s8 integrity;       // starts at 2; interference lowers it
    u16 startMove;
};

struct CEParticipant
{
    u16 species;
    u32 personality;
    bool8 isShiny;
    u8 nickname[POKEMON_NAME_LENGTH + 1];
    u8 trainerName[PLAYER_NAME_LENGTH + 1];
    u16 moves[MAX_MON_MOVES];
    u8 feat[CONTEST_CATEGORIES_COUNT];  // Cool, Beauty, Cute, Smart, Tough (0-255)
    u8 nature;
    u8 training[CE_TRAIN_COUNT];        // 0-100
    u8 baseSpeed;

    s32 pa;                             // accumulated appeal points, 1 PA = 100
    u8 foco;                            // 0-100, starts at 100
    u8 estab;                           // 0-100, starts at 100
    u8 nerv;                            // 0-100, starts at 0 (high is bad)
    struct CEConditionState cond[CE_COND_COUNT];
    struct CECombo combo;
    s8 initNext;                        // initiative modifier for the next round
    bool8 shielded;                     // protected from interference until the round ends
    u16 lastMove;
    s16 judgeSum[CE_JUDGES];
    u8 actions;

    // choices of the current round (sealed until everybody has chosen)
    u8 moveSlot;
    u8 intent;
    s16 initiative;
    bool8 acted;
};

struct CEJudge
{
    u8 favCat;
    u8 badCat;
    u8 temperament;
    u8 specialty;
};

// What happened in one action, for the screen to explain it
struct CEActionReport
{
    u8 actor;
    u16 move;
    u8 intent;              // intent actually executed
    bool8 intentDropped;    // Manter/Finalizar became a plain appeal (combo lost before acting)
    u8 paBase;
    s16 efficiency;         // total efficiency modifier, 1% = 100
    bool8 riskSuccess;
    bool8 riskFail;
    bool8 slip;             // nervousness made the execution slip
    s32 paGained;           // 1 PA = 100
    s32 comboBonus;
    s32 audienceBonus;
    u8 comboEvent;          // CE_COMBO_EVENT_*
    u8 comboKeyName;        // unused for now
    u8 interfPoints;
    u8 hitMask;             // participants disturbed
    u8 blockedMask;         // participants that were protected
    u8 brokenMask;          // participants whose combo broke
    bool8 shieldUp;
    bool8 turnBoost;
    bool8 worsen;
    u8 condTarget;
    u8 condApplied;         // CE_COND_* or NONE
    u8 condLevel;
    bool8 condResisted;     // the move tried and the target resisted
    u8 condRecovered;       // condition the actor recovered from after acting
    s8 audienceDelta;
    bool8 audienceFull;
    s8 judgeReaction[CE_JUDGES];
    bool8 repeated;
};

enum
{
    CE_COMBO_EVENT_NONE,
    CE_COMBO_EVENT_PREPARED,
    CE_COMBO_EVENT_MAINTAINED,
    CE_COMBO_EVENT_FINISHED,
    CE_COMBO_EVENT_ABANDONED,
    CE_COMBO_EVENT_LOST_THREAD,     // Desorientacao made the continuation fail
};

struct ContestEngine
{
    u8 category;
    u8 round;                       // 0-based
    u8 audience;                    // 0..5 (Emerald's excitement meter, preserved)
    u8 order[CE_PARTICIPANTS];      // execution order of the current round
    u8 tieBreak[CE_PARTICIPANTS];   // fixed per Contest
    u8 nextActor;                   // index into order[]
    u16 usedMoves[CE_ROUNDS * CE_PARTICIPANTS]; // moves already shown in this Contest (originality)
    u8 usedCount;
    rng_value_t rng;
    struct CEParticipant p[CE_PARTICIPANTS];
    struct CEJudge judges[CE_JUDGES];
    // final results
    s16 finalPA[CE_PARTICIPANTS];
    s8 judgeAdjust[CE_PARTICIPANTS];
    s16 finalTotal[CE_PARTICIPANTS];
    u8 ranking[CE_PARTICIPANTS];
};

extern struct ContestEngine *gContestEngine;

void CE_Init(struct ContestEngine *ce, u8 category, u32 seed);
u8 CE_GetPABase(u16 move);
u8 CE_GetInterference(u16 move);
u8 CE_GetMoveCategory(u16 move);
const struct CEMoveCondition *CE_GetMoveCondition(u16 move);
u8 CE_CheckIntent(const struct ContestEngine *ce, u8 who, u8 moveSlot, u8 intent);
u8 CE_GetIntentTendency(u8 intent);
u8 CE_GetIntentTraining(u8 intent);
s16 CE_PreviewEfficiency(const struct ContestEngine *ce, u8 who, u8 moveSlot, u8 intent);
u8 CE_GetComboKey(u16 move);
bool8 CE_MoveContinuesCombo(const struct ContestEngine *ce, u8 who, u16 move);
void CE_ChooseForAI(struct ContestEngine *ce, u8 who);
void CE_StartRound(struct ContestEngine *ce);
bool8 CE_ResolveNext(struct ContestEngine *ce, struct CEActionReport *report);
void CE_EndRound(struct ContestEngine *ce);
void CE_Finish(struct ContestEngine *ce);
u8 CE_GetNatureFavored(u8 nature);
u8 CE_GetNatureHindered(u8 nature);

void StartContestEngine(void);

#endif // GUARD_CONTEST_ENGINE_H
