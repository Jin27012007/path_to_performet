@ Café Litoral (residential district 1, by the boardwalk). The barista sells drinks and
@ sweets; the regulars talk about the contests and the town.
LilycoveCity_Cafe_MapScripts::
	.byte 0

LilycoveCity_Cafe_EventScript_Barista::
	lock
	faceplayer
	gettimeofday
	goto_if_ge VAR_0x8000, 2, LilycoveCity_Cafe_EventScript_BaristaNight  @ 2 = TIME_EVENING, 3 = TIME_NIGHT
	msgbox LilycoveCity_Cafe_Text_BaristaHello, MSGBOX_DEFAULT
	goto LilycoveCity_Cafe_EventScript_BaristaShop

LilycoveCity_Cafe_EventScript_BaristaNight::
	msgbox LilycoveCity_Cafe_Text_BaristaHelloNight, MSGBOX_DEFAULT
LilycoveCity_Cafe_EventScript_BaristaShop::
	pokemart LilycoveCity_Cafe_Pokemart_Menu
	msgbox LilycoveCity_Cafe_Text_BaristaBye, MSGBOX_DEFAULT
	release
	end

	.align 2
LilycoveCity_Cafe_Pokemart_Menu:
	.2byte ITEM_FRESH_WATER
	.2byte ITEM_SODA_POP
	.2byte ITEM_LEMONADE
	.2byte ITEM_MOOMOO_MILK
	.2byte ITEM_LAVA_COOKIE
	.2byte ITEM_CASTELIACONE
	.2byte ITEM_LUMIOSE_GALETTE
	.2byte ITEM_BIG_MALASADA
	pokemartlistend

LilycoveCity_Cafe_EventScript_Coordinator::
	msgbox LilycoveCity_Cafe_Text_Coordinator, MSGBOX_NPC
	end

LilycoveCity_Cafe_EventScript_Regular::
	msgbox LilycoveCity_Cafe_Text_Regular, MSGBOX_NPC
	end

LilycoveCity_Cafe_EventScript_Friends::
	msgbox LilycoveCity_Cafe_Text_Friends, MSGBOX_NPC
	end

LilycoveCity_Cafe_EventScript_Waiter::
	msgbox LilycoveCity_Cafe_Text_Waiter, MSGBOX_NPC
	end

LilycoveCity_Cafe_EventScript_Shelf::
	msgbox LilycoveCity_Cafe_Text_Shelf, MSGBOX_SIGN
	end

LilycoveCity_Cafe_Text_BaristaHello:
	.string "BARISTA: Bem-vindo ao Café Litoral!\n"
	.string "O que vai ser hoje?$"

LilycoveCity_Cafe_Text_BaristaHelloNight:
	.string "BARISTA: Boa noite! Ainda dá tempo\n"
	.string "de um docinho antes de fechar.$"

LilycoveCity_Cafe_Text_BaristaBye:
	.string "Obrigada! Volte sempre!$"

LilycoveCity_Cafe_Text_Coordinator:
	.string "Os juízes reparam em tudo: na\n"
	.string "condição do Pokémon e nos golpes.\p"
	.string "Um golpe que combina com o\n"
	.string "concurso faz o público vibrar!\p"
	.string "Por isso eu sempre treino aqui,\n"
	.string "tomando uma limonada.$"

LilycoveCity_Cafe_Text_Regular:
	.string "Venho aqui toda manhã há trinta\n"
	.string "anos.\p"
	.string "O cheiro do café com a brisa do\n"
	.string "mar… Não troco por nada!$"

LilycoveCity_Cafe_Text_Friends:
	.string "Dizem que a patricinha de Sinnoh\n"
	.string "que está no hotel nunca perdeu\l"
	.string "um concurso!\p"
	.string "Será que alguém daqui consegue\n"
	.string "vencer ela?$"

LilycoveCity_Cafe_Text_Waiter:
	.string "GARÇOM: Com licença! Mesa quatro,\n"
	.string "uma Casteliacone saindo!$"

LilycoveCity_Cafe_Text_Shelf:
	.string "Potes de grãos de café e caixas de\n"
	.string "biscoitos de Lavaridge.$"
