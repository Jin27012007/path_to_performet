LilycoveCity_MapScripts::
	map_script MAP_SCRIPT_ON_TRANSITION, LilycoveCity_OnTransition
	map_script MAP_SCRIPT_ON_FRAME_TABLE, LilycoveCity_OnFrame
	.byte 0

LilycoveCity_OnFrame:
	map_script_2 VAR_OPENING_STATE, OPENING_STATE_CABIN_FREE, LilycoveCity_EventScript_PortArrival
	.2byte 0

LilycoveCity_OnTransition:
	setflag FLAG_VISITED_LILYCOVE_CITY
	setvar VAR_CONTEST_HALL_STATE, 0
	setflag FLAG_HIDE_LILYCOVE_CONTEST_HALL_REPORTER
	call_if_set FLAG_SYS_WEATHER_CTRL, Common_EventScript_SetAbnormalWeather
	call Common_EventScript_SetupRivalGfxId
	end

LilycoveCity_EventScript_SetWailmerMetatiles::
	setmetatile 76, 12, METATILE_Lilycove_Wailmer0, TRUE
	setmetatile 77, 12, METATILE_Lilycove_Wailmer1, TRUE
	setmetatile 76, 13, METATILE_Lilycove_Wailmer2, TRUE
	setmetatile 77, 13, METATILE_Lilycove_Wailmer3, TRUE
	setmetatile 76, 14, METATILE_Lilycove_Wailmer0_Alt, TRUE
	setmetatile 77, 14, METATILE_Lilycove_Wailmer1_Alt, TRUE
	setmetatile 76, 15, METATILE_Lilycove_Wailmer2, TRUE
	setmetatile 77, 15, METATILE_Lilycove_Wailmer3, TRUE
	setmetatile 77, 16, METATILE_Lilycove_Wailmer0_Alt, TRUE
	setmetatile 78, 16, METATILE_Lilycove_Wailmer1_Alt, TRUE
	setmetatile 77, 17, METATILE_Lilycove_Wailmer2, TRUE
	setmetatile 78, 17, METATILE_Lilycove_Wailmer3, TRUE
	return

LilycoveCity_EventScript_BerryGentleman::
	lock
	faceplayer
	dotimebasedevents
	goto_if_set FLAG_DAILY_LILYCOVE_RECEIVED_BERRY, LilycoveCity_EventScript_ReceivedBerry
	msgbox LilycoveCity_Text_BerrySuitsYou, MSGBOX_DEFAULT
	giverandomberry BERRY_ID_CHERI, BERRY_ID_SITRUS
	goto_if_eq VAR_RESULT, FALSE, Common_EventScript_ShowBagIsFull
	setflag FLAG_DAILY_LILYCOVE_RECEIVED_BERRY
	msgbox LilycoveCity_Text_BecauseYoureTrainer, MSGBOX_DEFAULT
	release
	end

LilycoveCity_EventScript_ReceivedBerry::
	msgbox LilycoveCity_Text_PokeblocksSuitPokemon, MSGBOX_DEFAULT
	release
	end

LilycoveCity_EventScript_Man3::
	gettimeofday
	goto_if_ge VAR_0x8000, 2, LilycoveCity_EventScript_Man3Night  @ 2 = TIME_EVENING, 3 = TIME_NIGHT
	msgbox LilycoveCity_Text_ContestHallInTown, MSGBOX_NPC
	end

LilycoveCity_EventScript_Man3Night::
	msgbox LilycoveCity_Text_Man3Night, MSGBOX_NPC
	end

LilycoveCity_EventScript_Girl::
	lock
	faceplayer
	goto_if_set FLAG_BADGE07_GET, LilycoveCity_EventScript_GirlAquaGone
	msgbox LilycoveCity_Text_StrangeCaveInCove, MSGBOX_DEFAULT
	release
	end

LilycoveCity_EventScript_GirlAquaGone::
	msgbox LilycoveCity_Text_GoingToMoveDeleterForHMs, MSGBOX_DEFAULT
	release
	end

LilycoveCity_EventScript_RichBoy::
	gettimeofday
	goto_if_ge VAR_0x8000, 2, LilycoveCity_EventScript_RichBoyNight  @ 2 = TIME_EVENING, 3 = TIME_NIGHT
	msgbox LilycoveCity_Text_ImFromKanto, MSGBOX_NPC
	end

LilycoveCity_EventScript_RichBoyNight::
	msgbox LilycoveCity_Text_RichBoyNight, MSGBOX_NPC
	end

LilycoveCity_EventScript_Sailor2::
	lock
	faceplayer
	goto_if_set FLAG_TEAM_AQUA_ESCAPED_IN_SUBMARINE, LilycoveCity_EventScript_Sailor2AquaGone
	msgbox LilycoveCity_Text_TeamAquaBeenTrainingWailmer, MSGBOX_DEFAULT
	release
	end

LilycoveCity_EventScript_Sailor2AquaGone::
	msgbox LilycoveCity_Text_SomeonePuntedTeamAquaOut, MSGBOX_DEFAULT
	release
	end

LilycoveCity_EventScript_Woman2::
	lock
	faceplayer
	goto_if_set FLAG_TEAM_AQUA_ESCAPED_IN_SUBMARINE, LilycoveCity_EventScript_Woman2AquaGone
	msgbox LilycoveCity_Text_SomeoneStoleMyPokemon, MSGBOX_DEFAULT
	release
	end

LilycoveCity_EventScript_Woman2AquaGone::
	msgbox LilycoveCity_Text_MissingPokemonCameBack, MSGBOX_DEFAULT
	release
	end

LilycoveCity_EventScript_Man2::
	gettimeofday
	goto_if_ge VAR_0x8000, 2, LilycoveCity_EventScript_Man2Night  @ 2 = TIME_EVENING, 3 = TIME_NIGHT
	msgbox LilycoveCity_Text_ImArtDealer, MSGBOX_NPC
	end

LilycoveCity_EventScript_Man2Night::
	msgbox LilycoveCity_Text_Man2Night, MSGBOX_NPC
	end

LilycoveCity_EventScript_ExpertM1::
	msgbox LilycoveCity_Text_SeaRemainsForeverYoung, MSGBOX_SIGN
	end

LilycoveCity_EventScript_ExpertF::
	msgbox LilycoveCity_Text_SixtyYearsAgoHusbandProposed, MSGBOX_SIGN
	end

LilycoveCity_EventScript_ExpertM2::
	lock
	faceplayer
	goto_if_set FLAG_BADGE07_GET, LilycoveCity_EventScript_ExpertM2AquaGone
	msgbox LilycoveCity_Text_TeamAquaRenovatedCavern, MSGBOX_DEFAULT
	release
	end

LilycoveCity_EventScript_ExpertM2AquaGone::
	msgbox LilycoveCity_Text_TeamAquaLotGoneForGood, MSGBOX_DEFAULT
	release
	end

LilycoveCity_EventScript_Sailor1::
	gettimeofday
	goto_if_ge VAR_0x8000, 2, LilycoveCity_EventScript_Sailor1Night  @ 2 = TIME_EVENING, 3 = TIME_NIGHT
	msgbox LilycoveCity_Text_HeardTowerCalledSkyPillar, MSGBOX_NPC
	end

LilycoveCity_EventScript_Sailor1Night::
	msgbox LilycoveCity_Text_Sailor1Night, MSGBOX_NPC
	end

LilycoveCity_EventScript_FatMan::
	gettimeofday
	goto_if_ge VAR_0x8000, 2, LilycoveCity_EventScript_FatManNight  @ 2 = TIME_EVENING, 3 = TIME_NIGHT
	msgbox LilycoveCity_Text_SawTallTowerOnRoute131, MSGBOX_NPC
	end

LilycoveCity_EventScript_FatManNight::
	msgbox LilycoveCity_Text_FatManNight, MSGBOX_NPC
	end

LilycoveCity_EventScript_Man1::
	lockall
	msgbox LilycoveCity_Text_JustArrivedAndSawRarePokemon, MSGBOX_NPC
	applymovement LOCALID_LILYCOVE_MAN_1, Common_Movement_FaceOriginalDirection
	end

LilycoveCity_EventScript_Woman1::
	lockall
	msgbox LilycoveCity_Text_HoneymoonVowToSeeRarePokemon, MSGBOX_NPC
	applymovement LOCALID_LILYCOVE_WOMAN_1, Common_Movement_FaceOriginalDirection
	end

LilycoveCity_EventScript_CitySign::
	msgbox LilycoveCity_Text_CitySign, MSGBOX_SIGN
	end

LilycoveCity_EventScript_ContestHallSign::
	msgbox LilycoveCity_Text_ContestHallSign, MSGBOX_SIGN
	end

LilycoveCity_EventScript_MotelSign::
	msgbox LilycoveCity_Text_MotelSign, MSGBOX_SIGN
	end

LilycoveCity_EventScript_MuseumSign::
	lockall
	specialvar VAR_0x8004, CountPlayerMuseumPaintings
	switch VAR_0x8004
	case 0, LilycoveCity_EventScript_MuseumSignNoPaintings
	msgbox LilycoveCity_Text_MuseumSignPlayersExhibit, MSGBOX_DEFAULT
	releaseall
	end

LilycoveCity_EventScript_MuseumSignNoPaintings::
	msgbox LilycoveCity_Text_MuseumSign, MSGBOX_DEFAULT
	releaseall
	end

LilycoveCity_EventScript_HarborSign::
	lockall
	goto_if_set FLAG_SYS_GAME_CLEAR, LilycoveCity_EventScript_HarborSignFerryReady
	msgbox LilycoveCity_Text_HarborSignUnderConstruction, MSGBOX_DEFAULT
	releaseall
	end

LilycoveCity_EventScript_HarborSignFerryReady::
	msgbox LilycoveCity_Text_HarborSign, MSGBOX_DEFAULT
	releaseall
	end

LilycoveCity_EventScript_TrainerFanClubSign::
	msgbox LilycoveCity_Text_TrainerFanClubSign, MSGBOX_SIGN
	end

LilycoveCity_EventScript_DepartmentStoreSign::
	msgbox LilycoveCity_Text_DepartmentStoreSign, MSGBOX_SIGN
	end

LilycoveCity_EventScript_MoveDeletersHouseSign::
	msgbox LilycoveCity_Text_MoveDeletersHouseSign, MSGBOX_SIGN
	end

LilycoveCity_EventScript_WailmerTrainerGrunt::
	lockall
	goto_if_set FLAG_MET_WAILMER_TRAINER, LilycoveCity_EventScript_MetWailmerTrainer
	msgbox LilycoveCity_Text_WailmerLeapOutOfWater, MSGBOX_DEFAULT
	applymovement VAR_LAST_TALKED, Common_Movement_FacePlayer
	waitmovement 0
	msgbox LilycoveCity_Text_GetLostMessingUpTraining, MSGBOX_DEFAULT
	applymovement VAR_LAST_TALKED, Common_Movement_FaceOriginalDirection
	waitmovement 0
	setflag FLAG_MET_WAILMER_TRAINER
	releaseall
	end

LilycoveCity_EventScript_MetWailmerTrainer::
	msgbox LilycoveCity_Text_WailmerLeapOutOfWater, MSGBOX_DEFAULT
	releaseall
	end

LilycoveCity_EventScript_AquaGrunt1::
	msgbox LilycoveCity_Text_MovedLootIntoHideoutToday, MSGBOX_NPC
	end

LilycoveCity_EventScript_AquaGrunt2::
	msgbox LilycoveCity_Text_ChanceToDoBigThings, MSGBOX_NPC
	end

LilycoveCity_EventScript_AquaGrunt3::
	msgbox LilycoveCity_Text_DontGoNearCaveInCove, MSGBOX_NPC
	end

LilycoveCity_EventScript_AquaGrunt4::
	msgbox LilycoveCity_Text_IfWorldBecomesOurs, MSGBOX_NPC
	end

LilycoveCity_EventScript_Rival::
	lock
	faceplayer
	checkplayergender
	goto_if_eq VAR_RESULT, MALE, LilycoveCity_EventScript_May
	goto_if_eq VAR_RESULT, FEMALE, LilycoveCity_EventScript_Brendan
	end

LilycoveCity_EventScript_May::
	playbgm MUS_ENCOUNTER_MAY, TRUE
	call_if_set FLAG_DECLINED_RIVAL_BATTLE_LILYCOVE, LilycoveCity_EventScript_MayAskToBattleAgain
	call_if_unset FLAG_DECLINED_RIVAL_BATTLE_LILYCOVE, LilycoveCity_EventScript_MayAskToBattle
	goto_if_eq VAR_RESULT, NO, LilycoveCity_EventScript_DeclineMayBattle
	msgbox LilycoveCity_Text_MayWontBeBeaten, MSGBOX_DEFAULT
	switch VAR_STARTER_MON
	case 0, LilycoveCity_EventScript_BattleMayTreecko
	case 1, LilycoveCity_EventScript_BattleMayTorchic
	case 2, LilycoveCity_EventScript_BattleMayMudkip
	end

LilycoveCity_EventScript_MayAskToBattleAgain::
	msgbox LilycoveCity_Text_MayBattleMe, MSGBOX_YESNO
	return

LilycoveCity_EventScript_MayAskToBattle::
	msgbox LilycoveCity_Text_MayShoppingLetsBattle, MSGBOX_YESNO
	return

LilycoveCity_EventScript_DeclineMayBattle::
	setflag FLAG_DECLINED_RIVAL_BATTLE_LILYCOVE
	msgbox LilycoveCity_Text_MayNotRaisingPokemon, MSGBOX_DEFAULT
	savebgm MUS_DUMMY
	fadedefaultbgm
	release
	end

LilycoveCity_EventScript_Brendan::
	playbgm MUS_ENCOUNTER_BRENDAN, TRUE
	call_if_set FLAG_DECLINED_RIVAL_BATTLE_LILYCOVE, LilycoveCity_EventScript_BrendanAskToBattleAgain
	call_if_unset FLAG_DECLINED_RIVAL_BATTLE_LILYCOVE, LilycoveCity_EventScript_BrendanAskToBattle
	goto_if_eq VAR_RESULT, NO, LilycoveCity_EventScript_DeclineBrendanBattle
	msgbox LilycoveCity_Text_BrendanWontBeBeaten, MSGBOX_DEFAULT
	switch VAR_STARTER_MON
	case 0, LilycoveCity_EventScript_BattleBrendanTreecko
	case 1, LilycoveCity_EventScript_BattleBrendanTorchic
	case 2, LilycoveCity_EventScript_BattleBrendanMudkip
	end

LilycoveCity_EventScript_BrendanAskToBattleAgain::
	msgbox LilycoveCity_Text_BrendanBattleMe, MSGBOX_YESNO
	return

LilycoveCity_EventScript_BrendanAskToBattle::
	msgbox LilycoveCity_Text_BrendanShoppingLetsBattle, MSGBOX_YESNO
	return

LilycoveCity_EventScript_DeclineBrendanBattle::
	setflag FLAG_DECLINED_RIVAL_BATTLE_LILYCOVE
	msgbox LilycoveCity_Text_BrendanNoConfidence, MSGBOX_DEFAULT
	savebgm MUS_DUMMY
	fadedefaultbgm
	release
	end

LilycoveCity_EventScript_BattleMayTreecko::
	trainerbattle_no_intro TRAINER_MAY_LILYCOVE_TREECKO, LilycoveCity_Text_MayDefeat
	goto LilycoveCity_EventScript_DefeatedMay
	end

LilycoveCity_EventScript_BattleMayTorchic::
	trainerbattle_no_intro TRAINER_MAY_LILYCOVE_TORCHIC, LilycoveCity_Text_MayDefeat
	goto LilycoveCity_EventScript_DefeatedMay
	end

LilycoveCity_EventScript_BattleMayMudkip::
	trainerbattle_no_intro TRAINER_MAY_LILYCOVE_MUDKIP, LilycoveCity_Text_MayDefeat
	goto LilycoveCity_EventScript_DefeatedMay
	end

LilycoveCity_EventScript_BattleBrendanTreecko::
	trainerbattle_no_intro TRAINER_BRENDAN_LILYCOVE_TREECKO, LilycoveCity_Text_BrendanDefeat
	goto LilycoveCity_EventScript_DefeatedBrendan
	end

LilycoveCity_EventScript_BattleBrendanTorchic::
	trainerbattle_no_intro TRAINER_BRENDAN_LILYCOVE_TORCHIC, LilycoveCity_Text_BrendanDefeat
	goto LilycoveCity_EventScript_DefeatedBrendan
	end

LilycoveCity_EventScript_BattleBrendanMudkip::
	trainerbattle_no_intro TRAINER_BRENDAN_LILYCOVE_MUDKIP, LilycoveCity_Text_BrendanDefeat
	goto LilycoveCity_EventScript_DefeatedBrendan
	end

LilycoveCity_EventScript_DefeatedMay::
	msgbox LilycoveCity_Text_MayGoingBackToLittleroot, MSGBOX_DEFAULT
	setvar VAR_RESULT, FALSE
	call_if_set FLAG_BADGE06_GET, LilycoveCity_EventScript_CheckFinalBadge
	call_if_eq VAR_RESULT, FALSE, LilycoveCity_EventScript_MayCollectBadges
	call_if_eq VAR_RESULT, TRUE, LilycoveCity_EventScript_MayPokemonLeague
	clearflag FLAG_HIDE_LITTLEROOT_TOWN_MAYS_HOUSE_RIVAL_BEDROOM
	clearflag FLAG_HIDE_LITTLEROOT_TOWN_MAYS_HOUSE_2F_PICHU_DOLL
	goto LilycoveCity_EventScript_RivalFlyAway
	end

LilycoveCity_EventScript_CheckFinalBadge::
	goto_if_set FLAG_BADGE08_GET, LilycoveCity_EventScript_HasFinalBadge
	return

LilycoveCity_EventScript_HasFinalBadge::
	setvar VAR_RESULT, TRUE
	return

LilycoveCity_EventScript_MayCollectBadges::
	msgbox LilycoveCity_Text_MayYouGoingToCollectBadges, MSGBOX_DEFAULT
	return

LilycoveCity_EventScript_MayPokemonLeague::
	goto_if_set FLAG_SYS_GAME_CLEAR, LilycoveCity_EventScript_MayBattleFrontier
	msgbox LilycoveCity_Text_MayYouGoingToPokemonLeague, MSGBOX_DEFAULT
	return

LilycoveCity_EventScript_MayBattleFrontier::
	msgbox LilycoveCity_Text_MayYouGoingToBattleFrontier, MSGBOX_DEFAULT
	return

LilycoveCity_EventScript_DefeatedBrendan::
	msgbox LilycoveCity_Text_BrendanGoingBackToLittleroot, MSGBOX_DEFAULT
	setvar VAR_RESULT, FALSE
	call_if_set FLAG_BADGE06_GET, LilycoveCity_EventScript_CheckFinalBadge
	call_if_eq VAR_RESULT, FALSE, LilycoveCity_EventScript_BrendanCollectBadges
	call_if_eq VAR_RESULT, TRUE, LilycoveCity_EventScript_BrendanPokemonLeague
	clearflag FLAG_HIDE_LITTLEROOT_TOWN_BRENDANS_HOUSE_RIVAL_BEDROOM
	clearflag FLAG_HIDE_LITTLEROOT_TOWN_BRENDANS_HOUSE_2F_SWABLU_DOLL
	goto LilycoveCity_EventScript_RivalFlyAway
	end

LilycoveCity_EventScript_BrendanCollectBadges::
	msgbox LilycoveCity_Text_BrendanYouGoingToCollectBadges, MSGBOX_DEFAULT
	return

LilycoveCity_EventScript_BrendanPokemonLeague::
	goto_if_set FLAG_SYS_GAME_CLEAR, LilycoveCity_EventScript_BrendanBattleFrontier
	msgbox LilycoveCity_Text_BrendanYouGoingToPokemonLeague, MSGBOX_DEFAULT
	return

LilycoveCity_EventScript_BrendanBattleFrontier::
	msgbox LilycoveCity_Text_BrendanYouGoingToBattleFrontier, MSGBOX_DEFAULT
	return

LilycoveCity_EventScript_RivalFlyAway::
	closemessage
	applymovement VAR_LAST_TALKED, Common_Movement_WalkInPlaceFasterDown
	waitmovement 0
	delay 50
	setfieldeffectargument 0, 1
	dofieldeffect FLDEFF_NPCFLY_OUT
	delay 15
	removeobject VAR_LAST_TALKED
	waitfieldeffect FLDEFF_NPCFLY_OUT
	savebgm MUS_DUMMY
	fadedefaultbgm
	setflag FLAG_MET_RIVAL_LILYCOVE
	release
	end

LilycoveCity_EventScript_SchoolKidM::
	lock
	faceplayer
	msgbox LilycoveCity_Text_DoYouKnowAboutBerryBlender, MSGBOX_YESNO
	call_if_eq VAR_RESULT, YES, LilycoveCity_EventScript_KnowAboutBerryBlender
	call_if_eq VAR_RESULT, NO, LilycoveCity_EventScript_DontKnowAboutBerryBlender
	release
	end

LilycoveCity_EventScript_KnowAboutBerryBlender::
	msgbox LilycoveCity_Text_FasterSpinBetterPokeblocks, MSGBOX_DEFAULT
	return

LilycoveCity_EventScript_DontKnowAboutBerryBlender::
	msgbox LilycoveCity_Text_ExplainBerryBlender, MSGBOX_DEFAULT
	return

LilycoveCity_Text_MayShoppingLetsBattle:
	.string "MAY: Oh, hey?\n"
	.string "{PLAYER}{KUN}, are you shopping, too?\p"
	.string "I bought a whole bunch of DOLLS and\n"
	.string "POSTERS.\p"
	.string "Of course, I've also caught a lot of\n"
	.string "POKéMON, and I'm raising them\l"
	.string "properly, too.\p"
	.string "Actually, I'm more worried if you're\n"
	.string "raising POKéMON properly, {PLAYER}{KUN}.\p"
	.string "I'll battle with you, so you can show\n"
	.string "me your POKéMON, {PLAYER}{KUN}.$"

LilycoveCity_Text_MayNotRaisingPokemon:
	.string "MAY: Oh, why? {PLAYER}{KUN}, haven't you\n"
	.string "been raising your POKéMON?\p"
	.string "That's not a very good showing as a\n"
	.string "TRAINER…$"

LilycoveCity_Text_MayBattleMe:
	.string "MAY: Come on, battle with me, so I can\n"
	.string "check out your POKéMON!$"

LilycoveCity_Text_MayWontBeBeaten:
	.string "MAY: The POKéMON I raised won't be\n"
	.string "beaten by your POKéMON, {PLAYER}{KUN}!$"

LilycoveCity_Text_MayDefeat:
	.string "… … … … … … … …\p"
	.string "I remember the battle I had with you,\n"
	.string "{PLAYER}{KUN}, on ROUTE 103.\p"
	.string "That battle helped you become this\n"
	.string "strong, {PLAYER}{KUN}, didn't it?$"

LilycoveCity_Text_MayGoingBackToLittleroot:
	.string "MAY: I'm thinking of going back to\n"
	.string "LITTLEROOT soon.\p"
	.string "I've caught a decent group of POKéMON,\n"
	.string "and my POKéDEX is coming along, so\l"
	.string "I'm going home to show my dad.$"

LilycoveCity_Text_MayYouGoingToCollectBadges:
	.string "{PLAYER}{KUN}, what are you going to do?\p"
	.string "Collect all the GYM BADGES and take\n"
	.string "the POKéMON LEAGUE challenge?\p"
	.string "Well, while you're collecting BADGES,\n"
	.string "{PLAYER}{KUN}, I'm going to work on my\l"
	.string "POKéDEX. I'll complete it before you!\p"
	.string "See you!$"

LilycoveCity_Text_MayYouGoingToPokemonLeague:
	.string "{PLAYER}{KUN}, what are you going to do?\p"
	.string "Are you taking the POKéMON LEAGUE\n"
	.string "challenge?\p"
	.string "Or, are you going to complete your\n"
	.string "POKéDEX?\p"
	.string "I might've lost to you in battling,\n"
	.string "but I'll finish my POKéDEX before you!\p"
	.string "See you!$"

LilycoveCity_Text_MayYouGoingToBattleFrontier:
	.string "{PLAYER}{KUN}, what are you going to do?\p"
	.string "Are you taking the BATTLE FRONTIER\n"
	.string "challenge?\p"
	.string "Or, are you going to complete your\n"
	.string "POKéDEX?\p"
	.string "I might've lost to you in battling,\n"
	.string "but I'll finish my POKéDEX before you!\p"
	.string "See you!$"

LilycoveCity_Text_BrendanShoppingLetsBattle:
	.string "BRENDAN: Oh, hey, it's {PLAYER}.\p"
	.string "I'm running an errand for my dad.\n"
	.string "No, I'm not buying any DOLLS.\p"
	.string "Anyways, it's been a while.\p"
	.string "Want to have a battle to see who's been\n"
	.string "raising POKéMON better?$"

LilycoveCity_Text_BrendanNoConfidence:
	.string "BRENDAN: Oh, what's the matter?\n"
	.string "Don't have the confidence?$"

LilycoveCity_Text_BrendanBattleMe:
	.string "BRENDAN: Want to battle to see who's\n"
	.string "been raising POKéMON better?$"

LilycoveCity_Text_BrendanWontBeBeaten:
	.string "BRENDAN: Aww, but you know I'm not\n"
	.string "going to lose to no {PLAYER}.$"

LilycoveCity_Text_BrendanDefeat:
	.string "Humph…\n"
	.string "You've done a lot of raising.\p"
	.string "That stings a bit--I had a head start\n"
	.string "on you as a TRAINER…$"

LilycoveCity_Text_BrendanGoingBackToLittleroot:
	.string "BRENDAN: I…\n"
	.string "I plan on going home to LITTLEROOT.\p"
	.string "You know I'm helping out my dad on his\n"
	.string "POKéDEX. It's coming together pretty\l"
	.string "decently, so I should go show him.$"

LilycoveCity_Text_BrendanYouGoingToCollectBadges:
	.string "{PLAYER}, what are you going to do?\p"
	.string "Collect all the GYM BADGES and take\n"
	.string "the POKéMON LEAGUE challenge?\p"
	.string "Maybe I'll do that, too…\p"
	.string "Well, anyway, hang in there!$"

LilycoveCity_Text_BrendanYouGoingToPokemonLeague:
	.string "{PLAYER}, what are you going to do?\p"
	.string "Since you're that strong, are you\n"
	.string "taking the POKéMON LEAGUE challenge?\p"
	.string "Heh, even me--if I trained my POKéMON\n"
	.string "a bit more, I should be stronger than\l"
	.string "you, {PLAYER}.\p"
	.string "Well, anyway, hang in there!$"

LilycoveCity_Text_BrendanYouGoingToBattleFrontier:
	.string "{PLAYER}, what are you going to do?\p"
	.string "Are you taking the BATTLE FRONTIER\n"
	.string "challenge?\p"
	.string "Or, are you going to complete your\n"
	.string "POKéDEX?\p"
	.string "Since you're that strong, you should\n"
	.string "consider the BATTLE FRONTIER.\p"
	.string "Heh, if I train my POKéMON a bit more,\n"
	.string "I'll get stronger than you, {PLAYER}.\p"
	.string "Maybe I should go to the BATTLE\n"
	.string "FRONTIER.\p"
	.string "Well, anyway, hang in there!$"

LilycoveCity_Text_MovedLootIntoHideoutToday:
	.string "Fufufu…\p"
	.string "We moved more loot into our secret\n"
	.string "HIDEOUT today…\p"
	.string "Wh-who are you?!\n"
	.string "I was just talking to myself!$"

LilycoveCity_Text_ChanceToDoBigThings:
	.string "I'm just a GRUNT, so I don't know what\n"
	.string "the BOSS is thinking…\p"
	.string "But being on TEAM AQUA, I know I'll get\n"
	.string "the chance to do big things!\p"
	.string "Wh-who are you?!\n"
	.string "I was just talking to myself!$"

LilycoveCity_Text_DontGoNearCaveInCove:
	.string "Hey, you!\p"
	.string "Don't go near the cave in the cove!\p"
	.string "Why? You don't need a reason why!\n"
	.string "I'm an adult, so you just listen to me!$"

LilycoveCity_Text_IfWorldBecomesOurs:
	.string "If this whole wide world becomes ours,\n"
	.string "TEAM AQUA's, it will be a happier\l"
	.string "place for POKéMON, too.$"

LilycoveCity_Text_WailmerLeapOutOfWater:
	.string "There! WAILMER!\n"
	.string "Leap out of the water now!$"

LilycoveCity_Text_GetLostMessingUpTraining:
	.string "Hunh? What do you want?\p"
	.string "You're messing up our training,\n"
	.string "so can you, like, get lost?$"

LilycoveCity_Text_ContestHallInTown:
	.string "There's a POKéMON CONTEST HALL\n"
	.string "right in this here town. \p"
	.string "That means well-raised POKéMON will\n"
	.string "come from all over the country.\p"
	.string "My heart swells with excitement!$"

LilycoveCity_Text_StrangeCaveInCove:
	.string "Have you seen that strange cave in\n"
	.string "the cove at the edge of town?$"

LilycoveCity_Text_GoingToMoveDeleterForHMs:
	.string "I'm going to teach my POKéMON some new\n"
	.string "moves for entering a CONTEST.\p"
	.string "So, I'm going to see the MOVE DELETER\n"
	.string "and make it forget HM moves.$"

LilycoveCity_Text_ImFromKanto:
	.string "I came from KANTO.\p"
	.string "The HOENN region is beautiful with\n"
	.string "all its water and verdant nature.\p"
	.string "Hunh? Wait a second…\p"
	.string "Could there be rare POKéMON that live\n"
	.string "only in this area?$"

LilycoveCity_Text_TeamAquaBeenTrainingWailmer:
	.string "TEAM AQUA's been training their\n"
	.string "WAILMER in the cove.\p"
	.string "We SAILORS can't get our boats out\n"
	.string "to sea with them in the way!$"

LilycoveCity_Text_SomeonePuntedTeamAquaOut:
	.string "Ahoy, did you know?\p"
	.string "Someone punted TEAM AQUA out of\n"
	.string "the way for us!\p"
	.string "That got the WAILMER out of the cove,\n"
	.string "so we can get our boats out again.$"

LilycoveCity_Text_SomeoneStoleMyPokemon:
	.string "I was taking a relaxing snooze at the\n"
	.string "seaside inn to the sound of waves…\p"
	.string "When someone stole my POKéMON!\p"
	.string "Who's the abductor?\n"
	.string "TEAM AQUA? Is it TEAM AQUA?$"

LilycoveCity_Text_MissingPokemonCameBack:
	.string "My missing POKéMON…\n"
	.string "It came back without me noticing!$"

LilycoveCity_Text_ImArtDealer:
	.string "I'm an ART DEALER.\p"
	.string "I am a buyer and seller of fine art,\n"
	.string "especially paintings.\p"
	.string "I've heard that the MUSEUM here has\n"
	.string "magnificent works on exhibit…$"

LilycoveCity_Text_SeaRemainsForeverYoung:
	.string "Even as we grow old and wrinkled,\n"
	.string "the sea remains forever young with\l"
	.string "the vivid brilliance of life…\p"
	.string "Fwohoho fwohohohoho…$"

LilycoveCity_Text_SixtyYearsAgoHusbandProposed:
	.string "It was sixty years ago that my husband\n"
	.string "proposed to me here.\l"
	.string "The sea remains as beautiful as ever.\p"
	.string "Mufufufu mufufufufufu…$"

LilycoveCity_Text_TeamAquaRenovatedCavern:
	.string "Hm, you know of the peculiar cavern\n"
	.string "in this cove?\p"
	.string "That had been a natural formation,\n"
	.string "but then that TEAM AQUA lot came\l"
	.string "along and made their renovations.\p"
	.string "They call themselves\n"
	.string "the “nature-loving TEAM AQUA”!\p"
	.string "But what they do and what they say\n"
	.string "don't match at all!$"

LilycoveCity_Text_TeamAquaLotGoneForGood:
	.string "That cave in the cove…\p"
	.string "I didn't notice it right away,\n"
	.string "but it's completely empty now.\p"
	.string "That TEAM AQUA lot, they must\n"
	.string "have gone away for good.$"

LilycoveCity_Text_CitySign:
	.string "LILYCOVE CITY\p"
	.string "“Where the land ends and the\n"
	.string "sea begins.”$"

LilycoveCity_Text_ContestHallSign:
	.string "POKéMON CONTEST HALL\n"
	.string "“The gathering place for TRAINERS!”$"

LilycoveCity_Text_MotelSign:
	.string "HOTEL COVE LILY\p"
	.string "“Lembre-se de nós: COVE LILY,\n"
	.string "de LILYCOVE.”$"

LilycoveCity_Text_MuseumSign:
	.string "LILYCOVE MUSEUM\p"
	.string "“POKéMON Masterpiece Collection\n"
	.string "on exhibit!”$"

LilycoveCity_Text_MuseumSignPlayersExhibit:
	.string "LILYCOVE MUSEUM\p"
	.string "“{PLAYER}'s POKéMON Collection\n"
	.string "on exhibit!”$"

LilycoveCity_Text_HarborSignUnderConstruction:
	.string "LILYCOVE CITY HARBOR\p"
	.string "“The ferry S.S. TIDAL is under\n"
	.string "construction in SLATEPORT CITY.\p"
	.string "“Service is scheduled to begin\n"
	.string "shortly.”$"

LilycoveCity_Text_HarborSign:
	.string "LILYCOVE CITY HARBOR\p"
	.string "“Enjoy a delightful cruise on\n"
	.string "the ferry S.S. TIDAL.”$"

LilycoveCity_Text_TrainerFanClubSign:
	.string "POKéMON TRAINER FAN CLUB\p"
	.string "The names of TRAINERS are scribbled\n"
	.string "all over the sign…$"

LilycoveCity_Text_DepartmentStoreSign:
	.string "LILYCOVE DEPARTMENT STORE\p"
	.string "“Overflowing with great merchandise\n"
	.string "and excitement!\p"
	.string "“A great place to find that something\n"
	.string "you need!”$"

LilycoveCity_Text_MoveDeletersHouseSign:
	.string "MOVE DELETER'S HOUSE\p"
	.string "“Unwanted POKéMON moves deleted.”$"

LilycoveCity_Text_DoYouKnowAboutBerryBlender:
	.string "Do you know about the machine\n"
	.string "BERRY BLENDER?$"

LilycoveCity_Text_FasterSpinBetterPokeblocks:
	.string "People have to work together to get it\n"
	.string "to spin faster.\p"
	.string "The faster you can make it spin, the\n"
	.string "better {POKEBLOCK}S you can get, I've heard.$"

LilycoveCity_Text_ExplainBerryBlender:
	.string "It's used for making a kind of candy\n"
	.string "called a {POKEBLOCK}.\p"
	.string "If you give a good {POKEBLOCK} to a POKéMON,\n"
	.string "its condition will improve by a lot.$"

LilycoveCity_Text_HeardTowerCalledSkyPillar:
	.string "I heard there's a tower somewhere out\n"
	.string "on the sea routes.\p"
	.string "It's called the SKY PILLAR, I hear.$"

LilycoveCity_Text_SawTallTowerOnRoute131:
	.string "I saw this tall tower somewhere\n"
	.string "around ROUTE 131.\p"
	.string "Could that possibly be…?$"

LilycoveCity_Text_JustArrivedAndSawRarePokemon:
	.string "We just arrived here on our\n"
	.string "honeymoon vacation.\p"
	.string "We happened to see a DRAGON-type\n"
	.string "POKéMON flying way up in the sky.\p"
	.string "Do cool POKéMON like that live in\n"
	.string "the HOENN region?$"

LilycoveCity_Text_HoneymoonVowToSeeRarePokemon:
	.string "On our honeymoon, we vowed to see as\n"
	.string "many rare POKéMON as we can.\p"
	.string "So we were delighted to see a rare\n"
	.string "POKéMON as soon as we arrived.\p"
	.string "I mean, we are totally happy!$"


@ =============================================================================
@ Lilycove contest hack — Cena 5 (porto) e Cena 6 (caminhada até a Casa 4)
@ =============================================================================

@ Saindo da cabine: o navio já está atracado no píer. A protagonista aparece no convés,
@ desce pela prancha até o píer e segue até o pai.
LilycoveCity_EventScript_PortArrival::
	lockall
	setvar VAR_OPENING_STATE, OPENING_STATE_ARRIVING
	setflag FLAG_OPENING_ARRIVED
	setobjectsubpriority LOCALID_PLAYER, MAP_LILYCOVE_CITY, 0
	applymovement LOCALID_PLAYER, Common_Movement_FaceUp
	waitmovement 0
	delay 30
	playse SE_SHIP
	msgbox LilycoveCity_Text_ShipDocked, MSGBOX_DEFAULT
	closemessage
	waitse
	playse SE_DING_DONG
	waitse
	msgbox LilycoveCity_Text_ShipAnnouncement, MSGBOX_DEFAULT
	closemessage
	applymovement LOCALID_PLAYER, LilycoveCity_Movement_PlayerDisembark
	waitmovement 0
	resetobjectsubpriority LOCALID_PLAYER, MAP_LILYCOVE_CITY
	applymovement LOCALID_PLAYER, LilycoveCity_Movement_PlayerWalkUpPier
	waitmovement 0
	delay 20
	applymovement LOCALID_LILYCOVE_FATHER, Common_Movement_ExclamationMark
	waitmovement 0
	applymovement LOCALID_LILYCOVE_FATHER, LilycoveCity_Movement_FatherApproach
	waitmovement 0
	applymovement LOCALID_PLAYER, Common_Movement_FaceRight
	waitmovement 0
	@ --- primeira troca ---
	affinity_show AFFINITY_FATHER
	msgbox LilycoveCity_Text_FatherYouArrived, MSGBOX_DEFAULT
	checkplayergender
	goto_if_eq VAR_RESULT, FEMALE, LilycoveCity_EventScript_TripChoiceFemale
	dynmultichoice 0, 7, TRUE, 3, 0, DYN_MULTICHOICE_CB_NONE, LilycoveCity_Text_ChoiceTripA_M, LilycoveCity_Text_ChoiceTripB, LilycoveCity_Text_ChoiceTripC
	goto LilycoveCity_EventScript_TripChoiceResult
LilycoveCity_EventScript_TripChoiceFemale:
	dynmultichoice 0, 7, TRUE, 3, 0, DYN_MULTICHOICE_CB_NONE, LilycoveCity_Text_ChoiceTripA_F, LilycoveCity_Text_ChoiceTripB, LilycoveCity_Text_ChoiceTripC
LilycoveCity_EventScript_TripChoiceResult:
	switch VAR_RESULT
	case 0, LilycoveCity_EventScript_TripA
	case 1, LilycoveCity_EventScript_TripB
	goto LilycoveCity_EventScript_TripC

LilycoveCity_EventScript_TripA:
	affinity_add AFFINITY_FATHER, 2
	msgbox LilycoveCity_Text_FatherOfCourse, MSGBOX_DEFAULT
	goto LilycoveCity_EventScript_Luggage
LilycoveCity_EventScript_TripB:
	msgbox LilycoveCity_Text_FatherLongTrip, MSGBOX_DEFAULT
	goto LilycoveCity_EventScript_Luggage
LilycoveCity_EventScript_TripC:
	affinity_add AFFINITY_FATHER, -3
	msgbox LilycoveCity_Text_FatherISaidIdBeHere, MSGBOX_DEFAULT
	goto LilycoveCity_EventScript_Luggage

	@ --- bagagem ---
LilycoveCity_EventScript_Luggage:
	msgbox LilycoveCity_Text_FatherOffersHelp, MSGBOX_DEFAULT
	dynmultichoice 0, 7, TRUE, 3, 0, DYN_MULTICHOICE_CB_NONE, LilycoveCity_Text_ChoiceBagA, LilycoveCity_Text_ChoiceBagB, LilycoveCity_Text_ChoiceBagC
	switch VAR_RESULT
	case 0, LilycoveCity_EventScript_BagA
	case 1, LilycoveCity_EventScript_BagB
	goto LilycoveCity_EventScript_BagC

LilycoveCity_EventScript_BagA:
	affinity_add AFFINITY_FATHER, 1
	msgbox LilycoveCity_Text_FatherTakesBag, MSGBOX_DEFAULT
	goto LilycoveCity_EventScript_Season
LilycoveCity_EventScript_BagB:
	msgbox LilycoveCity_Text_FatherRespects, MSGBOX_DEFAULT
	goto LilycoveCity_EventScript_Season
LilycoveCity_EventScript_BagC:
	affinity_add AFFINITY_FATHER, -2
	msgbox LilycoveCity_Text_FatherStepsBack, MSGBOX_DEFAULT
	goto LilycoveCity_EventScript_Season

	@ --- temporada / inscrição ---
LilycoveCity_EventScript_Season:
	msgbox LilycoveCity_Text_FatherSawTheAd, MSGBOX_DEFAULT
	dynmultichoice 0, 7, TRUE, 3, 0, DYN_MULTICHOICE_CB_NONE, LilycoveCity_Text_ChoiceSeasonA, LilycoveCity_Text_ChoiceSeasonB, LilycoveCity_Text_ChoiceSeasonC
	switch VAR_RESULT
	case 0, LilycoveCity_EventScript_SeasonA
	case 1, LilycoveCity_EventScript_SeasonB
	goto LilycoveCity_EventScript_SeasonC

LilycoveCity_EventScript_SeasonA:
	affinity_add AFFINITY_FATHER, 2
	msgbox LilycoveCity_Text_FatherHopeYouKnow, MSGBOX_DEFAULT
	goto LilycoveCity_EventScript_GoHome
LilycoveCity_EventScript_SeasonB:
	msgbox LilycoveCity_Text_FatherAlreadyDecided, MSGBOX_DEFAULT
	goto LilycoveCity_EventScript_GoHome
LilycoveCity_EventScript_SeasonC:
	affinity_add AFFINITY_FATHER, -5
	msgbox LilycoveCity_Text_FatherSameHouse, MSGBOX_DEFAULT
	goto LilycoveCity_EventScript_GoHome

LilycoveCity_EventScript_GoHome:
	msgbox LilycoveCity_Text_FatherLetsGoHome, MSGBOX_DEFAULT
	closemessage
	affinity_hide
	setflag FLAG_PORT_REUNION_DONE
	@ --- Cena 6: caminhada ---
	applymovement LOCALID_LILYCOVE_FATHER, LilycoveCity_Movement_FatherWalkUp
	applymovement LOCALID_PLAYER, LilycoveCity_Movement_PlayerFollowUp
	waitmovement 0
	affinity_show AFFINITY_FATHER
	msgbox LilycoveCity_Text_FatherHouseNotFar, MSGBOX_DEFAULT
	dynmultichoice 0, 9, TRUE, 2, 0, DYN_MULTICHOICE_CB_NONE, LilycoveCity_Text_ChoiceTalk, LilycoveCity_Text_ChoiceSilence
	goto_if_eq VAR_RESULT, 1, LilycoveCity_EventScript_WalkSilence
	msgbox LilycoveCity_Text_WhatToAsk, MSGBOX_DEFAULT
	dynmultichoice 0, 7, TRUE, 3, 0, DYN_MULTICHOICE_CB_NONE, LilycoveCity_Text_ChoiceWalkA, LilycoveCity_Text_ChoiceWalkB, LilycoveCity_Text_ChoiceWalkC
	switch VAR_RESULT
	case 0, LilycoveCity_EventScript_WalkA
	case 1, LilycoveCity_EventScript_WalkB
	goto LilycoveCity_EventScript_WalkC

LilycoveCity_EventScript_WalkA:
	msgbox LilycoveCity_Text_FatherHouse4, MSGBOX_DEFAULT
	goto LilycoveCity_EventScript_ArriveHome
LilycoveCity_EventScript_WalkB:
	affinity_add AFFINITY_FATHER, 1
	msgbox LilycoveCity_Text_FatherRoutine, MSGBOX_DEFAULT
	goto LilycoveCity_EventScript_ArriveHome
LilycoveCity_EventScript_WalkC:
	msgbox LilycoveCity_Text_FatherLongTime, MSGBOX_DEFAULT
	goto LilycoveCity_EventScript_ArriveHome
LilycoveCity_EventScript_WalkSilence:
	closemessage
	delay 30
	goto LilycoveCity_EventScript_ArriveHome

LilycoveCity_EventScript_ArriveHome:
	closemessage
	affinity_hide
	setflag FLAG_HIDE_LILYCOVE_FATHER_PORT
	setvar VAR_OPENING_STATE, OPENING_STATE_HOUSE
	warp MAP_LILYCOVE_CITY_HOUSE4, 4, 8
	waitstate
	releaseall
	end

@ Fala com o pai no porto (só se a cena for interrompida de algum modo)
LilycoveCity_EventScript_FatherPort::
	goto_if_ge VAR_OPENING_STATE, OPENING_STATE_FISHING, LilycoveCity_EventScript_FatherPier
	msgbox LilycoveCity_Text_FatherLetsGoHome, MSGBOX_NPC
	end

@ Pai trabalhando na praia, perto dos barcos de pesca (depois de sair de casa)
LilycoveCity_EventScript_FatherBeach::
	lock
	faceplayer
	affinity_show AFFINITY_FATHER
	goto_if_set FLAG_FIRST_ADOPTION_COMPLETE, LilycoveCity_EventScript_FatherBeachAfterAdoption
	msgbox LilycoveCity_Text_FatherBeach, MSGBOX_DEFAULT
	goto LilycoveCity_EventScript_FatherBeachEnd
LilycoveCity_EventScript_FatherBeachAfterAdoption:
	msgbox LilycoveCity_Text_FatherBeachAdopted, MSGBOX_DEFAULT
LilycoveCity_EventScript_FatherBeachEnd:
	closemessage
	affinity_hide
	applymovement VAR_LAST_TALKED, Common_Movement_FaceOriginalDirection
	waitmovement 0
	release
	end

LilycoveCity_Text_ShipDocked:
	.string "O navio atraca no porto de Lilycove.$"

LilycoveCity_Text_ShipAnnouncement:
	.string "ALTO-FALANTE: Chegamos ao porto de\n"
	.string "Lilycove. Boas-vindas à cidade!\p"
	.string "Desembarquem com cuidado.\n"
	.string "Obrigado por viajar conosco!$"

@ do convés do navio (y 70) até o píer (y 68)
LilycoveCity_Movement_PlayerDisembark:
	walk_up
	walk_up
	step_end

LilycoveCity_Movement_PlayerWalkUpPier:
	walk_up
	walk_up
	walk_up
	walk_up
	walk_up
	walk_up
	walk_up
	walk_up
	walk_up
	walk_up
	walk_up
	walk_up
	walk_up
	step_end

LilycoveCity_Movement_FatherApproach:
	walk_left
	walk_left
	walk_left
	face_left
	step_end

LilycoveCity_Movement_FatherWalkUp:
	face_up
	walk_up
	walk_up
	walk_up
	face_left
	step_end

LilycoveCity_Movement_PlayerFollowUp:
	delay_8
	walk_up
	walk_up
	walk_up
	face_right
	step_end

@ ----------------------------------------------------------------- textos
LilycoveCity_Text_FatherYouArrived:
	.string "PAI: Você chegou.\p"
	.string "A viagem foi tranquila?$"

LilycoveCity_Text_ChoiceTripA_M:
	.string "Foi. Obrigado por vir me buscar.$"
LilycoveCity_Text_ChoiceTripA_F:
	.string "Foi. Obrigada por vir me buscar.$"
LilycoveCity_Text_ChoiceTripB:
	.string "Demorou, mas cheguei.$"
LilycoveCity_Text_ChoiceTripC:
	.string "Achei que talvez você nem viesse.$"

LilycoveCity_Text_FatherOfCourse:
	.string "PAI: Claro.$"
LilycoveCity_Text_FatherLongTrip:
	.string "PAI: É uma viagem longa.$"
LilycoveCity_Text_FatherISaidIdBeHere:
	.string "PAI: …Eu disse que estaria aqui.$"

LilycoveCity_Text_FatherOffersHelp:
	.string "Seu pai olha para a bagagem.\p"
	.string "PAI: Quer que eu leve alguma coisa?$"

LilycoveCity_Text_ChoiceBagA:
	.string "Pode levar esta, por favor.$"
LilycoveCity_Text_ChoiceBagB:
	.string "Eu consigo carregar.$"
LilycoveCity_Text_ChoiceBagC:
	.string "Não preciso da sua ajuda.$"

LilycoveCity_Text_FatherTakesBag:
	.string "Seu pai pega uma das malas.$"
LilycoveCity_Text_FatherRespects:
	.string "PAI: Tudo bem.\p"
	.string "Seu pai segue ao seu lado.$"
LilycoveCity_Text_FatherStepsBack:
	.string "Seu pai recua um passo,\n"
	.string "sem discutir.$"

LilycoveCity_Text_FatherSawTheAd:
	.string "PAI: Vi o anúncio da temporada.\n"
	.string "A cidade inteira só fala disso.\p"
	.string "{PLAYER}: Eu me inscrevi.\p"
	.string "PAI: Você já fez isso?$"

LilycoveCity_Text_ChoiceSeasonA:
	.string "Sim. Quero construir meu caminho.$"
LilycoveCity_Text_ChoiceSeasonB:
	.string "Não vim até aqui para ficar parado.$"
LilycoveCity_Text_ChoiceSeasonC:
	.string "Não é da sua conta.$"

LilycoveCity_Text_FatherHopeYouKnow:
	.string "PAI: Só espero que saiba o quanto\n"
	.string "isso exige.$"
LilycoveCity_Text_FatherAlreadyDecided:
	.string "PAI: Você parece já ter decidido.$"
LilycoveCity_Text_FatherSameHouse:
	.string "PAI: Ainda estamos tentando aprender\n"
	.string "a viver na mesma casa.$"

LilycoveCity_Text_FatherLetsGoHome:
	.string "PAI: Vamos para casa.$"

LilycoveCity_Text_FatherHouseNotFar:
	.string "PAI: Vamos. A casa não fica longe\n"
	.string "daqui.$"

LilycoveCity_Text_ChoiceTalk:
	.string "Puxar conversa$"
LilycoveCity_Text_ChoiceSilence:
	.string "Ficar em silêncio$"

LilycoveCity_Text_WhatToAsk:
	.string "O que você diz?$"

LilycoveCity_Text_ChoiceWalkA:
	.string "Você ainda mora na mesma casa?$"
LilycoveCity_Text_ChoiceWalkB:
	.string "Como está sendo viver aqui?$"
LilycoveCity_Text_ChoiceWalkC:
	.string "Você parece diferente.$"

LilycoveCity_Text_FatherHouse4:
	.string "PAI: Na Casa 4. Não achei motivo\n"
	.string "para mudar.$"
LilycoveCity_Text_FatherRoutine:
	.string "PAI: Trabalho, contas…\n"
	.string "a rotina de sempre.$"
LilycoveCity_Text_FatherLongTime:
	.string "PAI: Faz tempo que a gente\n"
	.string "não se vê.$"

LilycoveCity_Text_FatherBeach:
	.string "PAI: Estou ajudando o pessoal\n"
	.string "dos barcos hoje.\p"
	.string "Já passou no Safari com o ticket?$"
LilycoveCity_Text_FatherBeachAdopted:
	.string "PAI: Então esse é o seu parceiro.\p"
	.string "…Cuidem bem um do outro.$"

@ ----------------------------------------------------------------------------- Bairro residencial 1
LilycoveCity_EventScript_SignH1::
	msgbox LilycoveCity_Text_SignH1, MSGBOX_SIGN
	end
LilycoveCity_EventScript_SignH2::
	msgbox LilycoveCity_Text_SignH2, MSGBOX_SIGN
	end
LilycoveCity_EventScript_SignH3::
	msgbox LilycoveCity_Text_SignH3, MSGBOX_SIGN
	end
LilycoveCity_EventScript_SignH4::
	msgbox LilycoveCity_Text_SignH4, MSGBOX_SIGN
	end
LilycoveCity_EventScript_SignH5::
	msgbox LilycoveCity_Text_SignH5, MSGBOX_SIGN
	end
LilycoveCity_EventScript_SignL1::
	msgbox LilycoveCity_Text_SignL1, MSGBOX_SIGN
	end
LilycoveCity_EventScript_SignL2::
	msgbox LilycoveCity_Text_SignL2, MSGBOX_SIGN
	end
LilycoveCity_EventScript_SignL3::
	msgbox LilycoveCity_Text_SignL3, MSGBOX_SIGN
	end
LilycoveCity_EventScript_LockedDoor::
	msgbox LilycoveCity_Text_LockedDoor, MSGBOX_SIGN
	end

LilycoveCity_Text_SignH1:
	.string "Residência Coral.$"
LilycoveCity_Text_SignH2:
	.string "EDIFÍCIO BRISA DO MAR\n"
	.string "Apartamentos 101 a 302$"
LilycoveCity_Text_SignH3:
	.string "Casa da família Ventura.$"
LilycoveCity_Text_SignH4:
	.string "EDIFÍCIO LILÁS\n"
	.string "Apartamentos 1 a 6$"
LilycoveCity_Text_SignH5:
	.string "Casa da família Neves.$"
LilycoveCity_Text_SignL1:
	.string "Casa 3.$"
LilycoveCity_Text_SignL2:
	.string "Residência Lírio.$"
LilycoveCity_Text_SignL3:
	.string "Residência Aurora.$"
LilycoveCity_Text_LockedDoor:
	.string "A porta está trancada.$"

@ --- Café Litoral (bairro residencial 1, à beira do calçadão) ---
LilycoveCity_EventScript_CafeSign::
	msgbox LilycoveCity_Text_CafeSign, MSGBOX_SIGN
	end

LilycoveCity_EventScript_CafeDoor::
	msgbox LilycoveCity_Text_CafeDoor, MSGBOX_SIGN
	end

LilycoveCity_Text_CafeSign:
	.string "CAFÉ LITORAL\n"
	.string "Café, sucos e doces à beira-mar.$"

LilycoveCity_Text_CafeDoor:
	.string "O café está lotado de coordenadores.\p"
	.string "Um aviso na porta diz:\n"
	.string "“Mesas livres no terraço!”$"

@ --- Praia / hotel ---
LilycoveCity_EventScript_BeachSign::
	msgbox LilycoveCity_Text_BeachSign, MSGBOX_SIGN
	end

LilycoveCity_Text_BeachSign:
	.string "{DOWN_ARROW} PRAIA DE LILYCOVE\n"
	.string "{RIGHT_ARROW} HOTEL COVE LILY$"

@ =============================================================================
@ Abertura — Cena 12: voltando para casa depois da adoção, perto do bairro, a
@ primeira rival da temporada (a patricinha de Sinnoh hospedada no Hotel Cove
@ Lily) passa correndo, esbarra no jogador e manda sair da frente.
@ Gatilhos: a rua acima da Loja de Departamentos em x 21 (linhas 21-24, vindo
@ da Rota 121), longe das torres do Centro de Concursos, e a frente da Casa 4
@ (41,19), para quem chegar por outro caminho. VAR_0x8008 = caso.
@ =============================================================================

LilycoveCity_EventScript_RivalBump_Street21::
	setvar VAR_0x8008, 0
	goto LilycoveCity_EventScript_RivalBump

LilycoveCity_EventScript_RivalBump_Street22::
	setvar VAR_0x8008, 1
	goto LilycoveCity_EventScript_RivalBump

LilycoveCity_EventScript_RivalBump_Street23::
	setvar VAR_0x8008, 2
	goto LilycoveCity_EventScript_RivalBump

LilycoveCity_EventScript_RivalBump_Street24::
	setvar VAR_0x8008, 3
	goto LilycoveCity_EventScript_RivalBump

LilycoveCity_EventScript_RivalBump_Door::
	setvar VAR_0x8008, 4
	goto LilycoveCity_EventScript_RivalBump

LilycoveCity_EventScript_RivalBump::
	lockall
	getplayerxy VAR_TEMP_2, VAR_TEMP_3
	copyvar VAR_TEMP_4, VAR_TEMP_2
	addvar VAR_TEMP_4, 11
	call_if_eq VAR_0x8008, 1, LilycoveCity_EventScript_RivalBumpRowBelow
	setobjectxyperm LOCALID_LILYCOVE_SINNOH_RIVAL, VAR_TEMP_4, VAR_TEMP_3
	addobject LOCALID_LILYCOVE_SINNOH_RIVAL
	msgbox LilycoveCity_Text_RivalOffscreen, MSGBOX_DEFAULT
	closemessage
	applymovement LOCALID_PLAYER, Common_Movement_FaceRight
	waitmovement 0
	applymovement LOCALID_LILYCOVE_SINNOH_RIVAL, LilycoveCity_Movement_RivalRunsIn
	waitmovement 0
	playse SE_WALL_HIT
	call_if_eq VAR_0x8008, 0, LilycoveCity_EventScript_RivalBumpKnock_Street21
	call_if_eq VAR_0x8008, 1, LilycoveCity_EventScript_RivalBumpKnock_Street22
	call_if_eq VAR_0x8008, 2, LilycoveCity_EventScript_RivalBumpKnock_Street23
	call_if_eq VAR_0x8008, 3, LilycoveCity_EventScript_RivalBumpKnock_Street24
	call_if_eq VAR_0x8008, 4, LilycoveCity_EventScript_RivalBumpKnock_Door
	waitmovement 0
	applymovement LOCALID_PLAYER, Common_Movement_ExclamationMark
	waitmovement 0
	msgbox LilycoveCity_Text_RivalBump, MSGBOX_DEFAULT
	bufferspeciesname STR_VAR_1, VAR_ADOPTED_SPECIES
	msgbox LilycoveCity_Text_RivalSeesPartner, MSGBOX_DEFAULT
	msgbox LilycoveCity_Text_RivalIntro, MSGBOX_DEFAULT
	closemessage
	call_if_eq VAR_0x8008, 0, LilycoveCity_EventScript_RivalBumpExit_Street21
	call_if_eq VAR_0x8008, 1, LilycoveCity_EventScript_RivalBumpExit_Street22
	call_if_eq VAR_0x8008, 2, LilycoveCity_EventScript_RivalBumpExit_Street23
	call_if_eq VAR_0x8008, 3, LilycoveCity_EventScript_RivalBumpExit_Street24
	call_if_eq VAR_0x8008, 4, LilycoveCity_EventScript_RivalBumpExit_Door
	waitmovement 0
	removeobject LOCALID_LILYCOVE_SINNOH_RIVAL
	msgbox LilycoveCity_Text_PlayerAfterRival, MSGBOX_DEFAULT
	closemessage
	setvar VAR_OPENING_STATE, OPENING_STATE_RIVAL_MET
	setflag FLAG_HIDE_LILYCOVE_FATHER_BEACH
	clearflag FLAG_HIDE_HOUSE4_FATHER
	releaseall
	end

@ na linha 22 a rua é fechada a leste: ela vem pela linha de baixo
LilycoveCity_EventScript_RivalBumpRowBelow::
	addvar VAR_TEMP_3, 1
	return

LilycoveCity_EventScript_RivalBumpKnock_Street21::
	applymovement LOCALID_PLAYER, LilycoveCity_Movement_PlayerKnockedDown
	applymovement LOCALID_LILYCOVE_SINNOH_RIVAL, LilycoveCity_Movement_RivalStops_Street21
	return

LilycoveCity_EventScript_RivalBumpExit_Street21::
	applymovement LOCALID_LILYCOVE_SINNOH_RIVAL, LilycoveCity_Movement_RivalRunsOff_Street21
	return

LilycoveCity_Movement_RivalStops_Street21:
	walk_left
	face_down
	step_end

LilycoveCity_Movement_RivalRunsOff_Street21:
	walk_fast_left
	walk_fast_left
	walk_fast_left
	walk_fast_left
	walk_fast_left
	walk_fast_left
	walk_fast_left
	walk_fast_left
	step_end

LilycoveCity_EventScript_RivalBumpKnock_Street22::
	applymovement LOCALID_PLAYER, LilycoveCity_Movement_PlayerKnockedUp
	applymovement LOCALID_LILYCOVE_SINNOH_RIVAL, LilycoveCity_Movement_RivalStops_Street22
	return

LilycoveCity_EventScript_RivalBumpExit_Street22::
	applymovement LOCALID_LILYCOVE_SINNOH_RIVAL, LilycoveCity_Movement_RivalRunsOff_Street22
	return

LilycoveCity_Movement_RivalStops_Street22:
	walk_left
	walk_up
	face_up
	step_end

LilycoveCity_Movement_RivalRunsOff_Street22:
	walk_fast_down
	walk_fast_left
	walk_fast_left
	walk_fast_left
	walk_fast_left
	walk_fast_left
	walk_fast_left
	walk_fast_left
	walk_fast_left
	step_end

LilycoveCity_EventScript_RivalBumpKnock_Street23::
	applymovement LOCALID_PLAYER, LilycoveCity_Movement_PlayerKnockedUp
	applymovement LOCALID_LILYCOVE_SINNOH_RIVAL, LilycoveCity_Movement_RivalStops_Street23
	return

LilycoveCity_EventScript_RivalBumpExit_Street23::
	applymovement LOCALID_LILYCOVE_SINNOH_RIVAL, LilycoveCity_Movement_RivalRunsOff_Street23
	return

LilycoveCity_Movement_RivalStops_Street23:
	walk_left
	face_up
	step_end

LilycoveCity_Movement_RivalRunsOff_Street23:
	walk_fast_left
	walk_fast_left
	walk_fast_left
	walk_fast_left
	walk_fast_left
	walk_fast_left
	walk_fast_left
	walk_fast_left
	step_end

LilycoveCity_EventScript_RivalBumpKnock_Street24::
	applymovement LOCALID_PLAYER, LilycoveCity_Movement_PlayerKnockedUp
	applymovement LOCALID_LILYCOVE_SINNOH_RIVAL, LilycoveCity_Movement_RivalStops_Street24
	return

LilycoveCity_EventScript_RivalBumpExit_Street24::
	applymovement LOCALID_LILYCOVE_SINNOH_RIVAL, LilycoveCity_Movement_RivalRunsOff_Street24
	return

LilycoveCity_Movement_RivalStops_Street24:
	walk_left
	face_up
	step_end

LilycoveCity_Movement_RivalRunsOff_Street24:
	walk_fast_left
	walk_fast_left
	walk_fast_left
	walk_fast_left
	walk_fast_left
	walk_fast_left
	walk_fast_left
	walk_fast_left
	step_end

LilycoveCity_EventScript_RivalBumpKnock_Door::
	applymovement LOCALID_PLAYER, LilycoveCity_Movement_PlayerKnockedDown
	applymovement LOCALID_LILYCOVE_SINNOH_RIVAL, LilycoveCity_Movement_RivalStops_Door
	return

LilycoveCity_EventScript_RivalBumpExit_Door::
	applymovement LOCALID_LILYCOVE_SINNOH_RIVAL, LilycoveCity_Movement_RivalRunsOff_Door
	return

LilycoveCity_Movement_RivalStops_Door:
	walk_left
	face_down
	step_end

LilycoveCity_Movement_RivalRunsOff_Door:
	walk_fast_left
	walk_fast_left
	walk_fast_left
	walk_fast_left
	walk_fast_left
	walk_fast_left
	walk_fast_left
	walk_fast_left
	step_end

@ empurrado para o lado, ainda olhando para a rival
LilycoveCity_Movement_PlayerKnockedUp:
	lock_facing_direction
	walk_fast_up
	unlock_facing_direction
	face_down
	step_end

@ empurrado para o lado, ainda olhando para a rival
LilycoveCity_Movement_PlayerKnockedDown:
	lock_facing_direction
	walk_fast_down
	unlock_facing_direction
	face_up
	step_end

LilycoveCity_Movement_RivalRunsIn:
	walk_fast_left
	walk_fast_left
	walk_fast_left
	walk_fast_left
	walk_fast_left
	walk_fast_left
	walk_fast_left
	walk_fast_left
	walk_fast_left
	walk_fast_left
	step_end

@ A rival fica escondida (FLAG_HIDE_LILYCOVE_CITY_RIVAL) fora das cenas.
LilycoveCity_EventScript_SinnohRival::
	msgbox LilycoveCity_Text_RivalNoTime, MSGBOX_NPC
	end

LilycoveCity_Text_RivalOffscreen:
	.string "???: Sai da frente! Sai da frente!$"

LilycoveCity_Text_RivalBump:
	.string "???: Ai! Você não ouviu, não?\n"
	.string "Eu falei pra sair da frente!\p"
	.string "Quase amassou meu vestido novo.\n"
	.string "Sabe quanto custa um tecido de\l"
	.string "Jubilife? Claro que não sabe.$"

LilycoveCity_Text_RivalSeesPartner:
	.string "???: …Hm? Esse {STR_VAR_1} é seu?\p"
	.string "Então você também se inscreveu na\n"
	.string "temporada. Que fofo.\p"
	.string "Pena que só fofura não ganha\n"
	.string "concurso.$"

LilycoveCity_Text_RivalIntro:
	.string "???: Eu vim de Sinnoh só pra levar\n"
	.string "o título desta temporada.\p"
	.string "Estou hospedada no Hotel Cove Lily…\n"
	.string "na cobertura, é claro.\p"
	.string "Se a gente se cruzar no palco, tenta\n"
	.string "não tropeçar, tá?\p"
	.string "Agora, com licença.\n"
	.string "Eu tenho hora marcada!$"

LilycoveCity_Text_PlayerAfterRival:
	.string "Ela sumiu na avenida tão rápido\n"
	.string "quanto apareceu.\p"
	.string "…Quem ela pensa que é?$"

LilycoveCity_Text_RivalNoTime:
	.string "???: Agora não! Estou atrasada!$"

@ =============================================================================
@ Pesca para ganhar dinheiro (depois da Cena 13, em casa)
@ * Barraquinha do bairro: vendedora de iscas (cada isca atrai um tipo de Pokémon).
@ * Píer: o peixeiro compra os Pokémon pescados (src/fishing_trade.c); o pai trabalha
@   ali do lado e comenta cada venda. Espécie vendida pela primeira vez: afinidade +2.
@ =============================================================================
LilycoveCity_EventScript_BaitVendor::
	lock
	faceplayer
	gettimeofday
	goto_if_ge VAR_0x8000, 2, LilycoveCity_EventScript_BaitVendorClosed  @ 2 = TIME_EVENING, 3 = TIME_NIGHT
	msgbox LilycoveCity_Text_BaitVendorHello, MSGBOX_DEFAULT
	pokemart LilycoveCity_Pokemart_Baits
	msgbox LilycoveCity_Text_BaitVendorBye, MSGBOX_DEFAULT
	release
	end

@ the stall closes in the evening and at night
LilycoveCity_EventScript_BaitVendorClosed::
	msgbox LilycoveCity_Text_BaitVendorClosed, MSGBOX_DEFAULT
	release
	end

	.align 2
LilycoveCity_Pokemart_Baits:
	.2byte ITEM_BAIT_COMMON
	.2byte ITEM_BAIT_SEAWEED
	.2byte ITEM_BAIT_SPICY
	.2byte ITEM_BAIT_SHINY
	pokemartlistend

LilycoveCity_EventScript_Fishmonger::
	lock
	faceplayer
	gettimeofday
	goto_if_ge VAR_0x8000, 2, LilycoveCity_EventScript_FishmongerNight  @ 2 = TIME_EVENING, 3 = TIME_NIGHT
	msgbox LilycoveCity_Text_FishmongerHello, MSGBOX_YESNO
LilycoveCity_EventScript_FishmongerAnswer::
	goto_if_eq VAR_RESULT, NO, LilycoveCity_EventScript_FishmongerNo
	msgbox LilycoveCity_Text_FishmongerWhich, MSGBOX_DEFAULT
	special ChoosePartyMon
	waitstate
	goto_if_ge VAR_0x8004, PARTY_SIZE, LilycoveCity_EventScript_FishmongerNo
	special FishmongerAppraise
	switch VAR_RESULT
	case 1, LilycoveCity_EventScript_FishmongerNotFish
	case 2, LilycoveCity_EventScript_FishmongerLastMon
	case 3, LilycoveCity_EventScript_FishmongerEgg
	showmoneybox 0, 0
	msgbox LilycoveCity_Text_FishmongerOffer, MSGBOX_YESNO
	goto_if_eq VAR_RESULT, NO, LilycoveCity_EventScript_FishmongerNoMoney
	special FishmongerSell
	copyvar VAR_0x8005, VAR_RESULT
	playse SE_SHOP
	updatemoneybox
	msgbox LilycoveCity_Text_FishmongerThanks, MSGBOX_DEFAULT
	hidemoneybox
	goto_if_lt VAR_OPENING_STATE, OPENING_STATE_FISHING, LilycoveCity_EventScript_FishmongerEnd
	@ o pai, trabalhando ali do lado, comenta a venda
	closemessage
	applymovement LOCALID_LILYCOVE_FATHER, Common_Movement_FacePlayer
	waitmovement 0
	affinity_show AFFINITY_FATHER
	goto_if_eq VAR_0x8005, FALSE, LilycoveCity_EventScript_FatherSaleAgain
	msgbox LilycoveCity_Text_FatherSaleNew, MSGBOX_DEFAULT
	affinity_add AFFINITY_FATHER, 2
	goto LilycoveCity_EventScript_FatherSaleEnd
LilycoveCity_EventScript_FatherSaleAgain:
	msgbox LilycoveCity_Text_FatherSaleAgain, MSGBOX_DEFAULT
LilycoveCity_EventScript_FatherSaleEnd:
	closemessage
	affinity_hide
	applymovement LOCALID_LILYCOVE_FATHER, Common_Movement_FaceLeft
	waitmovement 0
	release
	end
LilycoveCity_EventScript_FishmongerNoMoney:
	hidemoneybox
LilycoveCity_EventScript_FishmongerNo:
	msgbox LilycoveCity_Text_FishmongerComeBack, MSGBOX_DEFAULT
LilycoveCity_EventScript_FishmongerEnd:
	release
	end
LilycoveCity_EventScript_FishmongerNotFish:
	msgbox LilycoveCity_Text_FishmongerNotFish, MSGBOX_DEFAULT
	release
	end
LilycoveCity_EventScript_FishmongerLastMon:
	msgbox LilycoveCity_Text_FishmongerLastMon, MSGBOX_DEFAULT
	release
	end
LilycoveCity_EventScript_FishmongerEgg:
	msgbox LilycoveCity_Text_FishmongerEgg, MSGBOX_DEFAULT
	release
	end

LilycoveCity_EventScript_FatherPier::
	lock
	faceplayer
	affinity_show AFFINITY_FATHER
	gettimeofday
	goto_if_ge VAR_0x8000, 2, LilycoveCity_EventScript_FatherPierNight  @ 2 = TIME_EVENING
	msgbox LilycoveCity_Text_FatherPier, MSGBOX_DEFAULT
LilycoveCity_EventScript_FatherPierEnd::
	closemessage
	affinity_hide
	applymovement VAR_LAST_TALKED, Common_Movement_FaceOriginalDirection
	waitmovement 0
	release
	end

LilycoveCity_EventScript_FishmongerNight::
	msgbox LilycoveCity_Text_FishmongerHelloNight, MSGBOX_YESNO
	goto LilycoveCity_EventScript_FishmongerAnswer

LilycoveCity_EventScript_FatherPierNight::
	msgbox LilycoveCity_Text_FatherPierNight, MSGBOX_DEFAULT
	goto LilycoveCity_EventScript_FatherPierEnd

LilycoveCity_Text_BaitVendorClosed:
	.string "VENDEDORA: Ih, já fechei a barraca\n"
	.string "por hoje.\p"
	.string "Volte de manhã, que tem isca\n"
	.string "fresquinha!$"

LilycoveCity_Text_FishmongerHelloNight:
	.string "SEU TIÃO: Pescando de noite? Assim\n"
	.string "que eu gosto!\p"
	.string "À noite aparecem uns Pokémon que\n"
	.string "de dia não dão as caras.\p"
	.string "Tem algum para mim?$"

LilycoveCity_Text_FatherPierNight:
	.string "PAI: Já escureceu, hein?\p"
	.string "De noite outros Pokémon mordem a\n"
	.string "isca. Com a Brilhante já vi até\l"
	.string "Staryu por aqui.\p"
	.string "Só não volta muito tarde pra casa.$"

LilycoveCity_Text_Man3Night:
	.string "As luzes do Centro de Concursos\n"
	.string "ficam lindas à noite.\p"
	.string "Dizem que os coordenadores ensaiam\n"
	.string "até de madrugada.$"

LilycoveCity_Text_RichBoyNight:
	.string "Em Kanto as noites são barulhentas.\p"
	.string "Aqui só se escuta o mar.\n"
	.string "Que paz…$"

LilycoveCity_Text_Man2Night:
	.string "O museu já fechou, que pena.\p"
	.string "Mas aquelas janelas acesas de noite\n"
	.string "já são uma obra de arte.$"

LilycoveCity_Text_Sailor1Night:
	.string "De noite o mar fica calmo.\p"
	.string "Bom pra pescar, se você tiver\n"
	.string "paciência.$"

LilycoveCity_Text_FatManNight:
	.string "Já é hora do jantar?\p"
	.string "Esse cheiro de peixe frito vindo\n"
	.string "do píer está me matando…$"

LilycoveCity_Text_BaitVendorHello:
	.string "VENDEDORA: Iscas fresquinhas!\n"
	.string "Cada uma atrai um tipo de Pokémon.\p"
	.string "Use a isca pela bolsa para prender\n"
	.string "no anzol, depois é só pescar!$"

LilycoveCity_Text_BaitVendorBye:
	.string "VENDEDORA: Boa pescaria!$"

LilycoveCity_Text_FishmongerHello:
	.string "SEU TIÃO: Opa! Eu compro Pokémon\n"
	.string "pescados para os viveiros da\l"
	.string "cooperativa. Lá eles são bem\l"
	.string "cuidados, pode confiar.\p"
	.string "Tem algum para mim?$"

LilycoveCity_Text_FishmongerWhich:
	.string "SEU TIÃO: Qual deles?$"

LilycoveCity_Text_FishmongerOffer:
	.string "SEU TIÃO: Um {STR_VAR_3}! Pago\n"
	.string "¥{STR_VAR_2} por ele. Fechado?$"

LilycoveCity_Text_FishmongerThanks:
	.string "SEU TIÃO: Negócio fechado!\n"
	.string "Ele vai ficar bem lá no viveiro.$"

LilycoveCity_Text_FishmongerComeBack:
	.string "SEU TIÃO: Tudo bem. Volte quando\n"
	.string "tiver pescado alguma coisa!$"

LilycoveCity_Text_FishmongerNotFish:
	.string "SEU TIÃO: {STR_VAR_3}? Esse aí não é\n"
	.string "Pokémon de pesca, não.\p"
	.string "Eu só compro o que vem do anzol.$"

LilycoveCity_Text_FishmongerLastMon:
	.string "SEU TIÃO: E você vai andar por aí\n"
	.string "sem nenhum Pokémon? Nada disso!$"

LilycoveCity_Text_FishmongerEgg:
	.string "SEU TIÃO: Um Ovo? Isso eu não\n"
	.string "compro, não.$"

LilycoveCity_Text_FatherSaleNew:
	.string "PAI: Um {STR_VAR_3}? Esse eu nunca\n"
	.string "tinha visto você pescar.\p"
	.string "…Você leva jeito, sabia?$"

LilycoveCity_Text_FatherSaleAgain:
	.string "PAI: Mais um {STR_VAR_3}, é?\n"
	.string "Tente outra isca, pra variar.$"

LilycoveCity_Text_FatherPier:
	.string "PAI: Pescou alguma coisa?\n"
	.string "O Seu Tião paga bem.\p"
	.string "A Isca Comum atrai Magikarp, a de\n"
	.string "Algas pega Lotad, a Picante atrai os\l"
	.string "mais bravos e a Brilhante, os mais\l"
	.string "bonitos.$"
