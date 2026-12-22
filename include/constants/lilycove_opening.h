#ifndef GUARD_CONSTANTS_LILYCOVE_OPENING_H
#define GUARD_CONSTANTS_LILYCOVE_OPENING_H

// Values of VAR_OPENING_STATE (ordered: scripts compare with >= / <=)
#define OPENING_STATE_NONE        0
#define OPENING_STATE_UNUSED_1    1  // was the map commercial (now the TV intro, src/intro_tv.c)
#define OPENING_STATE_CABIN       2  // cabin: the TV broadcast ends on the monitor
#define OPENING_STATE_CABIN_FREE  3  // exploring the cabin
#define OPENING_STATE_UNUSED_4    4  // was the ship deck (removed: the cabin door leads to the port)
#define OPENING_STATE_UNUSED_5    5  // was the ship deck
#define OPENING_STATE_ARRIVING    6  // left the cabin: disembarking at the port, reunion with the father
#define OPENING_STATE_HOUSE       7  // entering House 4 with the father (gifts scene)
#define OPENING_STATE_UNPACK      8  // gifts received, go to the spare room
#define OPENING_STATE_ROOM        9  // in the room, bags not stored yet
#define OPENING_STATE_FATHER_LEFT 10 // bags stored; father left while the player was in the room
#define OPENING_STATE_NOTE        11 // back in the living room: read the note on the table
#define OPENING_STATE_FREE        12 // note read: go to the Safari
#define OPENING_STATE_SAFARI_TICKET 13 // ticket shown at the Safari reception: go to the adoption pen
#define OPENING_STATE_ADOPTION_PEN 14 // briefed by the caretaker: choose a partner in the pen
#define OPENING_STATE_ADOPTED     15 // first Pokémon adopted: free to walk home
#define OPENING_STATE_RIVAL_MET   16 // bumped into the Sinnoh rival near the residential district
#define OPENING_STATE_FISHING     17 // showed the partner to father at home; fishing trade introduced

// Partner Pokémon walking in the adoption pen (overworld sprites of the species).
// Same as OBJ_EVENT_GFX_SPECIES(), spelled without the 'u' suffix so the assembler takes it.
#define OBJ_EVENT_GFX_ADOPT(species) ((species) + (1 << 14))

#endif // GUARD_CONSTANTS_LILYCOVE_OPENING_H
