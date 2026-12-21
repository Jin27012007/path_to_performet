@ =============================================================================
@ Abertura — Cena 11: Cercado de Adoção, atrás do prédio do Safari (o jogador
@ sai pela porta dos fundos da recepção). Seis Pokémon de concurso
@ andam soltos no cercado (sprites de overworld da espécie); o jogador conversa
@ com eles e adota um com o Ticket de Adoção.
@ =============================================================================

SafariZone_AdoptionPen_MapScripts::
	map_script MAP_SCRIPT_ON_TRANSITION, SafariZone_AdoptionPen_OnTransition
	map_script MAP_SCRIPT_ON_FRAME_TABLE, SafariZone_AdoptionPen_OnFrame
	.byte 0

SafariZone_AdoptionPen_OnTransition:
	call_if_ge VAR_OPENING_STATE, OPENING_STATE_ADOPTION_PEN, SafariZone_AdoptionPen_EventScript_CaretakerAtGate
	end

SafariZone_AdoptionPen_EventScript_CaretakerAtGate::
	setobjectxyperm LOCALID_PEN_CARETAKER, 12, 11
	setobjectmovementtype LOCALID_PEN_CARETAKER, MOVEMENT_TYPE_FACE_LEFT
	return

SafariZone_AdoptionPen_OnFrame:
	map_script_2 VAR_OPENING_STATE, OPENING_STATE_SAFARI_TICKET, SafariZone_AdoptionPen_EventScript_CaretakerWelcome
	.2byte 0

SafariZone_AdoptionPen_EventScript_CaretakerWelcome::
	lockall
	applymovement LOCALID_PEN_CARETAKER, Common_Movement_WalkInPlaceFasterLeft
	waitmovement 0
	applymovement LOCALID_PEN_CARETAKER, SafariZone_AdoptionPen_Movement_CaretakerToPlayer
	waitmovement 0
	applymovement LOCALID_PLAYER, Common_Movement_FaceRight
	waitmovement 0
	msgbox SafariZone_AdoptionPen_Text_CaretakerWelcome, MSGBOX_DEFAULT
	closemessage
	applymovement LOCALID_PEN_CARETAKER, SafariZone_AdoptionPen_Movement_CaretakerToGate
	waitmovement 0
	call SafariZone_AdoptionPen_EventScript_CaretakerAtGate
	setvar VAR_OPENING_STATE, OPENING_STATE_ADOPTION_PEN
	releaseall
	end

SafariZone_AdoptionPen_Movement_CaretakerToPlayer:
	walk_left
	step_end

SafariZone_AdoptionPen_Movement_CaretakerToGate:
	walk_left
	walk_left
	walk_left
	walk_left
	walk_up
	walk_up
	walk_up
	walk_up
	walk_up
	walk_up
	walk_up
	walk_left
	face_left
	step_end

SafariZone_AdoptionPen_EventScript_Caretaker::
	lock
	faceplayer
	goto_if_ge VAR_OPENING_STATE, OPENING_STATE_ADOPTED, SafariZone_AdoptionPen_EventScript_CaretakerAfter
	msgbox SafariZone_AdoptionPen_Text_CaretakerHint, MSGBOX_DEFAULT
	release
	end

SafariZone_AdoptionPen_EventScript_CaretakerAfter::
	msgbox SafariZone_AdoptionPen_Text_CaretakerAfter, MSGBOX_DEFAULT
	release
	end

@ Antes de adotar, a porta do prédio (volta à recepção) fica bloqueada.
SafariZone_AdoptionPen_EventScript_NotYet::
	lockall
	msgbox SafariZone_AdoptionPen_Text_NotYet, MSGBOX_DEFAULT
	closemessage
	applymovement LOCALID_PLAYER, SafariZone_AdoptionPen_Movement_StepBack
	waitmovement 0
	releaseall
	end

SafariZone_AdoptionPen_Movement_StepBack:
	walk_down
	step_end

SafariZone_AdoptionPen_EventScript_Sign::
	msgbox SafariZone_AdoptionPen_Text_Sign, MSGBOX_SIGN
	end

SafariZone_AdoptionPen_EventScript_Skitty::
	lock
	faceplayer
	playmoncry SPECIES_SKITTY, CRY_MODE_NORMAL
	msgbox SafariZone_AdoptionPen_Text_Skitty, MSGBOX_DEFAULT
	waitmoncry
	goto_if_ge VAR_OPENING_STATE, OPENING_STATE_ADOPTED, SafariZone_AdoptionPen_EventScript_AlreadyHasPartner
	setvar VAR_0x8006, SPECIES_SKITTY
	setvar VAR_0x8007, LOCALID_ADOPT_SKITTY
	call SafariZone_AdoptionPen_EventScript_AskAdopt
	goto_if_eq VAR_RESULT, NO, SafariZone_AdoptionPen_EventScript_NotThisOne
	setflag FLAG_HIDE_ADOPT_SKITTY
	goto SafariZone_AdoptionPen_EventScript_Adopt

SafariZone_AdoptionPen_EventScript_Ralts::
	lock
	faceplayer
	playmoncry SPECIES_RALTS, CRY_MODE_NORMAL
	msgbox SafariZone_AdoptionPen_Text_Ralts, MSGBOX_DEFAULT
	waitmoncry
	goto_if_ge VAR_OPENING_STATE, OPENING_STATE_ADOPTED, SafariZone_AdoptionPen_EventScript_AlreadyHasPartner
	setvar VAR_0x8006, SPECIES_RALTS
	setvar VAR_0x8007, LOCALID_ADOPT_RALTS
	call SafariZone_AdoptionPen_EventScript_AskAdopt
	goto_if_eq VAR_RESULT, NO, SafariZone_AdoptionPen_EventScript_NotThisOne
	setflag FLAG_HIDE_ADOPT_RALTS
	goto SafariZone_AdoptionPen_EventScript_Adopt

SafariZone_AdoptionPen_EventScript_Azurill::
	lock
	faceplayer
	playmoncry SPECIES_AZURILL, CRY_MODE_NORMAL
	msgbox SafariZone_AdoptionPen_Text_Azurill, MSGBOX_DEFAULT
	waitmoncry
	goto_if_ge VAR_OPENING_STATE, OPENING_STATE_ADOPTED, SafariZone_AdoptionPen_EventScript_AlreadyHasPartner
	setvar VAR_0x8006, SPECIES_AZURILL
	setvar VAR_0x8007, LOCALID_ADOPT_AZURILL
	call SafariZone_AdoptionPen_EventScript_AskAdopt
	goto_if_eq VAR_RESULT, NO, SafariZone_AdoptionPen_EventScript_NotThisOne
	setflag FLAG_HIDE_ADOPT_AZURILL
	goto SafariZone_AdoptionPen_EventScript_Adopt

SafariZone_AdoptionPen_EventScript_Zigzagoon::
	lock
	faceplayer
	playmoncry SPECIES_ZIGZAGOON, CRY_MODE_NORMAL
	msgbox SafariZone_AdoptionPen_Text_Zigzagoon, MSGBOX_DEFAULT
	waitmoncry
	goto_if_ge VAR_OPENING_STATE, OPENING_STATE_ADOPTED, SafariZone_AdoptionPen_EventScript_AlreadyHasPartner
	setvar VAR_0x8006, SPECIES_ZIGZAGOON
	setvar VAR_0x8007, LOCALID_ADOPT_ZIGZAGOON
	call SafariZone_AdoptionPen_EventScript_AskAdopt
	goto_if_eq VAR_RESULT, NO, SafariZone_AdoptionPen_EventScript_NotThisOne
	setflag FLAG_HIDE_ADOPT_ZIGZAGOON
	goto SafariZone_AdoptionPen_EventScript_Adopt

SafariZone_AdoptionPen_EventScript_Spinda::
	lock
	faceplayer
	playmoncry SPECIES_SPINDA, CRY_MODE_NORMAL
	msgbox SafariZone_AdoptionPen_Text_Spinda, MSGBOX_DEFAULT
	waitmoncry
	goto_if_ge VAR_OPENING_STATE, OPENING_STATE_ADOPTED, SafariZone_AdoptionPen_EventScript_AlreadyHasPartner
	setvar VAR_0x8006, SPECIES_SPINDA
	setvar VAR_0x8007, LOCALID_ADOPT_SPINDA
	call SafariZone_AdoptionPen_EventScript_AskAdopt
	goto_if_eq VAR_RESULT, NO, SafariZone_AdoptionPen_EventScript_NotThisOne
	setflag FLAG_HIDE_ADOPT_SPINDA
	goto SafariZone_AdoptionPen_EventScript_Adopt

SafariZone_AdoptionPen_EventScript_Shroomish::
	lock
	faceplayer
	playmoncry SPECIES_SHROOMISH, CRY_MODE_NORMAL
	msgbox SafariZone_AdoptionPen_Text_Shroomish, MSGBOX_DEFAULT
	waitmoncry
	goto_if_ge VAR_OPENING_STATE, OPENING_STATE_ADOPTED, SafariZone_AdoptionPen_EventScript_AlreadyHasPartner
	setvar VAR_0x8006, SPECIES_SHROOMISH
	setvar VAR_0x8007, LOCALID_ADOPT_SHROOMISH
	call SafariZone_AdoptionPen_EventScript_AskAdopt
	goto_if_eq VAR_RESULT, NO, SafariZone_AdoptionPen_EventScript_NotThisOne
	setflag FLAG_HIDE_ADOPT_SHROOMISH
	goto SafariZone_AdoptionPen_EventScript_Adopt

@ VAR_0x8006 = espécie, VAR_0x8007 = local id do Pokémon no cercado
SafariZone_AdoptionPen_EventScript_AskAdopt::
	bufferspeciesname STR_VAR_1, VAR_0x8006
	showmonpic VAR_0x8006, 10, 3
	msgbox SafariZone_AdoptionPen_Text_AskAdopt, MSGBOX_YESNO
	hidemonpic
	return

SafariZone_AdoptionPen_EventScript_NotThisOne::
	msgbox SafariZone_AdoptionPen_Text_NotThisOne, MSGBOX_DEFAULT
	release
	end

SafariZone_AdoptionPen_EventScript_AlreadyHasPartner::
	msgbox SafariZone_AdoptionPen_Text_AlreadyHasPartner, MSGBOX_DEFAULT
	release
	end

SafariZone_AdoptionPen_EventScript_Adopt::
	givemon VAR_0x8006, 5
	removeitem ITEM_ADOPTION_TICKET
	setflag FLAG_SYS_POKEMON_GET
	setflag FLAG_ADOPTION_TICKET_USED
	setflag FLAG_FIRST_ADOPTION_COMPLETE
	copyvar VAR_ADOPTED_SPECIES, VAR_0x8006
	setvar VAR_OPENING_STATE, OPENING_STATE_ADOPTED
	applymovement VAR_0x8007, SafariZone_AdoptionPen_Movement_HappyJump
	waitmovement 0
	playfanfare MUS_OBTAIN_ITEM
	message SafariZone_AdoptionPen_Text_PlayerAdopted
	waitmessage
	waitfanfare
	msgbox SafariZone_AdoptionPen_Text_CaretakerGivesBall, MSGBOX_DEFAULT
	closemessage
	playse SE_BALL
	removeobject VAR_0x8007
	delay 20
	msgbox SafariZone_AdoptionPen_Text_AskNickname, MSGBOX_YESNO
	goto_if_eq VAR_RESULT, NO, SafariZone_AdoptionPen_EventScript_AfterNickname
	call Common_EventScript_GetGiftMonPartySlot
	call Common_EventScript_NameReceivedPartyMon
SafariZone_AdoptionPen_EventScript_AfterNickname::
	bufferspeciesname STR_VAR_1, VAR_ADOPTED_SPECIES
	msgbox SafariZone_AdoptionPen_Text_CaretakerCongrats, MSGBOX_DEFAULT
	release
	end

SafariZone_AdoptionPen_Movement_HappyJump:
	jump_in_place_down
	jump_in_place_down
	step_end

SafariZone_AdoptionPen_Text_CaretakerWelcome:
	.string "CUIDADORA: Oi! Boas-vindas ao\n"
	.string "Cercado de Adoção.\p"
	.string "Eu cuido dos Pokémon daqui. Lá dentro\n"
	.string "estão seis que nasceram no Safari.\p"
	.string "Todos conhecem barulho de plateia e\n"
	.string "adoram uma apresentação.\p"
	.string "Cada um tem um jeito, e cada jeito\n"
	.string "brilha numa categoria de concurso.\p"
	.string "Converse com eles e veja quem combina\n"
	.string "com você. Quando tiver certeza,\l"
	.string "é só confirmar.\p"
	.string "Vou ficar ali, do lado do portão.$"

SafariZone_AdoptionPen_Text_CaretakerHint:
	.string "CUIDADORA: Pode chegar perto, eles\n"
	.string "não mordem!\p"
	.string "Converse com cada um. O parceiro\n"
	.string "certo a gente sente.$"

SafariZone_AdoptionPen_Text_CaretakerAfter:
	.string "CUIDADORA: Cuide bem do seu parceiro!\p"
	.string "A porta do prédio leva de volta\n"
	.string "à recepção.$"

SafariZone_AdoptionPen_Text_NotYet:
	.string "CUIDADORA: Ei! Você ainda não\n"
	.string "escolheu o seu parceiro!$"

SafariZone_AdoptionPen_Text_Sign:
	.string "CERCADO DE ADOÇÃO DO SAFARI\n"
	.string "Por favor, não assuste os Pokémon!$"

SafariZone_AdoptionPen_Text_AskAdopt:
	.string "Escolher {STR_VAR_1} como parceiro?$"

SafariZone_AdoptionPen_Text_NotThisOne:
	.string "Melhor conhecer os outros antes\n"
	.string "de decidir…$"

SafariZone_AdoptionPen_Text_AlreadyHasPartner:
	.string "Parece feliz por você ter\n"
	.string "encontrado um parceiro.$"

SafariZone_AdoptionPen_Text_PlayerAdopted:
	.string "{PLAYER} adotou {STR_VAR_1}!$"

SafariZone_AdoptionPen_Text_CaretakerGivesBall:
	.string "CUIDADORA: Que lindo! Aqui está a\n"
	.string "Poké Bola de {STR_VAR_1}.$"

SafariZone_AdoptionPen_Text_AskNickname:
	.string "Quer dar um apelido para\n"
	.string "{STR_VAR_1}?$"

SafariZone_AdoptionPen_Text_CaretakerCongrats:
	.string "CUIDADORA: Dá pra ver que vocês dois\n"
	.string "combinam.\p"
	.string "{STR_VAR_1} vai ser um ótimo parceiro\n"
	.string "de palco. Boa sorte nos concursos!\p"
	.string "A porta do prédio leva de volta\n"
	.string "à recepção.$"

SafariZone_AdoptionPen_Text_Skitty:
	.string "Skitty corre atrás do próprio rabo\n"
	.string "e olha para você, querendo palmas.\p"
	.string "Brilha nos concursos de FOFURA.$"

SafariZone_AdoptionPen_Text_Ralts:
	.string "Ralts esconde o rosto, mas o chifre\n"
	.string "brilha de leve quando você sorri.\p"
	.string "Sente a emoção da plateia: perfeito\npara INTELIGÊNCIA.$"

SafariZone_AdoptionPen_Text_Azurill:
	.string "Azurill quica na cauda e solta\n"
	.string "bolhas que refletem a luz do sol.\p"
	.string "Um verdadeiro show de BELEZA.$"

SafariZone_AdoptionPen_Text_Zigzagoon:
	.string "Zigzagoon fareja seus bolsos e dá\n"
	.string "uma volta em zigue-zague.\p"
	.string "Curioso e bom de improviso: se vira\nem qualquer categoria.$"

SafariZone_AdoptionPen_Text_Spinda:
	.string "Spinda cambaleia num passo de dança\n"
	.string "que ninguém consegue copiar.\p"
	.string "Tem ESTILO de sobra.$"

SafariZone_AdoptionPen_Text_Shroomish:
	.string "Shroomish fica firme no lugar e\n"
	.string "solta um pozinho quando você chega.\p"
	.string "Pequeno, mas cheio de FORÇA.$"
