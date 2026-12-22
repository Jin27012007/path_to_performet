#ifndef GUARD_FISHING_TRADE_H
#define GUARD_FISHING_TRADE_H

// Lilycove fishing trade: baits (sold at the district stall) and the pier fishmonger.
bool32 IsFishingBaitActive(void);
bool32 TryCreateBaitFishingMon(void);

enum { REEL_RUNNING, REEL_CAUGHT, REEL_ESCAPED };
#define REEL_QUALITY_PERFECT 80 // % of the time the Pokémon stayed in the zone
#define REEL_QUALITY_GOOD    65
void ReelGame_Start(void);
u32 ReelGame_Update(void);
u32 ReelGame_GetQuality(void);

#endif // GUARD_FISHING_TRADE_H
