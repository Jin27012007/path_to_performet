Route121_SafariZoneEntrance_MapScripts::
	map_script MAP_SCRIPT_ON_FRAME_TABLE, Route121_SafariZoneEntrance_OnFrame
	.byte 0

Route121_SafariZoneEntrance_OnFrame:
	map_script_2 VAR_SAFARI_ZONE_STATE, 1, Route121_SafariZoneEntrance_EventScript_ExitSafariZone
	map_script_2 VAR_OPENING_STATE, OPENING_STATE_FREE, Route121_SafariZoneEntrance_EventScript_AdoptionReception
	.2byte 0

Route121_SafariZoneEntrance_EventScript_ExitSafariZone::
	lockall
	applymovement LOCALID_PLAYER, Route121_SafariZoneEntrance_Movement_ExitSafariZone
	waitmovement 0
	setvar VAR_SAFARI_ZONE_STATE, 0
	releaseall
	end

Route121_SafariZoneEntrance_Movement_ExitSafariZone:
	walk_up
	walk_right
	walk_right
	walk_right
	walk_right
	walk_right
	walk_right
	walk_right
	step_end

Route121_SafariZoneEntrance_EventScript_WelcomeAttendant::
	goto_if_eq VAR_OPENING_STATE, OPENING_STATE_SAFARI_TICKET, Route121_SafariZoneEntrance_EventScript_ReceptionistPenIsLeft
	goto_if_eq VAR_OPENING_STATE, OPENING_STATE_ADOPTION_PEN, Route121_SafariZoneEntrance_EventScript_ReceptionistPenIsLeft
	msgbox Route121_SafariZoneEntrance_Text_WelcomeToSafariZone, MSGBOX_NPC
	end

Route121_SafariZoneEntrance_EventScript_ReceptionistPenIsLeft::
	msgbox Route121_SafariZoneEntrance_Text_PenIsThroughTheLeftDoor, MSGBOX_NPC
	end

Route121_SafariZoneEntrance_EventScript_InfoAttendant::
	lock
	faceplayer
	msgbox Route121_SafariZoneEntrance_Text_WelcomeFirstTime, MSGBOX_YESNO
	goto_if_eq VAR_RESULT, YES, Route121_SafariZoneEntrance_EventScript_FirstTimeInfo
	msgbox Route121_SafariZoneEntrance_Text_ComeInAndEnjoy, MSGBOX_DEFAULT
	release
	end

Route121_SafariZoneEntrance_EventScript_FirstTimeInfo::
	msgbox Route121_SafariZoneEntrance_Text_FirstTimeInfo, MSGBOX_DEFAULT
	release
	end

Route121_SafariZoneEntrance_EventScript_EntranceCounterTrigger::
	lockall
	applymovement LOCALID_PLAYER, Common_Movement_WalkInPlaceFasterUp
	waitmovement 0
	goto_if_lt VAR_OPENING_STATE, OPENING_STATE_ADOPTED, Route121_SafariZoneEntrance_EventScript_CounterNoPartnerYet
	showmoneybox 0, 0
	msgbox Route121_SafariZoneEntrance_Text_WouldYouLikeToPlay, MSGBOX_YESNO
	goto_if_eq VAR_RESULT, YES, Route121_SafariZoneEntrance_EventScript_TryEnterSafariZone
	msgbox Route121_SafariZoneEntrance_Text_PlayAnotherTime, MSGBOX_DEFAULT
	goto Route121_SafariZoneEntrance_EventScript_MovePlayerBackFromCounter
	end

Route121_SafariZoneEntrance_EventScript_TryEnterSafariZone::
	checkitem ITEM_POKEBLOCK_CASE
	goto_if_eq VAR_RESULT, 0, Route121_SafariZoneEntrance_EventScript_NoPokeblockCase
	call Route121_SafariZoneEntrance_EventScript_CheckHasRoomForPokemon
	checkmoney 500
	goto_if_eq VAR_RESULT, 0, Route121_SafariZoneEntrance_EventScript_NotEnoughMoney
	playse SE_SHOP
	msgbox Route121_SafariZoneEntrance_Text_ThatWillBe500Please, MSGBOX_DEFAULT
	removemoney 500
	updatemoneybox
	msgbox Route121_SafariZoneEntrance_Text_HereAreYourSafariBalls, MSGBOX_DEFAULT
	playfanfare MUS_OBTAIN_ITEM
	message Route121_SafariZoneEntrance_Text_Received30SafariBalls
	waitfanfare
	msgbox Route121_SafariZoneEntrance_Text_PleaseEnjoyYourself, MSGBOX_DEFAULT
	closemessage
	hidemoneybox
	applymovement LOCALID_PLAYER, Route121_SafariZoneEntrance_Movement_EnterSafariZone
	waitmovement 0
	special EnterSafariMode
	setvar VAR_SAFARI_ZONE_STATE, 2
	clearflag FLAG_GOOD_LUCK_SAFARI_ZONE
	warp MAP_SAFARI_ZONE_SOUTH, 32, 33
	waitstate
	end

Route121_SafariZoneEntrance_EventScript_CheckHasRoomForPokemon::
	getpartysize
	goto_if_ne VAR_RESULT, PARTY_SIZE, Route121_SafariZoneEntrance_EventScript_HasRoomForPokemon
	specialvar VAR_RESULT, ScriptCheckFreePokemonStorageSpace
	goto_if_eq VAR_RESULT, 1, Route121_SafariZoneEntrance_EventScript_HasRoomForPokemon
	msgbox Route121_SafariZoneEntrance_Text_PCIsFull, MSGBOX_DEFAULT
	goto Route121_SafariZoneEntrance_EventScript_MovePlayerBackFromCounter
	end

Route121_SafariZoneEntrance_EventScript_HasRoomForPokemon::
	return

Route121_SafariZoneEntrance_EventScript_NoPokeblockCase::
	msgbox Route121_SafariZoneEntrance_Text_YouNeedPokeblockCase, MSGBOX_DEFAULT
	goto Route121_SafariZoneEntrance_EventScript_MovePlayerBackFromCounter
	end

Route121_SafariZoneEntrance_EventScript_NotEnoughMoney::
	msgbox Route121_SafariZoneEntrance_Text_NotEnoughMoney, MSGBOX_DEFAULT
	goto Route121_SafariZoneEntrance_EventScript_MovePlayerBackFromCounter
	end

Route121_SafariZoneEntrance_EventScript_MovePlayerBackFromCounter::
	closemessage
	hidemoneybox
	applymovement LOCALID_PLAYER, Route121_SafariZoneEntrance_Movement_BackAwayFromCounter
	waitmovement 0
	releaseall
	end

Route121_SafariZoneEntrance_Movement_BackAwayFromCounter:
	walk_right
	step_end

Route121_SafariZoneEntrance_Movement_EnterSafariZone:
	walk_left
	walk_left
	walk_left
	walk_left
	walk_left
	walk_left
	walk_down
	delay_16
	step_end

Route121_SafariZoneEntrance_EventScript_TrainerTipSign::
	msgbox Route121_SafariZoneEntrance_Text_TrainerTip, MSGBOX_SIGN
	end


@ =============================================================================
@ Abertura — Cena 10: recepção do Safari (o jogador chega da Rota 121 com o
@ Ticket de Adoção, presente de aniversário do pai) e passagem para o cercado.
@ =============================================================================

Route121_SafariZoneEntrance_EventScript_AdoptionReception::
	lockall
	playse SE_PIN
	applymovement LOCALID_SAFARI_RECEPTIONIST, Common_Movement_ExclamationMark
	waitmovement 0
	applymovement LOCALID_SAFARI_RECEPTIONIST, Common_Movement_Delay48
	waitmovement 0
	msgbox Route121_SafariZoneEntrance_Text_ReceptionistCallsPlayer, MSGBOX_DEFAULT
	closemessage
	getplayerxy VAR_TEMP_2, VAR_TEMP_3
	call_if_eq VAR_TEMP_2, 14, Route121_SafariZoneEntrance_EventScript_WalkToReceptionFromLeft
	call_if_ne VAR_TEMP_2, 14, Route121_SafariZoneEntrance_EventScript_WalkToReception
	applymovement LOCALID_SAFARI_RECEPTIONIST, Common_Movement_FaceLeft
	waitmovement 0
	msgbox Route121_SafariZoneEntrance_Text_ReceptionistAsksTicket, MSGBOX_DEFAULT
	playse SE_SELECT
	msgbox Route121_SafariZoneEntrance_Text_PlayerShowsTicket, MSGBOX_DEFAULT
	msgbox Route121_SafariZoneEntrance_Text_ReceptionistChecksTicket, MSGBOX_DEFAULT
	msgbox Route121_SafariZoneEntrance_Text_ReceptionistExplainsPen, MSGBOX_DEFAULT
	setvar VAR_OPENING_STATE, OPENING_STATE_SAFARI_TICKET
	releaseall
	end

Route121_SafariZoneEntrance_EventScript_WalkToReceptionFromLeft::
	applymovement LOCALID_PLAYER, Route121_SafariZoneEntrance_Movement_ToReceptionFromLeft
	waitmovement 0
	return

Route121_SafariZoneEntrance_EventScript_WalkToReception::
	applymovement LOCALID_PLAYER, Route121_SafariZoneEntrance_Movement_ToReception
	waitmovement 0
	return

Route121_SafariZoneEntrance_Movement_ToReceptionFromLeft:
	walk_up
	walk_up
	walk_up
	walk_right
	walk_up
	face_right
	step_end

Route121_SafariZoneEntrance_Movement_ToReception:
	walk_up
	walk_up
	walk_up
	walk_up
	face_right
	step_end

Route121_SafariZoneEntrance_EventScript_ToAdoptionPen::
	lockall
	playse SE_EXIT
	warp MAP_SAFARI_ZONE_ADOPTION_PEN, 0
	waitstate
	releaseall
	end

@ Antes de adotar, o atendente do balcão deixa passar e leva o jogador ao cercado.
Route121_SafariZoneEntrance_EventScript_CounterNoPartnerYet::
	msgbox Route121_SafariZoneEntrance_Text_CounterGoToPen, MSGBOX_DEFAULT
	closemessage
	applymovement LOCALID_PLAYER, Route121_SafariZoneEntrance_Movement_EnterSafariZone
	waitmovement 0
	goto Route121_SafariZoneEntrance_EventScript_ToAdoptionPen

Route121_SafariZoneEntrance_Text_ReceptionistCallsPlayer:
	.string "RECEPCIONISTA: Ah, olá!\n"
	.string "Você veio pelo programa de adoção?\p"
	.string "Venha até o balcão, por favor!$"

Route121_SafariZoneEntrance_Text_ReceptionistAsksTicket:
	.string "RECEPCIONISTA: Boas-vindas ao Safari\n"
	.string "de Hoenn!\p"
	.string "Antes de tudo, posso ver o seu\n"
	.string "Ticket de Adoção?$"

Route121_SafariZoneEntrance_Text_PlayerShowsTicket:
	.string "{PLAYER} mostrou o\n"
	.string "Ticket de Adoção.$"

Route121_SafariZoneEntrance_Text_ReceptionistChecksTicket:
	.string "RECEPCIONISTA: Hum… Está tudo certo!\p"
	.string "Aqui diz que ele foi comprado\n"
	.string "como presente de aniversário.\p"
	.string "Então, feliz aniversário!\n"
	.string "Que presente bonito, hein?$"

Route121_SafariZoneEntrance_Text_ReceptionistExplainsPen:
	.string "RECEPCIONISTA: Funciona assim: no\n"
	.string "nosso Cercado de Adoção vivem\l"
	.string "Pokémon que nasceram aqui no Safari.\p"
	.string "Eles estão acostumados com gente\n"
	.string "e com plateia, e ficam soltos lá.\p"
	.string "Converse com eles com calma. O ticket\n"
	.string "vale um Pokémon, então escolha\l"
	.string "com o coração!\p"
	.string "O cercado fica pela porta da\n"
	.string "esquerda. A cuidadora está\l"
	.string "esperando você lá.$"

Route121_SafariZoneEntrance_Text_PenIsThroughTheLeftDoor:
	.string "RECEPCIONISTA: O Cercado de Adoção\n"
	.string "fica pela porta da esquerda!\p"
	.string "A cuidadora está esperando você.$"

Route121_SafariZoneEntrance_Text_CounterGoToPen:
	.string "ATENDENTE: Você é do programa de\n"
	.string "adoção, não é? Pode passar!\p"
	.string "O Cercado de Adoção fica pela porta\n"
	.string "da esquerda.$"
