# gbarun — runner headless para testar cenas

```
sudo apt-get install libmgba-dev
gcc -O2 -o dev_scripts/headless/gbarun dev_scripts/headless/gbarun.c -lmgba
dev_scripts/headless/gbarun pokeemerald.gba roteiro.txt pasta_saida/
```

O relógio do cartucho é fixado ao meio-dia, mas o jogo usa o relógio interno (OW_USE_FAKE_RTC), que começa às 8h num jogo novo; para testar outro horário, mude NEW_GAME_START_HOUR em src/overworld.c na ROM de teste.

Comandos do roteiro (um por linha):

| comando | efeito |
|---|---|
| `wait N` | roda N frames sem teclas |
| `press TECLAS N` | segura as teclas (ex.: `A`, `UP`, `A+B`) por N frames |
| `tap TECLAS [vezes]` | toque curto (4 frames + 12 de pausa) |
| `shot NOME` | salva `NOME.ppm` |
| `peek ENDEREÇO N` | imprime N bytes da memória a partir do endereço hexadecimal (ex.: `peek 7000000 1024` para a OAM) |
| `savestate NOME` / `loadstate NOME` | estados salvos na pasta de saída |

Dica: o texto avança devagar. Use `savestate` em pontos-chave e continue a partir
deles, conferindo os screenshots a cada etapa.
