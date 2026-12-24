# Abertura — implementação do roteiro v3

Sequência jogável, do "Novo Jogo" até o jogador ficar livre para ir ao Safari.

| Cena do roteiro | Onde está | Observações |
|---|---|---|
| 1 · Transmissão na TV | `src/intro_tv.c` | O Novo Jogo abre direto na TV (sem a tela do Prof. Birch): uma performer no palco com a Skitty, selo "AO VIVO", letreiro rolando e quatro falas de narração. A / START pula a narração. |
| 2 · Registro (gênero/nome) | `src/intro_tv.c` | Na mesma tela, a ficha "REGISTRO DE PARTICIPANTE": Campo 1 "Apresentação" (Ele/Ela, escolha com o direcional) e Campo 2 "Nome" (tela de nome do jogo, título "NOME DO PARTICIPANTE:"). Depois o jogo começa (`CB2_NewGame`) na cabine. |
| 3 · Cabine | `data/maps/OpeningBoat_Cabin`, arte em `dev_scripts/boat_cabin/build_cabin.py` | Cabine de uma pessoa: cama à esquerda, TV de tubo sobre uma estante à direita, bagagem (mala de couro em pé e bolsa de viagem) ao lado da protagonista, mesa com duas cadeiras e lixeira. A TV começa ligada com a transmissão da temporada e desliga quando ela termina; depois o celular vibra com "Inscrição recebida" e o selo **INSCRIÇÃO CONCLUÍDA**. Interações: foto (cama), TV, celular e papéis (mesa), mala e a janelinha da porta. Nada altera afinidade. |
| 4 · Desembarque e porto | `LilycoveCity/scripts.inc` (`PortArrival`) | A porta da cabine leva direto ao porto: o navio já está atracado no píer e a protagonista aparece no convés (warp sobre o navio, num tile bloqueado que não é água para ela não entrar surfando). Buzina do navio, aviso do alto-falante, ela desce para o píer e caminha até o pai. Pai no cais; 3 escolhas (viagem, bagagem, inscrição) com os Δ do roteiro. |
| 5 · Caminhada | idem | "Puxar conversa / Ficar em silêncio" + 3 perguntas. |
| 6 · Casa 4 | `data/maps/LilycoveCity_House4` | Ticket de Adoção e Vara de Pesca (uma única vez, por flag), escolhas com Δ, posição do pai, "Não vamos começar com isso agora…". |
| 7 · Quarto | `data/maps/LilycoveCity_House4_Room` | Quarto simples; uma interação com a mala organiza tudo (fade). O pai sai nesse momento. |
| 8 · Bilhete | `LilycoveCity_House4/scripts.inc` | Sala vazia, bilhete sobre a mesa, monólogo e **OBJETIVO**. A saída fica bloqueada até guardar as malas e ler o bilhete. Depois o pai fica na praia, perto dos barcos. |
| 9 · Rota 121 | `data/maps/Route121` | Sem Pokémon, o jogador atravessa a rota sem batalhas (veja as proteções abaixo) até o prédio do Safari. |
| 10 · Recepção do Safari | `Route121_SafariZoneEntrance/scripts.inc` | Ao entrar, a recepcionista chama o jogador ao balcão, pede o **Ticket de Adoção** ("comprado como presente de aniversário… feliz aniversário!") e explica o cercado. Antes de adotar, o atendente do balcão do jogo do Safari deixa passar e leva o jogador pela porta da esquerda até o cercado. |
| 11 · Cercado de Adoção | `data/maps/SafariZone_AdoptionPen`, mapa em `dev_scripts/adoption_pen/build_pen.py` | Clareira logo atrás do prédio do Safari, com um cercado de pedra (a cerca dos jardins da Rota 117). O jogador sai pela porta dos fundos da própria recepção, com a mesma fachada que o Emerald usa no Safari Sul. Seis Pokémon de concurso **andam soltos em overworld** (sprite da própria espécie): Skitty (FOFURA), Ralts (INTELIGÊNCIA), Azurill (BELEZA), Zigzagoon (versátil), Spinda (ESTILO) e Shroomish (FORÇA). Conversar mostra o jeito de cada um, a foto e "Escolher … como parceiro?". Ao confirmar: Pokémon nível 5, fanfarra, Poké Bola, apelido opcional; o ticket é gasto. A porta do prédio só libera depois da adoção e leva de volta à recepção. |
| 12 · A rival de Sinnoh | `LilycoveCity/scripts.inc` (`RivalBump`) | Voltando para casa depois da adoção, perto do bairro, a patricinha de Sinnoh (hospedada no Hotel Cove Lily) vem correndo pela rua gritando "Sai da frente!", esbarra no jogador, que é empurrado para o lado, comenta o Pokémon adotado, se apresenta como a primeira rival da temporada e some pela avenida. Gatilhos: a rua acima da Loja de Departamentos em x 21 (linhas 21–24, vindo da Rota 121, longe das torres do Centro de Concursos que tapavam a visão) e a frente da Casa 4 (41,19), para quem chegar por outro caminho. Usa o slot do rival original do Emerald (objeto 17, escondido por `FLAG_HIDE_LILYCOVE_CITY_RIVAL`) com um sprite original, `OBJ_EVENT_GFX_SINNOH_RIVAL` (cabelo platinado com laço vermelho e vestido vermelho de barra branca, pintado sobre as poses chibi da Beauty por `dev_scripts/rival_sprite/build_rival.py`, na paleta NPC_3 que o bairro já carrega). O Rich Boy da rua fica parado em (31,22) e o Man 2 em (24,19), para não bloquearem a corrida dela. |
| 13 · O parceiro e a pesca | `LilycoveCity_House4/scripts.inc` (`ShowPartner`) | Depois do esbarrão, o pai volta para casa e espera à mesa. O jogador mostra o Pokémon adotado (grito e nome da espécie) e conversa com três escolhas: por que escolheu o parceiro (+2 / 0 / −1), o que aconteceu no caminho (+1 / 0) e o que acha da pesca (+3 / +1 / −2). O pai explica que concursos custam caro e apresenta a pesca para ganhar dinheiro: a barraquinha do bairro vende iscas, cada isca atrai um tipo de Pokémon, e o Seu Tião compra os Pokémon pescados no píer. Dá 3 Iscas Comuns, sai para o píer e aparece o **OBJETIVO**. |

## Ciclo de dia e noite
* **Relógio interno** (`OW_USE_FAKE_RTC` + `OW_ALTERED_TIME_RATIO = GEN_9` em
  `include/config/overworld.h`): o tempo do jogo corre 20× mais rápido, então **3 minutos
  reais = 1 hora no jogo** e um dia inteiro dura 72 minutos. Não depende do relógio do cartucho. O
  jogo novo começa às 8h (`NEW_GAME_START_HOUR` em `src/overworld.c`). O relógio só anda com
  o jogo rodando e é salvo no save.
* **Períodos** (horários da geração 8): Manhã 6h–10h, Dia 10h–19h, Entardecer 19h–20h,
  Noite 20h–6h. A cidade vai escurecendo aos poucos com a tinta noturna da expansão
  (`OW_ENABLE_DNS`).
* **Relógio no menu**: ao abrir o START aparece uma janelinha no canto com a hora e o
  período ("22:05 / Noite").
* **Luzes da cidade à noite** (entardecer e noite): as janelas das casas, da Loja de
  Departamentos e do museu acendem em tons quentes, e os postes ganham um halo de luz. São
  sprites imunes à tinta noturna, criados pelo código a partir de uma lista por mapa
  (`src/data/field_effects/map_lights.h`), sem gastar os 64 objetos do mapa.
  `dev_scripts/daynight/build_lights.py` gera a lista, as formas do vidro e a paleta: ele
  desenha a cidade a partir do tileset, pega o vidro de um exemplo de cada tipo de janela e
  procura todas as janelas iguais no mapa.
* A pesca muda com o horário (abaixo).
* **Lilycove à noite** (entardecer e noite, `gettimeofday` nos scripts): a barraquinha de iscas
  fecha ("Ih, já fechei a barraca por hoje… volte de manhã"); o Seu Tião continua comprando e
  comenta que à noite aparecem outros Pokémon; o pai no píer dá a dica da pesca noturna; e
  cinco moradores (o homem perto do Centro de Concursos, o garoto rico de Kanto, o negociante
  de arte, o marinheiro e o homem gordo) têm falas próprias da noite.

![do fim da tarde à noite em Lilycove](dia_noite.gif)
![luzes da cidade à noite e o relógio no menu](noite_luzes.png)
![a barraquinha fechada, o Seu Tião e o pai à noite](falas_noite.png)

## Pesca para ganhar dinheiro
* **Iscas** (`ITEM_BAIT_*`, bolso de Itens), vendidas na barraquinha do topo do bairro (vendedora em (48,5)):

  | Isca | Preço | Dia (manhã e dia) | Noite (entardecer e noite) |
  |---|---|---|---|
  | Isca Comum | ₽100 | Magikarp, Tentacool, Goldeen | Magikarp, Tentacool, **Chinchou** |
  | Isca de Algas | ₽200 | Lotad, Wingull, Surskit | Lotad, Surskit, **Psyduck** |
  | Isca Picante | ₽300 | Corphish, Barboach, Carvanha | Carvanha (comum), Barboach, **Qwilfish** |
  | Isca Brilhante | ₽400 | Luvdisc, Horsea, Feebas (raro) | Luvdisc, **Staryu**, Feebas (raro) |

  Nível 5–12. Em negrito, os que só mordem à noite; Wingull, Horsea, Corphish e Goldeen só
  de dia. O primeiro de cada lista é o comum; os outros são os "raros" que o minigame favorece.

  Usar a isca pela bolsa prende no anzol (`VAR_FISHING_BAIT`). Com isca, a vara sempre fisga
  (até em mapas sem tabela de pesca), o Pokémon vem da tabela da isca e uma isca é gasta por
  encontro. É uma batalha selvagem normal: dá para capturar. Código em `src/fishing_trade.c`;
  ganchos em `src/fishing.c` (mordida) e `src/wild_encounter.c` (espécie). Os textos da pesca
  foram traduzidos.
* **Minigame de puxada** (substitui o "aperte A na hora" do Emerald, em toda pesca): ao fisgar,
  aparece uma barra vertical ao lado do jogador. Um Magikarp em pixel art sobe e desce
  com arrancadas; segurar **A** faz a zona verde subir e soltar faz ela descer. O medidor da
  direita enche com o Pokémon dentro da zona e esvazia fora dela: cheio = fisgado, vazio =
  "Ele escapou…". A dificuldade vem da isca (Comum fácil; Algas média; Picante e Brilhante
  difíceis: zona menor, Pokémon mais rápido, medidor esvazia mais rápido).
  A **qualidade** é a % do tempo com o Pokémon na zona: ≥80% "Puxada perfeita!" (Pokémon raros
  da isca com peso ×5), ≥65% "Boa puxada!" (×3), ≥50% (×2). Valores ajustados com
  `dev_scripts/fishing/reel_sim.py`, que simula um jogador reagindo com atraso. Visual (moldura
  de madeira, água em degradê com bolhas, zona arredondada, medidor com marcas e o Magikarp com
  o rabo balançando) desenhado na janela com uma paleta própria no slot de BG 13; arte e paleta
  em `dev_scripts/fishing/reel_art.py`.
* **Peixeiro (Seu Tião)**, no píer em (43,54): compra só as espécies pescadas acima (preço
  base + ₽20 por nível; Feebas vale ₽1500; os noturnos valem ₽450–650), nunca o último Pokémon da equipe nem Ovos. O item
  segurado volta para a bolsa. As espécies de adoção não estão na lista, então o parceiro
  nunca pode ser vendido.
* **Pai no píer** em (45,55): comenta cada venda. A primeira venda de cada espécie dá
  afinidade +2 (`VAR_FISH_SOLD_MASK`, um bit por espécie); repetir a espécie só rende uma
  dica para trocar de isca.
* A vendedora e o Seu Tião usam dois slots dos recrutas da Equipe Aqua de Lilycove (o mapa
  está no limite de 64 objetos), que nesta história nunca aparecem.

![mesma isca de dia e de noite](pesca_dia_noite.png)
![minigame de puxada](pesca_minigame.gif)
![pesca e venda no píer](pesca_venda.png)
![o pai conhece o parceiro e apresenta a pesca](pai_parceiro_pesca.gif)

**Ordem adotada:** Título → Transmissão na TV → Registro → Cabine → Desembarque no porto → … →
Rota 121 → Recepção do Safari → Cercado de Adoção. O protagonista só
aparece na cabine, depois de ter gênero e nome. O boot vai direto do splash do pret/RHH para
o título (a intro original do Emerald foi removida).

O antigo comercial em mapa (palco do Centro de Concursos → Lilycove decorada) foi removido:
scripts, Pokémon artistas do Centro de Concursos e as flags `0x2D`/`0x2E` (de volta a "unused").

![cabine: TV ligada e desligada](cabine.png)

## Sistema de afinidade
* `src/affinity.c`: valor interno −100…+100, salvo em `VAR_AFFINITY_FATHER` como
  *delta* em relação ao valor inicial (pai = −10). Clamp em toda alteração.
* Barra no canto superior direito durante conversas: só a barra (sem número, rótulo
  ou cor de avaliação) e animação suave quando o valor muda.
* Macros de script: `affinity_show AFFINITY_FATHER`, `affinity_add AFFINITY_FATHER, ±n`,
  `affinity_hide`. Novos personagens: acrescente em `include/constants/affinity.h` e na
  tabela `sAffinityInfo`.
* Cada escolha é aplicada uma vez: as cenas rodam por `VAR_OPENING_STATE`, que avança
  antes de o jogador recuperar o controle.

## Dados persistentes (nomes do roteiro → implementação)
| Roteiro | Implementação |
|---|---|
| AFFINITY_FATHER | `VAR_AFFINITY_FATHER` (0x404E) |
| FLAG_OPENING_REGISTERED | `FLAG_OPENING_REGISTERED` (0x20) |
| FLAG_ADOPTION_TICKET_RECEIVED | `FLAG_ADOPTION_TICKET_RECEIVED` (0x21) |
| FLAG_FISHING_ROD_RECEIVED | `FLAG_FISHING_ROD_RECEIVED` (0x22) |
| FLAG_BAGS_STORED | `FLAG_BAGS_STORED` (0x23) |
| FLAG_FATHER_LEFT_FOR_WORK | `FLAG_FATHER_LEFT_FOR_WORK` (0x24) |
| FLAG_ADOPTION_TICKET_USED | `FLAG_ADOPTION_TICKET_USED` (0x25) |
| VAR_FISHING_BAIT | `VAR_FISHING_BAIT` (0x4091): isca presa no anzol |
| VAR_FISH_SOLD_MASK | `VAR_FISH_SOLD_MASK` (0x409B): espécies já vendidas ao peixeiro |
| VAR_ADOPTED_SPECIES | `VAR_ADOPTED_SPECIES` (0x408B): espécie escolhida no cercado |
| FLAG_FIRST_ADOPTION_COMPLETE | `FLAG_FIRST_ADOPTION_COMPLETE` (0x26) |
| Pokémon que saíram do cercado | `FLAG_HIDE_ADOPT_SKITTY` … `FLAG_HIDE_ADOPT_SPINDA` (0x31–0x36) |
| progresso da abertura | `VAR_OPENING_STATE` (0x4083), valores em `include/constants/lilycove_opening.h` |

Item novo: `ITEM_ADOPTION_TICKET` (Itens-chave). A Old Rod aparece como "Vara de Pesca".

## Proteções enquanto o jogador não tem Pokémon
Sem batalhas selvagens, sem treinadores (nem por visão, nem por conversa) e sem pesca
enquanto a equipe estiver vazia. Isso permite atravessar a Rota 121 até o Safari.

## Português
Glifos **ã õ Ã Õ** adicionados a todas as fontes latinas (`dev_scripts/pt_br/add_tilde_glyphs.py`).
Mensagens de item, nomes dos bolsos e SIM/NÃO traduzidos.

## Testes automatizados
`dev_scripts/headless/gbarun.c` roda a ROM sem tela (libmgba), aperta botões a partir
de um roteiro de comandos e tira screenshots. Foi usado para percorrer toda a abertura.
Veja `dev_scripts/headless/README.md`.

## Recepção do Safari e Cercado de Adoção

Estados novos de `VAR_OPENING_STATE`: `OPENING_STATE_SAFARI_TICKET` (13, ticket mostrado),
`OPENING_STATE_ADOPTION_PEN` (14, a cuidadora já explicou), `OPENING_STATE_ADOPTED` (15) e
`OPENING_STATE_RIVAL_MET` (16, esbarrou na rival de Sinnoh) e `OPENING_STATE_FISHING` (17, mostrou o parceiro ao pai e conheceu a pesca).
Os Pokémon do cercado usam `OBJ_EVENT_GFX_ADOPT(SPECIES_…)` (`include/constants/lilycove_opening.h`),
igual a `OBJ_EVENT_GFX_SPECIES()` mas sem o sufixo `u`, para o assembler dos eventos de mapa aceitar.

![recepção do Safari](safari_recepcao.png)
![saída pelos fundos do prédio do Safari](cercado_chegada.png)
![Pokémon andando no cercado](cercado_adocao.gif)
![escolha do parceiro](adocao_escolha.png)
![esbarrão da rival de Sinnoh](rival_esbarrao.gif)
![cena completa da rival de Sinnoh](rival_cena_completa.gif)
![sprite da rival de Sinnoh, ao lado de NPCs do Emerald](rival_sprite.png)

## A transmissão na TV (Novo Jogo)

Ao escolher **NEW GAME**, entra uma TV ligada, centralizada num fundo escuro ([src/intro_tv.c](../../src/intro_tv.c)):

- **TV:** mostra uma performer no palco com a Skitty e o selo "AO VIVO".
- **Letreiro:** um letreiro dourado rola na faixa de baixo da tela da TV (BG1, recortado pela WIN0).
- **Narração:** quatro falas são digitadas na caixa de baixo e avançam sozinhas. A ou START pula para a ficha.
- **Ficha de inscrição:** as mensagens avançam com A. No Campo 1 o direcional troca entre Ele e Ela; o Campo 2 abre a tela de nome. Depois a tela escurece e o jogo começa na cabine.

A arte é gerada por [dev_scripts/intro_tv/build_intro.py](../../dev_scripts/intro_tv/build_intro.py), que desenha a TV e monta a transmissão.

![intro da TV](intro_tv.gif)
