#ifndef GUARD_CONTEST_ENGINE_ABILITIES_H
#define GUARD_CONTEST_ENGINE_ABILITIES_H

// Contest Ability Hooks (guia master v14, "Habilidades no motor de Concursos").
// Each Ability has its Contest effect resolved at one or more triggers, in the guide's order:
// start of the Contest -> start of the round -> initiative -> execution -> interference/defence
// -> judges -> end of the round. These hooks are called only by src/contest_engine.c.

// one interference, while it is being resolved
struct CEHit
{
    u8 attacker;
    u8 target;
    u16 move;
    u8 points;
    s32 factor;         // % of the interference that lands
    bool8 blocked;
    bool8 reflect;      // Magic Bounce: the attacker receives it, at half strength
    bool8 noFocoLoss;
    bool8 noEstabLoss;
    bool8 keepCombo;    // Suction Cups / Sticky Hold
    u8 maxComboLoss;    // Battle Armor
    s32 focoFactor;     // % of the foco loss (Ice Scales, Liquid Ooze...)
    s32 estabFactor;    // % of the estabilidade loss (Fur Coat...)
    s32 focoLost;
    s32 estabLost;
    bool8 brokeCombo;
    s32 focoFlat;       // points of the foco loss an item takes away
    s32 estabFlat;      // ... of the estabilidade loss
};

void CEAb_ContestStart(struct ContestEngine *ce);
void CEAb_RoundStart(struct ContestEngine *ce);
s32 CEAb_Initiative(struct ContestEngine *ce, u8 who);
void CEAb_OrderLast(struct ContestEngine *ce);
s32 CEAb_SlipChance(struct ContestEngine *ce, u8 who, u16 move, s32 chance);
bool8 CEAb_AvoidSlip(struct ContestEngine *ce, struct CEActionReport *r, u8 who);
s32 CEAb_SlipFocoLoss(struct ContestEngine *ce, struct CEActionReport *r, u8 who, s32 loss);
bool8 CEAb_SoftensThemePenalty(struct ContestEngine *ce, struct CEActionReport *r, u8 who);
bool8 CEAb_IgnoresRepeat(const struct ContestEngine *ce, u8 who);
s32 CEAb_Appeal(struct ContestEngine *ce, struct CEActionReport *r, u8 who, u8 *audienceUp);
u8 CEAb_Redirect(struct ContestEngine *ce, struct CEActionReport *r, u8 target);
bool8 CEAb_IgnoresShield(struct ContestEngine *ce, struct CEActionReport *r, u8 attacker, u8 target);
void CEAb_BeforeHit(struct ContestEngine *ce, struct CEActionReport *r, struct CEHit *hit);
void CEAb_AfterHit(struct ContestEngine *ce, struct CEActionReport *r, struct CEHit *hit);
s32 CEAb_NervGain(struct ContestEngine *ce, u8 target, u8 attacker, u16 move, s32 nerv);
bool8 CEAb_BlocksCondition(struct ContestEngine *ce, struct CEActionReport *r, u8 target, u8 cond);
s32 CEAb_ConditionChance(struct ContestEngine *ce, u8 attacker, u8 target, s32 chance);
s32 CEAb_ResistanceFactor(const struct ContestEngine *ce, u8 attacker);
bool8 CEAb_SkipsCondition(struct ContestEngine *ce, u8 attacker);
bool8 CEAb_IgnoresConditionPenalty(const struct ContestEngine *ce, u8 who, u8 cond);
void CEAb_AfterAction(struct ContestEngine *ce, struct CEActionReport *r, u8 who);
void CEAb_RoundEnd(struct ContestEngine *ce);

// the stage
bool8 CEAb_WeatherActive(const struct ContestEngine *ce);
bool8 CEAb_IsGrounded(const struct ContestEngine *ce, u8 who);
bool8 CEAb_IgnoresHazards(const struct ContestEngine *ce, u8 who);
bool8 CEAb_MonIsType(const struct ContestEngine *ce, u8 who, u8 type);
u8 CEAb_MoveType(const struct ContestEngine *ce, u8 who, u16 move, u8 type);
void CEAb_FilterStage(const struct ContestEngine *ce, u8 who, u16 move, s32 *weatherMove, s32 *weatherMon, s32 *terrainMove);

// stats with the guide's limits (Simple doubles, capped at 15 per change)
void CE_AddFoco(struct ContestEngine *ce, u8 who, s32 delta);
void CE_AddEstab(struct ContestEngine *ce, u8 who, s32 delta);
void CE_AddNerv(struct ContestEngine *ce, u8 who, s32 delta);

#endif // GUARD_CONTEST_ENGINE_ABILITIES_H
