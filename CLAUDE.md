# CLAUDE.md — Compilador C-

Contexto para agentes trabalhando neste repositório. Leia antes de editar qualquer coisa.

---

## 1. O que é

Compilador para **C-** (subconjunto de C do livro do Louden) escrito em C com flex + bison.
Não gera código para uma máquina genérica: gera **binário de 32 bits para um processador MIPS-like
específico**, implementado em Verilog no repositório irmão **`../ProcessadorMips`** (Quartus/FPGA).

Isso significa que **`binario.c` e `ProcessadorMips/Controle.v` são um contrato**. Mudar a tabela de
opcodes de um lado sem o outro produz binário que roda errado em silêncio. Ver §5.

Projeto acadêmico. Comentários, nomes de função e mensagens de erro são em **português**.
Comentário só quando diz o que o código não diz (o porquê, uma limitação, o contrato com o
hardware): os que só repetiam a linha e o código comentado morto saíram em 2026-12-08. Não os traga
de volta.

---

## 2. Build & execução

```bash
make all                    # flex → bison → gcc -c *.c → cmenos
./cmenos entradas/factorial.txt   # exige exatamente 1 argumento
```

Saídas são gravadas em caminhos **fixos e relativos ao diretório atual** — rode sempre a partir de
`Compiladores/`, senão os `fopen` falham silenciosamente (não há checagem de `NULL` na maioria):

| Arquivo | Fase |
|---|---|
| `saidas/arvore.txt` | AST |
| `saidas/tabelaSimbolos.txt` | tabela de símbolos |
| `saidas/intermediario.txt` | quádruplas |
| `saidas/assembly.txt` | assembly |
| `saidas/binario.txt` | binário de 32 bits (carga da IRAM, via `test.txt`) |

Outros alvos: `make clean` (mantém `saidas/`), `make clean-all` (**apaga `saidas/`, que é versionado
como exemplo**), `make rebuild`.

> **O toolchain (gcc, flex, bison, make) e o Icarus Verilog estão no WSL Ubuntu**, não no Windows.
> Compile e simule de lá: `wsl bash -c 'cd /mnt/c/.../Compiladores && make all'`. O Git Bash do
> Windows reescreve caminhos `/mnt/...`; chame o `wsl` pelo PowerShell ou por um script.

`binarios/*.bin` guarda os binários de referência já validados. O teste de regressão é
**`bash ../ProcessadorMips/sim/run.sh todos`** (no WSL): roda os 10 binários no processador simulado,
e depois 3 deles carregados pelo SO (`so.bin`) e o SO com preempção rodando 3 programas em round-robin.
Ao mudar o compilador, recompile cada `entradas/<prog>.txt`, compare `saidas/binario.txt` com
`binarios/<prog>.bin` e rode a bateria.

---

## 3. Pipeline: onde mexer

`main.c:36-46` encadeia as seis fases. Cada uma tem exatamente um ponto de entrada:

| # | Fase | Arquivo | Entrada | Produz |
|---|---|---|---|---|
| 1 | Léxico | `lex.l` | `getToken()` | tokens |
| 2 | Sintático | `parser.y` | `parse()` → `TreeNode*` | AST |
| 3 | Semântico | `semantic.c` | `buildSymtab(raiz)` | tabela de símbolos (`symtab.c`) |
| 4 | Intermediário | `intermediario.c` | `gerarIntermediario(raiz)` → `Quad*` | quádruplas |
| 5 | Assembly | `assembler.c` | `geraAssembly(quads)` → `NoInstrucao*` | lista de instruções |
| 6 | Binário | `binario.c` | `geraBinario(inst)` | texto de 32 bits/linha |

`util.c` tem `newStmtNode`/`newExpNode`/`copyString`/`insereEscopo`/`printTree`.
`pilha.c` é uma pilha de strings usada só para empilhar parâmetros de chamada no assembler.

**`noFlex.y` (724 linhas) é código morto** — front-end alternativo com lexer manual em trie, não
referenciado pelo `Makefile`. Ignore.

---

## 4. Estruturas centrais

**`TreeNode`** (`globals.h:25`) — AST com **3 filhos + irmão**. Listas (declarações, statements,
parâmetros, argumentos) são encadeadas por `irmao`, não por filho. `escopo` é uma **string**
(`"global"` ou o nome da função), atribuída em massa por `insereEscopo()` quando a função é reduzida
em `parser.y:90-91`. Não há escopo de bloco: `int t;` dentro de um `while` recebe o escopo da função.

**`Quad`** (`intermediario.h:19`) — lista ligada de `(op, arg1, arg2, out)`. Cada `arg` é
`{Vazio, Const, String}` (`tipoArg`). `String` guarda ou um nome de registrador (`"$t3"`, `"$rf"`),
ou um nome de variável, ou um escopo, ou um label — dependendo da operação. **Sempre cheque
`arg.type` antes de ler `conteudo.nome`.**

**`NoInstrucao`** (`assembler.h:68`) — instrução de saída. O campo `tipo` decide quais outros campos
são válidos: `0`=J (usa `endereco`), `1`=R (usa `reg1/reg2/reg3`), `2`=I (usa `reg1/reg2/imediato`),
`3`=IO (usa `reg1`). (O `4`, do antigo `setLcd`, saiu em 2026-12-08: o `LCD` de hoje é tipo I.)

**`escopos` / `variavel`** (`assembler.h:85-97`) — mapa de memória construído durante o assembly.
`posicaoMemEscopo` é o deslocamento relativo a `$fp` (locais) ou ao topo (globais).

**Estado global relevante:** `intermediario.c` usa `arg aux` como "valor corrente" (o resultado de
cada subexpressão) e `int *regs` como bitmap de 32 registradores. `assembler.c` usa `memLocG`
(memória global gasta) e `numLinhas` (contador de instruções, base 1).

---

## 5. Contrato com o hardware (`../ProcessadorMips`)

### Limites físicos — não há verificação de nenhum deles no compilador

| Recurso | Limite | Fonte |
|---|---|---|
| IRAM (instruções) | **1024** | `IRAM.v` (10 bits, `PC_BITS` do `CPU.v`); alvo de salto: só os 10 bits baixos chegam ao PC |
| RAM (dados) | **64 words** por programa | a RAM física tem 2048 (`RAMDualPortDualClock.v:13`), mas o programa só vê uma seção de 64: endereço cortado em 6 bits (`ende_ram`, `CPU.v:176-198`) |

O maior binário do corpus é o `buscaArray`, com 80 das 1024 instruções da IRAM (no SO a área de usuário tem
128, [896..1023] — ver `../ProcessadorMips/PLANO-SO.md`). Na RAM, **globais crescem do endereço 63 para baixo**
(`63-memLocG`) e a **pilha cresce de 0 para cima** — elas colidem em silêncio.

### Registradores (`assembler.h:61-66`)

`$zero`=0 · `$t0..$t25`=**1..26** · `$aux`=27 · `$rf`=28 · `$fp`=29 · `$sp`=30 · `$ra`=31

⚠️ **Só `$t0..$t25` são alocáveis.** `solicitaReg()` gera nomes até `$t31`, mas `pegaRegistrador()`
mapeia `$t26`→`$aux`, `$t28`→`$fp`, `$t29`→`$sp`, `$t30`→`$ra` e `$t27`/`$t31`→`99` (índice
inválido). Ver B-02 em `BUGS.md`.

`$aux` é scratch do assembler (materializa imediatos). `$rf` carrega o valor de retorno.

⚠️ **Duas regras que o hardware assume e não verifica:**

- **Nenhuma instrução gerada tem `$zero` como destino.** O hardware não protege o registrador 0
  (H-02 do `../ProcessadorMips/BUGS.md`). Hoje isso vale pela estrutura do código: `solicitaReg()`
  só produz nomes `$tN`, e o enum põe `$t0` em 1, então o alocador não alcança o 0; o `$zero` só
  aparece escrito à mão no `assembler.c`, como operando lido (`SW`, `BEQ`) ou campo ignorado
  (`JR`, `HALT`).
- **Todo registrador gerado fica em 0..31.** O processador usa o bit 5 do endereço como bit de
  banco (SO em 32..63, programa em 0..31 — item 4a do `../ProcessadorMips/PLANO-SO.md`). Os
  programas não mudam nada por causa disso, nem o `so.bin`.

### Convenção de chamada

- Prólogo (`fun`, só para funções ≠ `main`): `SW $sp,$ra,0` · `ADDI $sp,$sp,1` · `SW $sp,$fp,0` ·
  `ADDI $sp,$sp,1` · `SUBI $sp,$fp,2`
- Parâmetros: o chamador faz `SW $sp, <valor>, 2+i` **antes** do `JAL`
- Epílogo (`endF`): `SUBI $sp,$sp,<mem do escopo>` · `LW $fp,$ra,0` · `LW $fp,$fp,1` · `JR $ra`
- Retorno: `move` para `$rf`, depois `jump END_<função>`
- `main` **não tem prólogo nem epílogo**, mas **termina com `HALT`** (opcode `011110`), emitido no
  `else` do `endF` em `assembler.c`. Não precisa de prólogo porque ninguém o chama: o preâmbulo
  entra nele com `JUMP`, não `JAL`, então `$ra` não vale nada e não há para onde voltar.
  Com o SO isso **não** muda: o programa volta ao SO pelo `HALT`, que o hardware transforma num
  salto para o `$ra` do SO (item 4b de `../ProcessadorMips/PLANO-SO.md`). O prólogo do `main`
  (antigo item 10) foi descartado.

### Tabela de opcodes: compilador × hardware

Comparação de `binario.c` com `Controle.v:25-817`. O hardware decodifica `000000`–`100101` e o `100111` (`SECAO`, do SO; o
compilador o emite só no builtin `definirSecao`) e, desde 2026-12-06, o `101000` (`QUANTUM`) e o
`101001` (`MFC0`, lê `EPC`/`CAUSA`), emitidos desde 2026-12-08 pelos builtins da preempção, e,
desde 2026-12-08, o `100110` (`LCD`, builtin `mostrarLcd`);
qualquer outro opcode cai no `default`, que deixa **todos os sinais de controle em `X`**.

**Corretos e efetivamente emitidos:**

| Mnemônico | Opcode | Hardware |
|---|---|---|
| ADD / SUBB / MULT / DIVV | `000000` `000001` `000010` `000011` | ADD / SUB / MULT / DIV |
| SLT | `001000` | SLT |
| SLET | `011000` | ULA `1001` = `<=` |
| SET | `100011` | SET |
| SLETI | `100101` | SLETI |
| DIVI | `100100` | DIVI |
| ADDI / SUBI | `001111` `010000` | ADDI / SUBI |
| BEQ | `010011` | BEQ |
| LW / SW | `011001` `011010` | LW / SW |
| LHD / SWI | `001001` `001010` | LHD / SWI (só via builtins `lerHD` / `escreveInstr`) |
| SECAO | `100111` | SECAO (só via builtin `definirSecao`) |
| QUANTUM / MFC0 | `101000` `101001` | QUANTUM / MFC0 (só via builtins `definirQuantum` / `lerEPC`, `lerCausa`) |
| LCD | `100110` | LCD (só via builtin `mostrarLcd`; frase no imediato, número no `rs`) |
| JUMP / JAL / JR | `011100` `011101` `001100` | J / JAL / JR |
| JALR | `001101` | JALR (só via `executar(variável)`; o mesmo opcode do SLL/MODI, que não são emitidos) |
| INPUT / OUTPUT | `100010` `100000` | INPUT / OUTPUTREG |

**Divergentes — o binário roda outra instrução:**

| Mnemônico | Opcode emitido | O que o hardware executa | Emitido hoje? |
|---|---|---|---|
| **MULTI** | `000101` | **OR** | **sim** (`x * constante`) |
| SGT / SGTI | `""` (vazio) | instrução truncada | não — o B-01 foi resolvido sem eles |
| SGET / ANDI / SGETI | `001010` | **SWI** (escreve na IRAM) | não |
| SDT / ORI / SDTI | `001100` | JR | não |
| SLL / MODI | `001101` | JALR (funciona desde 2026-12-06: salta para o `rs` e grava o `$ra`) | não |
| SRL / BLTZ | `001110` | LA | não |
| MOD / BGTZ | `001111` | ADDI | não |
| SLTI | `000111` | SRL | não |
| BEQZ | `010111` | BLT | não |
| BNE | `011000` | SLET | não |
| LUI | `010101` | BGT | não |
| SETI | `001011` | MOVE | não |

Ao adicionar suporte a uma instrução nova, **confira o opcode contra `Controle.v` antes** — a maior
parte da tabela em `binario.c` nunca foi validada.

### Endereçamento de labels

`criaLabel()` grava `numLinhas`, que é o índice **base 1** da próxima instrução. `binario.c` grava
`pegaLinhaLabel(...) - 1` para converter ao PC base 0 — em `JUMP`, `JAL` e `BEQ`. Se você criar um
novo tipo de instrução com destino, **não esqueça o `-1`**.

---

## 6. Estado real

**O corpus são 10 programas** em `entradas/`, com o `.bin` correspondente em `binarios/`. Todos
validados end-to-end em simulação (`sim/run.sh todos`), incluindo casos de borda (ver
`../ProcessadorMips/CLAUDE.md` §8):

`imprime21` `areaTriangulo` `contador` `volume` `factorial` `fibonacciI` `primo` `maiorArray`
`buscaArray` `potencia`

Fora do corpus, `entradas/so.c` → `binarios/so.bin` é o **SO do Marco 3** (376 instruções, desde
2026-12-08; antes era o menu do Marco 2). Uma rodada só: pergunta nas chaves o modo (0 = um depois
do outro, 1 = preempção com quantum 32; era 16 até 2026-12-08), quantos programas e quais slots (0..9; slot inválido, vazio
ou repetido é ignorado e a pergunta se repete), roda cada programa uma vez e termina no `HALT` do fim
do `main`. Round-robin pela tabela `pcs[10]`: recopia o slot do HD para a IRAM [896..1023] quando
troca de programa (relocando `J`/`JAL`/`BEQ` em +896), `definirSecao(k+1)`, restaura os
registradores (`restauraContexto(1984)`, uma área sempre zerada, no começo; a área do programa,
`base + 192`, nas retomadas) e `executar(pcs[k])`. Na volta, `lerCausa()`: 1 = terminou, 2 = timer
(`salvaContexto` e `lerEPC()`). O LCD mostra cada passo (`mostrarLcd`); não há mais o `output(999)`.
Teste: `sim/run.sh so <programa> [inputs]` (um programa, entra com `0 1 0`) ou `sim/run.sh menu <modo>
<quantos> <slots...> [inputs]`. O `so.bin` não vai para o HD: ele é o
`test.txt` da IRAM; o HD (`gera_hd.py`) guarda só os programas.

Os programas antigos (`gcd`, `input`, `input2`, `inverterArray`, `fibonacci` recursivo, `soma`,
`sub`, `div`, `quadrado`, `somaNumeros`, `entrada`, `so`, e o `sort` — 154 instruções, não cabia na
área de usuário do SO) foram removidos. O `potencia` atual é um programa novo, iterativo. Citações a eles
em `BUGS.md` são históricas.

**`>`, `>=`, `!=` funcionam** desde a correção do B-01, montados com `SLT`/`SLET`/`SET` (o hardware
não precisou mudar). `maiorArray` agora dá o resultado certo. Constante à esquerda funciona nas
comparações, mas **não em `-` e `/`** (B-33). Comparação entre duas constantes é resolvida na
compilação por `dobraConst()` (vira um `ADDI` com 0 ou 1).

**Frágil:** recursão (`factorial`) funciona por sorte — os quads `empilha`/`desempilha` são gerados
mas o assembler os ignora (corpos vazios), então registradores vivos não são salvos na chamada
(B-11).

**LCD:** o antigo `setLcd` (sem hardware, B-16) virou o builtin `mostrarLcd` em 2026-12-08, com a
instrução `LCD` decodificada no processador e o módulo `../ProcessadorMips/LCD.v`.

**Builtins** — chamadas sem declaração que o `assembler.c` traduz direto em instrução, sem salvar
registradores. A lista está em `ehBuiltin()` (`util.c`), usada pelo semântico e pelo intermediário;
a tradução fica no tratamento de `call` em `assembler.c`.

| Builtin | Vira | Retorno |
|---|---|---|
| `input()` | `INPUT $rf` + `OUTPUT $rf` (o eco é o B-28) | em `$rf` |
| `output(v)` | `OUTPUT` (constante passa por `$aux`) | — |
| `lerHD(e)` | `LHD $rf, e($zero)` ou `LHD $rf, 0(reg)` | em `$rf` |
| `escreveInstr(e, v)` | `SWI v, e($zero)` ou `SWI v, 0(reg)` (constante `v` passa por `$aux`) | — |
| `executar(e)` | constante: `JAL e` (alvo numérico absoluto); variável: `JALR reg` (desde 2026-12-08, era `JR`). Os dois gravam o `$ra` do SO, para onde o `HALT` e o timer voltam | — |
| `definirSecao(s)` | `SECAO reg` (constante passa por `$aux`): a RAM do programa passa a ser a seção `s` | — |
| `lerEPC()` | `MFC0 $rf, 0`: onde o programa parou (o pc em que o SO o retoma) | em `$rf` |
| `lerCausa()` | `MFC0 $rf, 1`: por que voltou ao SO (1 = `HALT`, 2 = timer) | em `$rf` |
| `definirQuantum(q)` | `QUANTUM reg` (constante passa por `$aux`): o programa roda `q` instruções e volta ao SO; 0 desliga a preempção | — |
| `salvaContexto(e)` | 31 × `SW u<r>, r(e)`, r = 1..31: `RAM[e + r]` ← registrador r **do programa** | — |
| `restauraContexto(e)` | 31 × `LW u<r>, r(e)`: registrador r do programa ← `RAM[e + r]` | — |
| `mostrarLcd(f, n)` | `LCD reg, f` (`n` constante passa por `$aux`): o LCD mostra a frase `f` com o número `n`. A frase tem de ser **constante** (vai no imediato); variável dá erro na compilação. Tabela de frases no `../ProcessadorMips/LCD.v` | — |

Nos dois últimos, `u<r>` é o registrador **32 + r**, que no SO é o registrador r do programa (bit 5 do
banco, `../ProcessadorMips/CPU.v`). São os únicos pontos do compilador que geram registrador ≥ 32; o
`assembly.txt` os imprime como `u1`..`u31` (`ListaRegStr` tem 64 nomes). Endereço constante passa por
`$aux`. Cada um custa 31 instruções (32 com constante): o número do registrador vai dentro da
instrução, então não dá laço.

`lerHD`, `escreveInstr` e `executar` são do SO (`../ProcessadorMips/PLANO-SO.md`, item 8), e
`definirSecao`, `salvaContexto` e `restauraContexto` também (item 15); `lerEPC`, `lerCausa` e
`definirQuantum` são os da preempção (Marco 3), e `mostrarLcd` mostra o menu e o programa que está
rodando. Testados por um rascunho do SO que rodou `contador`,
`factorial` e `fibonacciI` em round-robin com quantum 16: 23 preempções e os resultados certos
(5..1, 120, 55). Nenhum checa o número de
argumentos — o semântico não faz isso para função nenhuma (B-22). Endereço constante acima de 8191
sai errado (B-13).

**Não há testes unitários.** A regressão é a bateria de simulação: `../ProcessadorMips/sim/run.sh todos`.

---

## 7. Armadilhas ao editar

1. **`malloc(strlen(s) * sizeof(char))` seguido de `strcpy` está em ~30 lugares** e falta o `+1` do
   terminador. Ao copiar código existente você propaga o bug. Sempre `strlen(s) + 1`.
2. **Buffers são usados sem inicializar.** `cria_label()` faz `strcat` em memória fresca de `malloc`;
   `binario.c` idem no ramo `INPUT`. Hoje passa porque o glibc devolve página zerada. As 460 linhas
   de `binarios/*.bin` têm exatamente 32 caracteres — o binário está certo **por sorte**, não por
   construção. Qualquer mudança no padrão de alocação pode quebrar tudo de uma vez.
3. **`insereQuad()` libera registradores como efeito colateral** (`intermediario.c:108-123`), com
   base no opcode. Se adicionar uma operação nova que consome registradores, ela precisa entrar
   nessa lista — senão os registradores vazam e você esgota os 26 disponíveis.
4. **Erros semânticos não abortam a compilação.** `insertNode()` só faz `printf`; a flag `error`
   (`main.c:15`) nunca é lida; `main()` sempre retorna `0`. Um programa com variável não declarada
   segue direto para a geração de código.
5. **Sempre teste `arg.type` antes de ler `conteudo.nome`.** Vários pontos do assembler assumem
   `String` e desreferenciam um `int` como ponteiro quando recebem `Const` (B-05).
6. **O `Makefile` esconde todos os avisos** (`gcc -c *.c`, sem `-Wall`). Ao mexer, compile com
   `gcc -c -Wall -Wextra *.c` para ver o que o build normal engole.
7. **`YYSTYPE` é `TreeNode*`** (`parser.y:15`) e as ações usam `tokenString` (global do lexer) para
   pegar o texto do token. Isso só funciona porque bison faz *default reduction* sem lookahead nos
   estados de `id : ID` e `fator : NUM`. Adicionar produções que criem conflito nesses estados
   quebra os nomes de identificadores de forma não óbvia.

---

## 7.1 Para onde o projeto está indo

Há um **sistema operacional** em construção sobre este par compilador+processador. Ele afeta o
compilador em pontos concretos: builtins novos (`lerHD`, `escreveInstr`, `executar`, `definirSecao`, `salvaContexto`,
`restauraContexto` e, no Marco 3, `lerEPC`, `lerCausa`, `definirQuantum` — ✅ todos feitos), o
`executar` com destino em registrador gravando o `$ra` (`JALR`, H-09 do processador, corrigido em
2026-12-06; o compilador gera `JALR` desde 2026-12-08). O `so.c` do Marco 3 está escrito (§6; chamava `so.txt` até 2026-12-09). (O
preâmbulo com `$sp` absoluto saiu do plano: o `restauraContexto(1984)`, de uma área sempre zerada,
começa o programa com `$sp = 0`.) O
prólogo do `main` e as flags de relocação de dados saíram do plano em 2026-11-03: o programa volta
pelo `HALT` (o hardware salta para o `$ra` do SO) e a RAM passa a ser seccionada por processo no
hardware. Além disso, dois bugs deste `BUGS.md` viraram **pré-requisitos** — B-12 (ainda aberto) e
B-01 (✅ corrigido).

**Ver `../ProcessadorMips/PLANO-SO.md`** antes de mexer em `assembler.c` (prólogo/epílogo, mapa de
memória) ou nos geradores de código.

---

## 8. Bugs conhecidos

Ver **`BUGS.md`** — 33 itens priorizados por severidade, com `arquivo:linha`, reprodução e correção
sugerida. Críticos ainda abertos: B-02 (registradores aliasando `$sp`/`$fp`/`$ra`), B-03 (`MULTI`
executa `OR`), B-04 (segfault em vetor local), B-05 (segfault em condição constante) e B-33 (só em
`-` e `/`).

**Corrigidos:** ~~B-06~~ (`HALT`, nos dois lados — o compilador emite e o hardware para, H-04) e
~~B-01~~ (`>`/`>=`/`!=`). O B-33 está corrigido nas comparações.

---

## 9. Manter a documentação em dia

**Toda mudança no projeto atualiza os `.md` afetados na mesma tarefa**, aqui e em
`../ProcessadorMips`. Estes arquivos são o mapa do projeto; documentação desatualizada engana mais
do que nenhuma. Ao terminar uma mudança, confira:

- **`BUGS.md`** (deste repo e do processador): marcar corrigido/parcial, atualizar `arquivo:linha`,
  o resumo do topo e a ordem de correção. Bug novo encontrado → item novo com repro.
- **`CLAUDE.md`** (os dois): §6 Estado real, contagens (instruções, programas, opcodes), tabelas de
  opcode e exemplos que citem arquivos.
- **`../ProcessadorMips/PLANO-SO.md`**: itens feitos, pendências que bloqueiam, números de tamanho.
- **`../ProcessadorMips/sim/run.sh`**: a lista do `todos` precisa bater com `entradas/`.
- Números citados nos docs (instruções, ciclos, saídas) vêm de execução real, não de estimativa.
