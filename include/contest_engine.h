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

// where the performer stands, relative to the original Contest (the move animations follow it)
#define CE_PERFORMER_DX (-20)
#define CE_PERFORMER_DY 0
// the back pictures end in a cut: their bottom edge stays exactly on the top of the message box
#define CE_PERFORMER_Y  (120 - MON_PIC_HEIGHT / 2)

// What an action does, decided by the move itself (there is no intent to choose):
// a move that continues the active sequence scores a combo, a move that can start one opens it.
enum CEAction
{
    CE_ACT_APPEAL,
    CE_ACT_START,
    CE_ACT_COMBO,
    CE_ACT_COUNT
};

// Layers unlocked by the Contest rank, so the first Contests stay simple
enum
{
    CE_FEAT_NERVES      = 1 << 0,   // Super: interference makes rivals nervous (slips)
    CE_FEAT_TEMPERAMENT = 1 << 1,   // Super: each judge has a temperament
    CE_FEAT_CONDITIONS  = 1 << 2,   // Hyper: moves cause negative conditions
    CE_FEAT_SPECIALTY   = 1 << 3,   // Master: each judge has a specialty
};

// Why a judge reacted, so the screen can say what they thought
enum
{
    CE_JR_NONE,
    CE_JR_FAV_CAT,
    CE_JR_THEME,
    CE_JR_COMBO,
    CE_JR_ORIGINAL,
    CE_JR_STRONG,
    CE_JR_IMPACT,
    CE_JR_BAD_CAT,
    CE_JR_REPEATED,
    CE_JR_RUDE,
    CE_JR_WEAK,
    CE_JR_SLIP,
    CE_JR_BROKE,
    CE_JR_COUNT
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

// The stage keeps what weather, terrain and hazard moves leave behind
enum { CE_WEATHER_NONE, CE_WEATHER_RAIN, CE_WEATHER_SUN, CE_WEATHER_SAND, CE_WEATHER_HAIL, CE_WEATHER_COUNT };
// terrains use the battle values (B_TERRAIN_*), so the animations can read them
enum { CE_HAZARD_ROCKS, CE_HAZARD_SPIKES, CE_HAZARD_TOXIC, CE_HAZARD_WEB, CE_HAZARD_COUNT };
#define CE_STAGE_ACTIONS 12     // a weather or terrain lasts 3 rounds (guide: campos duram 3 rodadas)

struct CEHazard
{
    u8 owner;
    u8 layers;
    u8 pending;     // rivals that still have to perform over it (each one is hit once)
};

struct CEStage
{
    u8 weather;
    u8 weatherLeft;
    u8 terrain;
    u8 terrainLeft;
    bool8 surge;                // the terrain came from a Surge ability (its extra effect is on)
    u8 surgeUsed;               // participants that already used their first move of the terrain's type
    u8 weatherOwner;            // who set them (0xFF = an ability or nobody), for the items that extend them
    u8 terrainOwner;
    bool8 weatherExtended;      // an item made them last one more round (and its holder pays the upkeep)
    bool8 terrainExtended;
    struct CEHazard hazard[CE_HAZARD_COUNT];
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

    // Ability (its Contest effect only; the battle effect is untouched)
    u16 ability;
    u16 abCopied;                       // Trace / Power of Alchemy: ability borrowed for a while
    u8 abCopyRounds;
    u8 abSuppressed;                    // rounds left without ability (Mummy)
    bool8 abUsedContest;                // the once-per-Contest effect is spent
    u8 abUsedRound;                     // once-per-round effects spent this round (bit per family)
    s8 abNextPA;                        // PA (x1) owed to the next action (Anger Point, Defiant...)
    s8 abInitNext;                      // initiative (ability effects) for the next round
    u8 abCounter;                       // Speed Boost stacks, Flash Fire charges, boosts used...
    u8 abTimer;                         // Disguise / Ice Face / Perish Body countdown
    u8 abAffinity;                      // type the ability makes the Pokemon count as (0xFF = own types)
    u8 abDisabledMove;                  // Cursed Body: slot that cannot be used next round (0xFF = none)
    bool8 abLocked;                     // Gorilla Tactics: the next round repeats the move
    u8 abImposterFeat[CONTEST_CATEGORIES_COUNT];    // Imposter: own profile, restored later
    u8 roundHitBy;                      // participants that interfered with this one this round
    bool8 boosted;                      // acted with a priority bonus this round
    bool8 abShadowed;                   // caught by a Shadow Tag: no initiative bonus next round
    u8 abSnack;                         // "lanche" of the item abilities: 0 none, 1 ready, 2 eaten

    // Held item (its Contest effect only)
    u16 item;
    u16 itUsed;                         // IT_USED_*: consumed, once-per-Contest effects spent
    u8 itRound;                         // IT_ROUND_*: once-per-round effects of this round
    u8 itCount;                         // what a limited item already gave (Leftovers, Soothe Bell, Rocky Helmet)
    s8 itNextPA;                        // PA (x1) stored for the next eligible move (Cell Battery, Weakness Policy...)
    u8 itNextType;                      // type that move must have (NUMBER_OF_MON_TYPES = any)
    s8 itInitNext;                      // initiative for the next round
    u8 itChoice;                        // Choice items: category locked by the first move, +1 (0 = none yet)
    u8 itRepeat;                        // Metronome: consecutive uses of the same move
    u8 itBuffer;                        // Eviolite: Estabilidade still covered
    u8 itEjectAfter;                    // Eject Button: performs after this rival next round, +1 (0 = none)
    bool8 itBlockCond;                  // Red Card: the condition of the current action does not stick
    bool8 itQuickLast;                  // Quick Claw fired last round
    bool8 itSlipRound;                  // slipped this round (Soothe Bell)
    u8 itSure;                          // pinch Berries: the next action cannot slip / lose the thread

    // choices of the current round (sealed until everybody has chosen)
    u8 moveSlot;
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
    u8 action;              // CE_ACT_*
    u8 paBase;
    s16 efficiency;         // total efficiency modifier, 1% = 100
    s32 paMove;             // PA of the move itself after efficiency, 1 PA = 100
    s32 repeatPenalty;      // PA lost for repeating the previous move
    bool8 slip;             // nervousness made the execution slip
    s32 paGained;           // 1 PA = 100
    s32 comboBonus;
    s32 audienceBonus;
    u8 comboEvent;          // CE_COMBO_EVENT_*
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
    u8 judgeReason[CE_JUDGES];  // CE_JR_*
    bool8 repeated;
    // stage
    u8 setWeather;          // CE_WEATHER_* set by this move (NONE = untouched)
    u8 setTerrain;          // B_TERRAIN_* set by this move
    u8 setHazard;           // CE_HAZARD_* laid by this move, CE_HAZARD_COUNT = none
    u8 hazardHits;          // hazards that hit the actor before it performed (bit per CE_HAZARD_*)
    u8 hazardAbsorbed;      // a Poison-type performer cleared the Toxic Spikes
    s32 hazardLoss;         // PA lost to the floating rocks
    s16 weatherMove;        // efficiency change from the weather on this move, 1% = 100
    s16 weatherMon;         // ... and on this Pokemon
    s16 terrainMove;        // ... from the terrain on this move
    bool8 weatherEnded;
    bool8 terrainEnded;
    bool8 hazardsCleared;
    bool8 mistyBlocked;     // Misty Terrain stopped a condition
    bool8 comboIntact;      // the combo it continued had not been touched by interference
    bool8 slipAvoided;
    bool8 floated;          // Levitate kept it above the hazards
    bool8 balloonPopped;    // its Air Balloon floated over a hazard and popped
    // abilities that showed up in this action, in order
    s32 abilityPA;
    s32 itemPA;
    u8 abEventCount;
    // abilities and items that showed up (for an item: ability = the item, arg = CE_ITL_* | rival << 8)
    struct CEAbEvent { u8 who; u8 kind; u16 ability; u16 arg; } abEvents[8];
};

enum
{
    CE_COMBO_EVENT_NONE,
    CE_COMBO_EVENT_PREPARED,
    CE_COMBO_EVENT_FINISHED,
    CE_COMBO_EVENT_ABANDONED,
    CE_COMBO_EVENT_LOST_THREAD,     // Desorientacao made the continuation fail
};

struct ContestEngine
{
    u8 category;
    u8 rank;                        // CONTEST_RANK_*
    u8 features;                    // CE_FEAT_*
    u8 round;                       // 0-based
    u8 audience;                    // 0..5 (Emerald's excitement meter, preserved)
    u8 order[CE_PARTICIPANTS];      // execution order of the current round
    u8 tieBreak[CE_PARTICIPANTS];   // fixed per Contest
    u8 nextActor;                   // index into order[]
    u16 usedMoves[CE_ROUNDS * CE_PARTICIPANTS]; // moves already shown in this Contest (originality)
    u8 usedCount;
    struct CEStage stage;
    u8 lastCategoryMask;            // categories shown in the current round (Power Spot)
    bool8 comboThisRound;           // a rival finished a combo this round (Stakeout)
    u8 startEventCount;             // abilities that acted at the start of the Contest, for the screen
    struct CEAbEvent startEvents[CE_PARTICIPANTS * 3];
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

void CE_Init(struct ContestEngine *ce, u8 category, u8 rank, u32 seed);
u8 CE_GetPABase(u16 move);
u8 CE_GetInterference(u16 move);
u8 CE_GetMoveCategory(u16 move);
const struct CEMoveCondition *CE_GetMoveCondition(u16 move);
u8 CE_GetAction(const struct ContestEngine *ce, u8 who, u16 move);
u8 CE_GetComboKey(u16 move);
bool8 CE_MoveContinuesCombo(const struct ContestEngine *ce, u8 who, u16 move);
void CE_ChooseForAI(struct ContestEngine *ce, u8 who);
void CE_StartRound(struct ContestEngine *ce);
bool8 CE_ResolveNext(struct ContestEngine *ce, struct CEActionReport *report);
void CE_EndRound(struct ContestEngine *ce);
void CE_Finish(struct ContestEngine *ce);
u8 CE_GetConfidence(const struct ContestEngine *ce, u8 who);
u8 CE_GetNatureSides(const struct ContestEngine *ce, u8 who, u16 move);
s32 CE_GetNatureModifier(const struct ContestEngine *ce, u8 who, u16 move);
u8 CE_GetNatureFavored(u8 nature);
u8 CE_GetNatureHindered(u8 nature);

// ability event kinds (what the screen says)
enum
{
    CE_ABEV_PLAIN,      // "<Ability> de <nome>!"
    CE_ABEV_BLOCK,      // the interference was blocked
    CE_ABEV_DODGE,      // the interference missed
    CE_ABEV_REFLECT,    // the interference came back
    CE_ABEV_IMMUNE,     // a condition did not stick
    CE_ABEV_WEATHER,    // arg = CE_WEATHER_*
    CE_ABEV_TERRAIN,    // arg = B_TERRAIN_*
    CE_ABEV_NERVOUS,    // Intimidate
    CE_ABEV_COPY,       // arg = copied ability
    CE_ABEV_IMITATE,    // arg = participant imitated
    CE_ABEV_FOREWARN,   // arg = move revealed
    CE_ABEV_SLOW,       // Slow Start
    CE_ABEV_CURE,       // a condition was healed
    CE_ABEV_REDIRECT,   // drew the interference to itself
    CE_ABEV_STEADY,     // a slip was avoided
    CE_ABEV_REPEAT,     // Dancer
    CE_ABEV_RETALIATE,  // arg = the rival that got it back
    CE_ABEV_FLOAT,      // Levitate over a hazard
    CE_ABEV_ILLUSION,   // the illusion took the hit
    CE_ABEV_SNACK,      // the "lanche" of the item abilities
    CE_ABEV_LAUGH,      // Klutz
    CE_ABEV_SOFTEN,     // Tinted Lens: the audience did not cool down
    CE_ABEV_ITEM,       // a held item acted: ability = item, arg = CE_ITL_* | rival << 8
};

u16 CE_Rand(struct ContestEngine *ce, u16 n);
bool8 CE_Roll(struct ContestEngine *ce, s32 percentTimes100);
bool8 CE_IsOfType(u16 species, u8 type);
void CE_BeginContest(struct ContestEngine *ce);
u16 CE_GetAbility(const struct ContestEngine *ce, u8 who);
void CE_SetWeather(struct ContestEngine *ce, u8 weather, u8 actions);
void CE_SetTerrain(struct ContestEngine *ce, u8 terrain, u8 actions);
bool8 CE_IsMoveSelectable(const struct ContestEngine *ce, u8 who, u8 slot);
const u8 *CE_GetAbilityName(u16 ability);

u8 CE_GetMoveWeather(u16 move);
u8 CE_GetMoveTerrain(u16 move);
u8 CE_GetMoveHazard(u16 move);
s32 CE_GetStageModifier(const struct ContestEngine *ce, u8 who, u16 move, s16 *weatherMove, s16 *weatherMon, s16 *terrainMove);
u32 CE_GetAnimWeather(void);
u8 CE_GetAnimTerrain(void);

void StartContestEngine(void);
void CE_RestoreStageAfterMoveAnim(void);

#endif // GUARD_CONTEST_ENGINE_H
