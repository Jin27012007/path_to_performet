@ Hotel Cove Lily: the lobby (the old Cove Lily Motel's map id, with a new layout).
@ The reception lets the player rest (heals the party), the PC behind the counter works
@ like the one in a Pokémon Center, the bellhop keeps the corridor to the rooms and the
@ escalator is for guests only.
LilycoveCity_CoveLilyMotel_1F_MapScripts::
	.byte 0

LilycoveCity_CoveLilyMotel_1F_EventScript_Receptionist::
	lock
	faceplayer
	gettimeofday
	goto_if_ge VAR_0x8000, 2, LilycoveCity_CoveLilyMotel_1F_EventScript_ReceptionistNight  @ 2 = TIME_EVENING, 3 = TIME_NIGHT
	msgbox LilycoveCity_CoveLilyMotel_1F_Text_ReceptionistHello, MSGBOX_YESNO
	goto LilycoveCity_CoveLilyMotel_1F_EventScript_ReceptionistAnswer

LilycoveCity_CoveLilyMotel_1F_EventScript_ReceptionistNight::
	msgbox LilycoveCity_CoveLilyMotel_1F_Text_ReceptionistHelloNight, MSGBOX_YESNO
LilycoveCity_CoveLilyMotel_1F_EventScript_ReceptionistAnswer::
	goto_if_eq VAR_RESULT, NO, LilycoveCity_CoveLilyMotel_1F_EventScript_ReceptionistDecline
	msgbox LilycoveCity_CoveLilyMotel_1F_Text_ReceptionistRest, MSGBOX_DEFAULT
	closemessage
	fadescreen FADE_TO_BLACK
	playfanfare MUS_HEAL
	waitfanfare
	special HealPlayerParty
	fadescreen FADE_FROM_BLACK
	msgbox LilycoveCity_CoveLilyMotel_1F_Text_ReceptionistRested, MSGBOX_DEFAULT
	release
	end

LilycoveCity_CoveLilyMotel_1F_EventScript_ReceptionistDecline::
	msgbox LilycoveCity_CoveLilyMotel_1F_Text_ReceptionistDecline, MSGBOX_DEFAULT
	release
	end

LilycoveCity_CoveLilyMotel_1F_EventScript_Concierge::
	msgbox LilycoveCity_CoveLilyMotel_1F_Text_Concierge, MSGBOX_NPC
	end

LilycoveCity_CoveLilyMotel_1F_EventScript_Bellhop::
	msgbox LilycoveCity_CoveLilyMotel_1F_Text_Bellhop, MSGBOX_NPC
	end

LilycoveCity_CoveLilyMotel_1F_EventScript_Tourist::
	msgbox LilycoveCity_CoveLilyMotel_1F_Text_Tourist, MSGBOX_NPC
	end

LilycoveCity_CoveLilyMotel_1F_EventScript_Lady::
	msgbox LilycoveCity_CoveLilyMotel_1F_Text_Lady, MSGBOX_NPC
	end

LilycoveCity_CoveLilyMotel_1F_EventScript_Girl::
	msgbox LilycoveCity_CoveLilyMotel_1F_Text_Girl, MSGBOX_NPC
	end

LilycoveCity_CoveLilyMotel_1F_EventScript_Escalator::
	msgbox LilycoveCity_CoveLilyMotel_1F_Text_Escalator, MSGBOX_SIGN
	end

LilycoveCity_CoveLilyMotel_1F_EventScript_Map::
	msgbox LilycoveCity_CoveLilyMotel_1F_Text_Map, MSGBOX_SIGN
	end

LilycoveCity_CoveLilyMotel_1F_Text_ReceptionistHello:
	.string "RECEPCIONISTA: Bem-vindo ao\n"
	.string "Hotel Cove Lily!\p"
	.string "Quer descansar um pouco no nosso\n"
	.string "lounge? Seus Pokémon também\l"
	.string "merecem uma pausa.$"

LilycoveCity_CoveLilyMotel_1F_Text_ReceptionistHelloNight:
	.string "RECEPCIONISTA: Boa noite! Bem-vindo\n"
	.string "ao Hotel Cove Lily!\p"
	.string "Já está tarde… Quer descansar um\n"
	.string "pouco antes de voltar para casa?$"

LilycoveCity_CoveLilyMotel_1F_Text_ReceptionistRest:
	.string "Fique à vontade. Para os moradores\n"
	.string "de Lilycove o lounge é cortesia!$"

LilycoveCity_CoveLilyMotel_1F_Text_ReceptionistRested:
	.string "Prontinho! Você e seus Pokémon\n"
	.string "parecem descansados.\p"
	.string "O computador ali atrás do balcão\n"
	.string "também está à disposição.\l"
	.string "Volte sempre!$"

LilycoveCity_CoveLilyMotel_1F_Text_ReceptionistDecline:
	.string "Tudo bem! Se precisar, é só\n"
	.string "chamar. Volte sempre!$"

LilycoveCity_CoveLilyMotel_1F_Text_Concierge:
	.string "CONCIERGE: Nesta temporada de\n"
	.string "concursos o hotel está lotado!\p"
	.string "Temos hóspedes de Kanto, Johto e\n"
	.string "até de Sinnoh. Uma mocinha de\l"
	.string "Sinnoh saiu correndo hoje cedo…\p"
	.string "Disse que ia treinar para o\n"
	.string "Concurso Pokémon. Que energia!$"

LilycoveCity_CoveLilyMotel_1F_Text_Bellhop:
	.string "MENSAGEIRO: Os quartos ficam por\n"
	.string "este corredor.\p"
	.string "Desculpe, mas a entrada é só para\n"
	.string "hóspedes!$"

LilycoveCity_CoveLilyMotel_1F_Text_Tourist:
	.string "Vim de Kanto só para ver os\n"
	.string "Concursos de Lilycove.\p"
	.string "Da janela do meu quarto dá para\n"
	.string "ver a piscina e o mar. Que vista!$"

LilycoveCity_CoveLilyMotel_1F_Text_Lady:
	.string "Amanhã eu me apresento no Concurso\n"
	.string "de Beleza.\p"
	.string "Passei a manhã toda escovando o\n"
	.string "pelo do meu Pokémon. Ele está\l"
	.string "brilhando!$"

LilycoveCity_CoveLilyMotel_1F_Text_Girl:
	.string "A piscina do hotel é enorme!\n"
	.string "Mas a mamãe disse que só depois\l"
	.string "do almoço…$"

LilycoveCity_CoveLilyMotel_1F_Text_Escalator:
	.string "Escada rolante para os andares dos\n"
	.string "quartos. Somente hóspedes.$"

LilycoveCity_CoveLilyMotel_1F_Text_Map:
	.string "Um mapa de Hoenn. Lilycove está\n"
	.string "marcada com uma estrela.$"
