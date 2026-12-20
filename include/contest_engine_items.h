#ifndef GUARD_CONTEST_ENGINE_ITEMS_H
#define GUARD_CONTEST_ENGINE_ITEMS_H

// Contest Held Items (guia master v14, "Catálogo de Held Items").
// The item never replaces the chosen move: it changes how a real move is staged. Its Contest effects
// are resolved by trigger, like the abilities, and are called only by src/contest_engine.c.
// Global limits: items give at most +2 PA per action; consumables act once per Contest;
// species items work only for their official users; Klutz ignores the item; stage effects last
// at most 4 rounds; items never create a combo (finishing bonuses need a chain the engine registered).

struct CEHit;

// the item's message on the screen: "<Item> de <nome>!" and a short line (CE_ITL_*)
enum
{
    CE_ITL_NONE,
    CE_ITL_PA,          // "Brilhou mais!"
    CE_ITL_FOCO,        // "Recuperou o foco!"
    CE_ITL_ESTAB,       // "Ficou mais firme!"
    CE_ITL_CALM,        // "Acalmou-se!"
    CE_ITL_CURE,        // "Condição curada!"
    CE_ITL_FAST,        // "Saiu na frente!"
    CE_ITL_LAST,        // "Esperou a vez!"
    CE_ITL_POP,         // "O balão estourou!"
    CE_ITL_KEPT,        // "Manteve o combo!"
    CE_ITL_RETALIATE,   // "<rival> levou o troco!"
    CE_ITL_CHARGE,      // "Guardou energia!"
    CE_ITL_STAGE,       // "O cenário vai durar!"
    CE_ITL_TENSE,       // "<rival> ficou tenso!"
    CE_ITL_SOFTEN,      // "Amorteceu o golpe!"
    CE_ITL_CUT,         // "Cortou o efeito!"
    CE_ITL_FREE,        // "Ficou livre!"
    CE_ITL_EAT,         // "Comeu a fruta!"
    CE_ITL_REGROW,      // "A fruta brotou de novo!"
    CE_ITL_TIRED,       // "Cansou um pouco..."
    CE_ITL_HURT,        // "Perdeu a firmeza..."
    CE_ITL_RECOVER,     // "Retomou o ritmo!"
    CE_ITL_TASTE,       // "Adorou o sabor!"
    CE_ITL_HALVE,       // "O golpe perdeu força!"
    CE_ITL_SURE,        // "Ficou confiante!"
    CE_ITL_POWER,       // "Ganhou força!"
    CE_ITL_FORGIVE,     // "Repetiu sem perder PA!"
    CE_ITL_COUNT
};

u16 CE_GetItem(const struct ContestEngine *ce, u8 who);
u16 CEIt_ChooseRivalItem(const struct ContestEngine *ce, u8 who);

void CEIt_ContestStart(struct ContestEngine *ce);
void CEIt_RoundStart(struct ContestEngine *ce);
s32 CEIt_Initiative(struct ContestEngine *ce, u8 who);
void CEIt_OrderLast(struct ContestEngine *ce);
void CEIt_ActionStart(struct ContestEngine *ce, struct CEActionReport *r, u8 who);
s32 CEIt_SlipChance(const struct ContestEngine *ce, u8 who, u16 move, s32 chance);
s32 CEIt_ComboContinuation(const struct ContestEngine *ce, u8 who, s32 chance);
bool8 CEIt_ForgivesRepeat(struct ContestEngine *ce, struct CEActionReport *r, u8 who);
void CEIt_OnSlip(struct ContestEngine *ce, struct CEActionReport *r, u8 who);
s32 CEIt_Efficiency(const struct ContestEngine *ce, u8 who);
s32 CEIt_Appeal(struct ContestEngine *ce, struct CEActionReport *r, u8 who);
void CEIt_BeforeHit(struct ContestEngine *ce, struct CEActionReport *r, struct CEHit *hit);
s32 CEIt_AbsorbEstab(struct ContestEngine *ce, u8 who, s32 loss);
void CEIt_AfterHit(struct ContestEngine *ce, struct CEActionReport *r, struct CEHit *hit);
s32 CEIt_NervGain(struct ContestEngine *ce, struct CEActionReport *r, u8 target, u16 move, s32 nerv);
bool8 CEIt_BlocksCondition(const struct ContestEngine *ce, u8 target);
void CEIt_AfterCondition(struct ContestEngine *ce, struct CEActionReport *r);
void CEIt_AfterAction(struct ContestEngine *ce, struct CEActionReport *r, u8 who);
void CEIt_RoundEnd(struct ContestEngine *ce);
s32 CEIt_AIBonus(const struct ContestEngine *ce, u8 who, u16 move);

// the stage
bool8 CEIt_Floats(const struct ContestEngine *ce, u8 who);
bool8 CEIt_IgnoresHazard(struct ContestEngine *ce, struct CEActionReport *r, u8 who);
s32 CEIt_HazardFactor(const struct ContestEngine *ce, u8 who);
void CEIt_FilterStage(const struct ContestEngine *ce, u8 who, u16 move, s32 *weatherMove, s32 *weatherMon, s32 *terrainMove);
u8 CEIt_StageActions(struct ContestEngine *ce, struct CEActionReport *r, u8 who, bool8 isTerrain, u8 kind);
void CEIt_StageChanged(struct ContestEngine *ce, struct CEActionReport *r);

#endif // GUARD_CONTEST_ENGINE_ITEMS_H
