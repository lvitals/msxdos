# COMMAND.COM — comandos internos

Esta é a especificação funcional da tabela `CMDTAB` de `command/tables.c`.
Ela descreve o único `COMMAND.COM`, o mesmo em todos os meios. Colchetes
indicam parâmetros opcionais; `...` permite repetição; `origem` e `destino`
aceitam os nomes, caminhos e curingas reconhecidos pelo parser DOS.

A tabela tem 77 entradas, nesta ordem:

```text
IF CD RD MD CDD CLS CPU DEL DIR END ERA IFF MEM REM REN SET VER VOL
BEEP BOOT COPY DATE DIRB ECHO ELSE EXIT FREE GOTO LOCK MODE MOVE
PATH POPD THEN TIME TYPE ALIAS ATDIR BASIC CHDIR COLOR ECHOS ERASE GOSUB
HERTZ INKEY INPUT MKDIR MVDIR PAUSE PUSHD RESET RMDIR RNDIR SHIFT ASSIGN
ATTRIB CDPATH CONCAT DSKCHK ENDIFF FORMAT MAPDRV MEMORY RALLOC RENAME
RETURN VERIFY BUFFERS DEVINFO DRIVERS DRVINFO HISTORY RAMDISK Z80MODE
SHELLRAM YENSLASH
```

Algumas instruções `CALL` do kernel também rodam como comandos, sem o
`CALL` (veja [kernel.md](kernel.md#basic-e-call-system)). A ajuda de cada
tópico para o usuário está em [`help/`](../../../help/).

## Arquivos, diretórios e volumes

| Comando | Sintaxe aceita | Recursos e efeitos |
|---|---|---|
| `CD`, `CHDIR` | `CD [unidade:][caminho]` | Consulta ou altera o diretório corrente. Pesquisa `CDPATH`; aceita `-` para retornar ao diretório anterior. |
| `CDD` | `CDD [unidade:][caminho]` | Como `CHDIR`, alterando também a unidade corrente. |
| `PUSHD` | `PUSHD [unidade:][caminho]` | Empilha o diretório atual e muda para o destino. Sem destino, troca com o topo. |
| `POPD` | `POPD` | Restaura e remove o diretório no topo da pilha. |
| `MD`, `MKDIR` | `MD caminho` | Cria um diretório. |
| `RD`, `RMDIR` | `RD caminho... [/S] [/P] [/H]` | Remove diretórios; `/S` remove também o que há dentro (só no modo DOS 1), `/P` pede confirmação e `/H` inclui ocultos e de sistema. |
| `DIR` | `DIR [arquivo...] [/W] [/2] [/S] [/P] [/H]` | Lista diretórios; `/W` usa formato largo, `/2` duas colunas, `/S` percorre subdiretórios (cada um com seus arquivos, como no MS-DOS 5), `/H` inclui os ocultos e os de sistema e `/P` pagina. Tamanhos seguem `DIRK`. |
| `DIRB` | `DIRB [arquivo...] [/W] [/2] [/S] [/P] [/H]` | Mesmo mecanismo de `DIR`, forçando tamanhos em bytes. |
| `VOL` | `VOL [unidade:] [rótulo]` | Consulta ou altera o rótulo do volume. |
| `FREE` | `FREE [unidade:]` | Exibe capacidade total, usada e disponível. |
| `COPY` | `COPY origem... destino [/T]` | Copia um ou mais arquivos; aceita curingas e concatenação de fontes. `/T` preserva data/hora conforme o modo do copiador. |
| `CONCAT` | `CONCAT origem... destino [/V] [/A] [/B] [/H] [/P] [/S]` | Concatena fontes; `/V` verifica, `/A` trata texto até `^Z`, `/B` usa binário, `/H` inclui ocultos e de sistema, `/P` confirma/pagina conforme o contexto e `/S` percorre subdiretórios (só no modo DOS 1). |
| `TYPE` | `TYPE arquivo... [/A] [/B] [/H] [/P] [/S]` | Mostra arquivos; suporta texto/binário, ocultos e de sistema (`/H`), paginação e busca recursiva (`/S`, só no modo DOS 1). |
| `DEL`, `ERA`, `ERASE` | `DEL arquivo... [/S] [/P] [/H]` | Exclui arquivos; aceita curingas, recursão (`/S`, só no modo DOS 1), confirmação e arquivos ocultos e de sistema (`/H`). |
| `REN`, `RENAME` | `REN origem novo_nome [/S] [/P] [/H]` | Renomeia arquivos, inclusive conjuntos selecionados por curingas. |
| `RNDIR` | `RNDIR origem novo_nome [/S] [/P] [/H]` | Variante de `RENAME` restrita a diretórios. |
| `MOVE` | `MOVE origem... destino [/S] [/P] [/H]` | Move arquivos para outro caminho/diretório (`/S`, só no modo DOS 1, os dos subdiretórios também). |
| `MVDIR` | `MVDIR origem... destino [/S] [/P] [/H]` | Variante de `MOVE` restrita a diretórios. |
| `ATTRIB` | `ATTRIB [{+\|-}{R\|H\|A}]... [arquivo...] [/S] [/P] [/H]` | Define ou remove os atributos de leitura, oculto e arquivamento (o de sistema não: um IO.SYS ou MSXDOS.SYS de sistema não dá a partida); sem `+`/`-` lista os arquivos com os atributos (sem arquivo: todos). `/S` inclui os subdiretórios. |
| `ATDIR` | `ATDIR {+H\|-H}... diretório... [/S] [/P] [/H]` | Variante de `ATTRIB` restrita a diretórios. |
| `FORMAT` | `FORMAT [unidade:] [opção] [/Q] [/X] [/S]` | Formata uma unidade; pode perguntar a unidade. `/Q` solicita formato rápido e `/X` não avisa antes de começar. `/S` também grava o setor de boot e copia `IO.SYS`, `MSXDOS.SYS` e `COMMAND.COM` da unidade de boot, que não pode ser a formatada. |
| `VERIFY` | `VERIFY [ON\|OFF]` | Consulta ou altera a verificação de gravação do DOS. |
| `DSKCHK` | `DSKCHK [ON\|OFF]` | Consulta ou altera a checagem de troca/estado de disco. |
| `LOCK` | `LOCK [unidade:] [ON\|OFF]` | Consulta ou altera o bloqueio da unidade quando suportado pelo driver. |

## Ambiente, shell e apresentação

| Comando | Sintaxe aceita | Recursos e efeitos |
|---|---|---|
| `SET` | `SET`, `SET nome`, `SET nome=valor`, `SET /P` | Lista, consulta, define ou remove itens do ambiente; `/P` pagina a listagem. |
| `ALIAS` | `ALIAS`, `ALIAS nome`, `ALIAS nome=texto`, `ALIAS /R`, `ALIAS /S arquivo`, `ALIAS /L arquivo` | Lista, consulta e define aliases; limpa, salva ou carrega o conjunto persistido. |
| `PATH` | `PATH [lista]`, `PATH + item...`, `PATH - item...` | Consulta, substitui, acrescenta, reordena ou remove diretórios da busca de programas. |
| `CDPATH` | `CDPATH [lista]`, `CDPATH + item...`, `CDPATH - item...` | Opera a lista usada para procurar diretórios por `CHDIR`. |
| `HISTORY` | `HISTORY`, `HISTORY /P`, `HISTORY /D`, `HISTORY tamanho` | Lista do mais antigo ao mais novo; `/P` pagina, `/D` limpa e `tamanho` redefine o buffer para 128–4095 bytes, limpando seu conteúdo. Requer `SHELLRAM` ativo. |
| `SHELLRAM` | `SHELLRAM [ON\|OFF] [/T]` | Consulta ou altera o uso do segmento mapper privado do shell; `/T` não persiste a escolha. |
| `YENSLASH` | `YENSLASH [ON\|OFF] [/T]` | Consulta ou altera a exibição de barra invertida no lugar do sinal de iene; `/T` é temporário. |
| `ECHO` | `ECHO [texto\|ON\|OFF]` | Mostra texto ou consulta/altera o eco de batch. |
| `ECHOS` | `ECHOS [texto]` | Mostra texto sem a terminação normal de `ECHO`. |
| `REM` | `REM [texto]` | Comentário; não produz efeito. |
| `PAUSE` | `PAUSE [mensagem]` | Mostra mensagem opcional e espera uma tecla. |
| `CLS` | `CLS` | Limpa a tela. |
| `COLOR` | `COLOR frente [fundo [borda]]` | Define cores de 0 a 15 pelas variáveis e rotina BIOS. |
| `MODE` | `MODE colunas [linhas]` | Seleciona 1–80 colunas e 1–26 linhas; rejeita mais de 40 colunas quando o VDP não suporta (MSX1). |
| `BEEP` | `BEEP` | Emite BEL. |
| `HERTZ` | `HERTZ 50\|60` | Seleciona a frequência do VDP em máquinas compatíveis; é inócuo no MSX1. |
| `INKEY` | `INKEY [prompt] %%nome [flags]` | Lê uma tecla para uma variável. Flags: `1` não espera, `2` esvazia o buffer e `4` grava o código hexadecimal; podem ser somadas (0–7). |
| `INPUT` | `INPUT [prompt] %%nome` | Lê uma linha editável para uma variável de ambiente. |
| `DATE` | `DATE [data]` | Consulta ou altera a data, respeitando o formato regional. |
| `TIME` | `TIME [hora]` | Consulta ou altera a hora. |
| `VER` | `VER` | Mostra a geração do MSX (MSXVER, 002Dh da BIOS, por RDSLT), a CPU (GETCPU no turbo R; Z80 nos demais), a versão do kernel e a da API MSX-DOS (`_DOSVER`; no modo MSX-DOS 1 só quando a Disk ROM mestre é a deste sistema, pela assinatura `DOS3` em 407Bh, e então `3.0 (MSX-DOS 1 mode)`; com outra Disk ROM DOS 1, `Not available` e `MSX-DOS 1`) e a do `COMMAND.COM` (definida na compilação). |

## Batch e controle de fluxo

| Comando | Sintaxe aceita | Recursos e efeitos |
|---|---|---|
| `IF` | `IF [NOT] condição [AND\|OR\|XOR condição...] [THEN] comando` | Executa uma linha condicional; suporta comparações, `EXIST`, negação, operadores booleanos e valores protegidos por `{...}`. |
| `IFF` | `IFF [NOT] condição [AND\|OR\|XOR condição...] [THEN]` | Abre bloco condicional aninhável. |
| `THEN` | `THEN` | Delimita o ramo verdadeiro de `IFF`. |
| `ELSE` | `ELSE` | Alterna para o ramo falso do bloco. |
| `ENDIFF` | `ENDIFF` | Encerra o bloco `IFF`. |
| `GOTO` | `GOTO rótulo` | Salta para um rótulo no batch atual. |
| `GOSUB` | `GOSUB rótulo [argumentos...]` | Chama sub-rotina de batch, com pilha limitada a oito níveis. |
| `RETURN` | `RETURN` | Retorna de `GOSUB`. |
| `SHIFT` | `SHIFT [/n]` | Desloca parâmetros do batch; `/n` escolhe o primeiro parâmetro afetado. |
| `END` | `END` | Termina o batch atual. |
| `EXIT` | `EXIT [código]` | Encerra esta invocação do shell com código opcional. |

## Memória, CPU, inicialização e BASIC

| Comando | Sintaxe aceita | Recursos e efeitos |
|---|---|---|
| `MEM` | `MEM` | Mostra o resumo de memória do sistema e do shell. |
| `MEMORY` | `MEMORY [/K] [/P]` | Mostra RAM total/livre/usada por mapper, TPA, histórico, aliases e swap do shell; `/K` usa KiB e `/P` pagina. |
| `BUFFERS` | `BUFFERS [quantidade]` | Consulta ou altera a quantidade de buffers do kernel. |
| `RAMDISK` | `RAMDISK`, `RAMDISK tamanho[K] [/D]`, `RAMDISK /D` | Consulta, cria/redimensiona ou destrói o RAM disk; arredonda para segmentos de 16 KiB. |
| `RALLOC` | `RALLOC`, `RALLOC unidade:`, `RALLOC unidade: ON\|OFF` | Lista unidades em modo de informação reduzida, consulta uma unidade ou alterna o modo que limita `_ALLOC` a 32 MiB; `ZALLOC=ON` permite informar zero livre sem varrer a FAT. |
| `CPU` | `CPU [Z80\|R800-ROM\|R800-DRAM]` | Consulta ou seleciona o processador/modo em turbo R; reporta indisponibilidade em outras máquinas. |
| `Z80MODE` | `Z80MODE slot[-subslot]\|0 [ON\|OFF]` | Consulta ou altera a troca para Z80 ao acessar o driver MSX-DOS indicado; `0` seleciona a Disk ROM mestre. Disponível no turbo R. |
| `BOOT` | `BOOT unidade:` | Define a unidade A:–H: usada na próxima entrada do sistema. |
| `BASIC` | `BASIC` | Restaura o estado necessário e retorna ao BASIC. |
| `RESET` | `RESET` | Executa a entrada de reset da BIOS. |

## Drivers, dispositivos e mapeamento

| Comando | Sintaxe aceita | Recursos e efeitos |
|---|---|---|
| `ASSIGN` | `ASSIGN`, `ASSIGN unidade:`, `ASSIGN origem: destino:` | Limpa todas as atribuições, consulta uma unidade ou cria/remove associação de unidades. |
| `MAPDRV` | `MAPDRV [/L] unidade: partição\|d\|u\|s [dispositivo] [slot[-subslot][:segmento]]`; `MAPDRV unidade: [/]arquivo [/RO]`; `MAPDRV /F lista` | Mapeia partição (`0` é dispositivo inteiro), restaura o mapa de boot (`d`), desmonta (`u`), procura partição a cada acesso (`s`) ou monta imagem. `/L` bloqueia após mapear; `/RO` monta arquivo somente para leitura; `/` força nome iniciado por dígito. `/F` executa cada linha de um arquivo de texto como os argumentos do `MAPDRV`, até o primeiro erro; linhas que começam com `;` são comentários. |
| `DRIVERS` | `DRIVERS` | Lista drivers instalados, slots e unidades associadas. |
| `DRVINFO` | `DRVINFO` | Exibe informação detalhada dos drivers e suas unidades/LUNs. |
| `DEVINFO` | `DEVINFO slot[-subslot][:segmento]\|0` | Enumera os dispositivos do driver MSX-DOS, mostrando fabricante, nomes, serial, tipo, capacidade e flags; `0` seleciona a Disk ROM mestre. |

## Nomes especiais

`MEM` e `MEMORY` são comandos diferentes. Os grupos `CD`/`CHDIR`,
`RD`/`RMDIR`, `MD`/`MKDIR`, `DEL`/`ERA`/`ERASE` e `REN`/`RENAME` são aliases
obrigatórios. `ATDIR`, `MVDIR` e `RNDIR` selecionam diretórios, enquanto seus
pares `ATTRIB`, `MOVE` e `RENAME` selecionam arquivos.

Esta especificação deve acompanhar mudanças em `CMDTAB` e nos parsers.
