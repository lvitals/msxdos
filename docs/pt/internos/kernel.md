# Internos do kernel

Este documento descreve como o kernel do msxdos é montado, instalado e
chamado. Leia antes a [arquitetura.md](../arquitetura.md) para a visão geral.

## Regras de projeto

Estas regras fazem parte da arquitetura. Uma mudança que quebre uma delas
pede uma decisão explícita.

- **Um kernel só.** Há uma implementação do BDOS, do sistema de arquivos e
  dos serviços do kernel. `build/kernel/msxdos.base` é a imagem canônica dos
  sete bancos, e `build/sys/MSXDOS.SYS` começa com uma cópia
  byte a byte dela. A única exceção é um kernel DOS 1 pequeno para 64 KiB sem
  mapper, depois dos sete bancos ([O kernel DOS 1](#o-kernel-dos-1)).
- **O meio nunca escolhe o kernel.** O disquete (`.dsk`) e a imagem de disco
  (`.img`) têm os mesmos `IO.SYS`, `MSXDOS.SYS` e `COMMAND.COM`. O meio só
  escolhe o bootstrap e o driver de bloco.
- **Sem ROM de sistema.** O projeto não tem ROM do MSX-DOS. O que vai na
  flash de um cartucho é só o firmware de partida de uma interface de disco,
  que não é um DOS (veja [Firmware de partida](#firmware-de-partida)).
- **O `IO.SYS` é só carregador.** Ele tem o bootstrap, o adaptador de
  hardware e o estado residente. Nunca implementa FAT, diretórios, handles
  nem FCBs.
- **Os drivers são a única variação por dispositivo:** a Disk ROM/BIOS para
  o disquete, e arquivos `.DRV` carregados do disco para IDE, SD e SCSI.
- **Um `COMMAND.COM` só,** completo e idêntico em todos os meios. Não há
  shell reduzido nem `.COM` substituto de comando interno.
- **Linguagem:** C99 com as extensões GNU que o alefc aceita. Assembly só em
  blocos `__asm` dentro de arquivos `.c`. Nada de `.asm`, `.s`, `.mac` ou
  `.inc`.
- **Compatibilidade:** o comportamento do MSX-DOS 1 e do MSX-DOS 2 em toda
  interface implementada.
- **Máquinas:** MSX1, MSX2, MSX2+ e turbo R. Nada no kernel pode supor MSX2
  (mapper, relógio, VDP) sem verificar.

## Memória necessária

| Máquina | Modo |
|---|---|
| 32 ou 48 KiB | não suportado: a máquina fica no Disk BASIC |
| 64 KiB sem mapper | modo DOS 1: [o kernel DOS 1](#o-kernel-dos-1), com a parte DOS 1 do `COMMAND.COM` |
| 128 KiB ou mais com mapper | kernel completo: os bancos revezam num segmento da mapper |
| 256 KiB ou mais | kernel completo com os nove segmentos reservados de uma vez |

Os bancos do kernel que rodam a cada chamada somam uns 58 KiB de código, mais
uns 7 KiB de dados: um kernel completo residente não cabe em 64 KiB com uma
TPA usável. Veja [trabalho-futuro.md](../trabalho-futuro.md#64-kib-sem-mapper).

## Bancos e segmentos

Os sete bancos de 16 KB são ligados numa passada só pelo `kernel/kernel.mem`.
Todo banco começa com o mesmo cabeçalho (número de bancos em `40FEh`, número
do banco em `40FFh`) e termina com o código de troca de banco em `7FD0h`.

| Banco | Começa com | Observações |
|---|---|---|
| 0 | rotinas de quadro do compilador (64 bytes) | chamadas ao banco 1 em `4140h`, depois o `init` com as entradas fixas do MSX-DOS 1 (`41E8h` em diante) nos endereços de sempre; a ligação com o driver em `7700h` e o `COMMON_INIT` em `7ED0h` |
| 1, 4, 6 | rotinas de quadro | a tabela de saltos do banco em `4140h` |
| 2 | o código que roda na RAM | copiado de `4100h` para `0000h` da página 0, então é ligado em `0000h` e não tem rotinas de quadro |
| 3 | a segunda parte do FDISK | copiada para a página 2 pela rotina em `4100h` |
| 5 | rotinas de quadro | entrada do FDISK em `4140h` |

Com o kernel completo instalado, o `IO.SYS` reserva nove segmentos da mapper:
os sete bancos, o `CODE_SEG` (o banco 2 materializado sem o cabeçalho) e o
`DATA_SEG` (variáveis fixas e heap).

## Como uma chamada ao BDOS roda

Durante uma chamada ao kernel o mapa de memória é:

| Página | Conteúdo |
|---|---|
| 0 (`0000h-3FFFh`) | `CODE_SEG`: o núcleo (banco 2) copiado para a RAM e executado ali |
| 1 (`4000h-7FFFh`) | o segmento de um dos bancos 0, 1, 3, 4, 5 ou 6 |
| 2 (`8000h-BFFFh`) | `DATA_SEG`: variáveis fixas do kernel e o heap (`RAM_PTR`) |
| 3 (`C000h-FFFFh`) | sistema: a área de página 3 do kernel (pilhas, código residente, `BUF_1..3`), o `IO.SYS`, o BIOS |

Uma chamada por `0005h`:

1. O residente do `IO.SYS` na página 3 copia FIBs e nomes que estejam na
   memória do programa para os seus buffers de página 3 (`sys/sys.c`,
   `BUFF1`..`BUFF3`). Ali a página 1 do programa ainda é visível.
2. Ele chama `F37Dh`. O `_BDOS_JUMP` (`kernel/bank6/download.c`) faz um
   CALSLT para `D_BDOS`, o `BDOS_GO` do banco 0 (`kernel/bank0/bdos.c`).
3. O `BDOS_GO` troca para a pilha do BDOS (página 3), copia os parâmetros
   para `BUF_1..BUF_3` e chama `GO_BDOS`.
4. O `_PUT_BDOS` guarda os slots e segmentos do programa (`P0_TPA..P2_TPA`),
   põe o `CODE_SEG` na página 0 e o `DATA_SEG` na página 2, e chama o
   `KBDOS` na página 0.
5. Na volta, o `_PUT_USER` restaura o que havia.

Pela entrada `F37Dh` (Disk BASIC), parâmetros na página 1 não são aceitos.

### Transferências de e para a TPA

- `Q_GET_SEGMENT` (`kernel/bank2/rw.c`) traduz um endereço do programa em
  "segmento + endereço na página 0", por `P0_TPA..P3_TPA`.
- `_P0_LDIR` (`download.c`) põe esse segmento na página 0, com interrupções
  desligadas, e copia de ou para os buffers da página 2.
- `_P0_CALL` põe o BIOS na página 0 para chamá-lo e depois devolve o
  `CODE_SEG`.
- `_IRQ` trata interrupções com o `CODE_SEG` ou com o segmento da TPA na
  página 0.

### Gateways dos hooks

O BIOS chama o `H.TIMI` (interrupção do timer) e o `EXTBIO` com a sua própria
chamada entre slots, que acharia a TPA na página 1. Por isso os dois hooks
saltam para gateways no código de página 3 do kernel (`_KG_TIMI`,
`_KG_EXTBIO` e `_kgate`, em `kernel/bank6/download.c`), que chamam o slot do
kernel.

- Enquanto um banco é lido para a janela, não há banco corrente, e o gateway
  volta sem entrar no kernel.
- Quem chama com a pilha abaixo da página 3 recebe a pilha do próprio
  gateway, porque a leitura de um banco para a janela passa pela página 2.
- O gateway tem de ser reentrante. Numa máquina de 128 KiB um banco é lido
  do disco durante uma chamada, a Disk ROM pode ligar as interrupções, e a
  interrupção do timer passa então pelo gateway com uma chamada ao `EXTBIO`
  ainda em andamento. Por isso o SP de quem chamou fica em IY e na pilha em
  uso, nunca numa variável fixa (o `tests/basic-dsk.msx1` cobre isso).
- Depois do trabalho de timer do próprio kernel, a cadeia segue pelo
  `TIMI_SAVE`. Quando um bootstrap publica o kernel sobre uma Disk ROM DOS 1,
  o `TIMI_SAVE` recebe o far call para essa ROM que estava no `H.TIMI`, e a
  ROM continua desligando o motor do drive. O bootstrap (`sys/overlay.c`)
  considera uma Disk ROM como DOS 1 quando a entrada dela no `HOOKSAV` não é
  um far call para ela mesma. Um hook para qualquer outra coisa, como o
  kernel DOS 2 que está sendo substituído, rodaria código obsoleto, e a
  cadeia termina ali.

### Interrupções aninhadas e o teclado

A BIOS liga as interrupções depois do `H.TIMI` e só então varre o teclado. Uma
interrupção atrasada por uma transferência de disco pode começar tão tarde que
a seguinte corta essa varredura. Se as duas varrem, a segunda muda a linha
escolhida na PPI, a primeira toma uma tecla apertada por solta, e a tecla entra
duas vezes (um segundo `RETURN` dava um prompt a mais). O `_IRQ` marca a
interrupção em `IRQ_STATE`, e o `TIME_IRQ`, quando já há uma no seu `H.TIMI`,
põe 2 em `SCNCNT`: a BIOS deixa a varredura para a interrupção seguinte.

## A camada do modelo de memória

Toda troca de memória passa por entradas com nome, para que a disposição da
memória possa mudar sem tocar nos locais de chamada:

- `kernel/memmodel.h`: `MM_ENTER`, `MM_LEAVE`, `MM_KERNEL`, `MM_KERNEL_HL`,
  `MM_BIOS_CALL`, `MM_TPA_ADDR`, `MM_TPA_COPY`, `MM_P1_COPY` e
  `MM_SLOT_COPY`. Hoje cada nome é a própria rotina de página 3 ou do
  núcleo.
- `kernel/kcore.h`: a camada de chamada ao núcleo, 65 nomes `K_*`. Os bancos
  1, 4 e 6 só chegam ao banco 2 por esses nomes (131 locais: 118 chamadas, 6
  saltos de cauda, 5 ponteiros de função em `kernel/bank1/kinit1.c` e uma
  escrita automodificável em `GE_BANK_VAR`, em `kernel/bank1/dosinit.c`).
- O `dostool xref` roda a cada ligação do kernel. Ele lê no mapa os globais
  dos objetos do banco 2 e faz o build falhar se algum for usado direto nos
  bancos 1, 4 ou 6.

Isso fixa a ABI de hoje como contrato: um nome `K_*` ou `MM_*` pode virar um
trampolim depois sem mudar nenhum local de chamada.

No sentido inverso, o banco 2 chega aos bancos de página 1 pelas entradas
fixas do cabeçalho (`C4PBK`/`BK4_ADD`, `CALBNK` em `4042h`, o mesmo endereço
em todo banco).

## Dados do kernel

Medido num MSX2 de 128 KiB, parado em `Q_F_DOSVER`:

| Item | Bytes |
|---|---|
| variáveis fixas (`B1CCh-BFFFh`) | 3 636 |
| heap alocado na partida (5 buffers de setor de 524 bytes, FABs, UPBs…), medido antes do FAT32 | 3 604 |
| **total na partida** | **~7 240**, mais 22 por unidade e 10 por arquivo aberto |

Tamanhos dos blocos do heap (`kernel/kvar.h`; cada bloco é o tamanho
arredondado para par, mais 2 bytes de cabeçalho):

| Estrutura | Tamanho | Bloco |
|---|---|---|
| buffer de setor | `BD_DESC_SIZE` 523 | 526 |
| unidade | `UD_SIZE` 128 | 130 |
| dispositivo | `DD_DESC_SIZE` 43 | 46 |
| arquivo aberto (FAB) | `FAB_DESC_SIZE` 66 | 68 |
| vetor de handles | `MAX_FILE_HANDLES`+1 = 64 | 66 |
| item de ambiente | nome + valor + 4 | par + 2 |

## O kernel DOS 1

Em 64 KiB sem mapper, quem atende o `0005h` é o `kernel/dos1/dos1.c`, e a Disk
ROM fica só com o hardware (`DSKIO`, `DSKCHG`, `GETDPB`). O modo DOS 1 é assim
igual em toda máquina.

- **Alcance:** FAT12, FCB, funções `00h`-`1Bh`, `21h`-`24h`, `26h`-`28h` e
  `2Ah`-`30h`. Sem subdiretórios, handles nem ambiente. Foi escrito a partir da
  documentação pública e de testes de comportamento, não do código de outro
  kernel. É em assembly: em C não cabia.
- **No disco:** em `1C000h` do `MSXDOS.SYS`, depois dos sete bancos, com a sua
  tabela de relocação (`dostool relocs`). No `IO.SYS` não há lugar, porque o
  setor de boot carrega no máximo 15 872 bytes.
- **Na memória:** duas partes, movidas por página (`sys/dos1.c`). O `IO.SYS`
  não fica: o kernel toma o lugar dele e carrega o `COMMAND.COM` sozinho. A
  primeira parte acaba abaixo das rotinas de slot que a Disk ROM guarda de
  `(DOSHIM)`, `F34Bh`, até o `HIMEM`. A segunda, com as variáveis e a pilha,
  fica nos buffers de FAT da Disk ROM.
- **Um buffer de FAT só** serve a todas as unidades; por isso, com arquivos
  abertos em duas unidades, as FATs são relidas a cada troca. Isso só é feito
  se os buffers da Disk ROM estão onde se espera: a partir do `HIMEM`, 1537
  bytes cada, um por unidade. Senão cada unidade fica com o seu, e a segunda
  parte vai para baixo das rotinas de slot, com 1 280 bytes a menos de TPA.
- **Custo, medido** em um MSX1 de 64 KiB no fMSX com duas unidades: o `(0006h)`
  que um programa vê vai de `C960h`, com o kernel da Disk ROM, para `C360h`. A
  TPA vai de 51 296 para 49 760 bytes.
- **Instalação:** `sys/dos1.c`. O kernel da Disk ROM continua, com o `IO.SYS`,
  se ela for DOS 2, ou se o nosso não estiver no `MSXDOS.SYS`.
- **BASIC:** o `BASIC` devolve os discos ao kernel da Disk ROM, e o
  `CALL SYSTEM` instala o nosso de novo.

**Ferramentas de disco no kernel DOS 1.** `CHKDSK`, `DISKCOPY`, `UNDEL`, `DELALL`
e `FIXDISK` chamam `D2CALL` (`tools/lib/dos2on1.c`) no lugar de `0005h`. Num
kernel DOS 2 ele só salta para lá. Num DOS 1 ele faz as funções que faltam:
`_DPARM` pelo setor de boot, `_RDDRV` e `_WRDRV` por `2Fh` e `30h`, `_DEFER` e
`_TERM` com o texto do erro. `dos2path.c` traz as funções de caminho para o
`UNDEL`, e `dos2fmt.c` as de `_FORMAT` para `DELALL` e `FIXDISK`. Um setor para
memória abaixo de `8000h` passa pelos últimos 512 bytes da TPA, porque a ROM
fica na página 1 durante uma chamada de disco. `FORMAT` é um comando do shell
DOS 1 (`command/c/cmd2.c`): chama `CHOICE` e `DSKFMT` da Disk ROM. Num disco com
identificação de volume, apagar nesse shell preserva a última cópia da FAT e a
primeira letra do nome, como faz o MSX-DOS 2. O kernel faz o mesmo para um
programa que apaga por FCB (`DELBEG` e `DELEND` em `kernel/dos1/dos1.c`), e o
`UNDEL` também acha esses arquivos.

**Funções de arquivo por handle.** `XCOPY`, `FSIZE`, `MKDSK`, `CONCLUS` e
`EDLIN` também são ligados com `tools/lib/dos2file.c`: as funções de diretório,
handle e caminho do MSX-DOS 2 sobre o `command/c/fs.c`, que trabalha com
setores. São seis handles a partir do 5, `NUL` é o único dispositivo e os
arquivos vão até 32 MiB. Ele usa 1536 bytes no fim da TPA e uns 17 KB em cada
programa.

**O shell DOS 1 fica em duas partes** do `COMMAND.COM`. A primeira é lida
depois de cada programa. A segunda (`command/c/sh2.c`) tem os comandos menos
usados e é lida do disco cada vez que um deles é digitado: `ALIAS /S` e `/L`,
`ASSIGN`, `ATDIR`, `ATTRIB`, `BOOT`, `BUFFERS`, `COLOR`, `DATE`, `DRVINFO`,
`DSKCHK`, `FORMAT`, `FREE`, `HERTZ`, `HISTORY`, `LOCK`, `MEM`, `MODE`, `MOVE`, `MVDIR`, `POPD`,
`PUSHD`, `RD`, `TIME`, `VER`,
`VERIFY`, `VOL` e `YENSLASH`.

- Os aliases e o histórico (256 bytes cada) ficam na área de trabalho acima da
  TPA, e por isso continuam depois dos programas. Não continuam depois do `BASIC`.
- **A linha digitada** (`askline` em `command/c/sh.c`) é editada pelo shell, e
  não pela função `0Ah`: o histórico, e o `TAB` para os nomes, com o código de
  diretórios do próprio shell. `CSTYLE` diz se o texto é inserido ou sobrescrito.
- **Redirecionamento e pipes** (`command/c/redir.c`): um bloco abaixo do shell
  toma o lugar da entrada do DOS e leva as funções de console para um arquivo,
  ou as traz dele. Vale também para programas que escrevem por `0005h`. O
  arquivo de entrada tem até 64 KB, e o de saída até 64 clusters. O eco de
  uma tecla lida com a função `01h` continua indo para a tela.
- **`LOCK`, `DSKCHK`, `ASSIGN` e `BUFFERS`** (`command/c/hooks.c`): o kernel não
  tem bytes livres, então três instruções dele na RAM são mudadas para passar
  por código na área de trabalho. Precisam do nosso kernel e são desfeitas
  quando o BASIC começa. Um erro de disco abortado não destrava o drive. Cada
  buffer toma 512 bytes da TPA, e só são criados os que cabem.

Ele dá as mesmas respostas que o kernel de uma Disk ROM (`tests/dos1fn.c`),
exceto que:

- a `24h` calcula o registro aleatório como na documentação; a da ROM dá sempre 1;
- um arquivo só de leitura não pode ser sobrescrito, apagado nem renomeado;
- não se cria um arquivo com o nome de um diretório;
- o TAB conta a coluna como as outras funções.

## Instalação e publicação

O `IO.SYS` instala o kernel como uma transação. Nada fica visível para os
programas antes de todos os passos passarem, e qualquer falha volta ao estado
da partida.

1. **Carga.** O `sys/overlay.c` abre o `MSXDOS.SYS`, confere o tamanho
   (114 688 bytes, e depois o kernel DOS 1), as assinaturas `AB` e `DOS3` e os cabeçalhos e IDs dos
   sete bancos, e o lê como uma sequência contígua de setores.
2. **Reserva.** Ele detecta a mapper (EXTBIO `0401h`/`0402h`), reserva os
   segmentos e carrega os bancos. O `RAM_CHGBNK` é aplicado só às cópias em
   RAM, e o banco 2 é materializado no `CODE_SEG`.
3. **Registro.** O `KERNEL_INSTALL_STATE`, na parte residente do `IO.SYS`,
   guarda os segmentos, slots, unidade, setor de origem e tabelas da mapper.
   O slot do driver vem do `DRVTBL`, não do slot que estava na página 1
   quando o setor de boot rodou.
4. **Autotestes.** Quatro testes obrigatórios rodam sobre o estado retido:
   ler o último banco pelo driver retido; um setor impossível tem de falhar;
   ler a versão por `D_DOSVER` do banco 0; um ciclo `ALL_SEG`/`FRE_SEG`. A
   máscara do resultado fica em `KIS_SELFTEST`. O
   `tests/kernel-preflight.out` a confere.
5. **`COMMON_INIT`.** Chamado por um descritor com versão, ele monta as
   tabelas da mapper e de segmentos, os buffers, a `UC_TAB` e uma imagem da
   área fixa da página 3 (`F1C9h-F37Fh`) e da área de página 3 do kernel, no
   `DATA_SEG`. Nesta etapa a página 3 real só é lida.
6. **Publicação.** Só depois que o `KINIT` dá certo, a imagem da página 3, os
   hooks, `0005h`/`F37Dh` e as entradas da página 0 são gravados de uma vez.
   O instalador transitório é descartado, e a memória dele volta à lista
   livre (`tests/stage-free.msx2`).

O kernel guarda até quatro registros de mapper mais o registro nulo
(`IO_MAP_RECORDS`, em `sys/sys.h`). Eles ficam no topo da área de página 3 do
kernel, além do que o kernel pode usar dela (`IO_P3_CAPACITY`), e por isso
não tiram nada da TPA. Um turbo R com mapper externa tem dois: a interna é a
mapper primária, e a externa dá segmentos livres ao sistema. Uma máquina com
mais de quatro mappers é recusada, para que nenhuma memória fique invisível
ao kernel.

Num MSX1 de 64 KiB com uma mapper de cartucho (SD Mapper com a RAM ligada), o
`IO.SYS` primeiro leva as quatro páginas para a mapper maior
(`OVERLAY_MOVE_RAM`) e depois instala o kernel ali (`tests/floppy-sdmram`).

### Indicação de progresso na partida

Enquanto carrega, o `IO.SYS` mostra o progresso depois de "Starting
MSX-DOS" nas telas de texto (SCREEN 0 e 1): um spinner (`- \ | /`) que gira
um passo a cada leitura, com um ponto a mais antes dele a cada volta.
Quando a linha enche, os pontos continuam no começo da próxima. As leituras
longas vão por cilindros de 18 setores, para o spinner continuar girando
sem custar uma volta do disquete. Nas máquinas japonesas a fonte mostra a
barra invertida como `¥`.

A maioria das leituras roda com as interrupções desligadas, então a
indicação vai direto para a VRAM. O código não custa TPA: as mensagens
residentes (`sys/messages.c`, `RD_FEED`) têm só uma pequena porta de
entrada, e o instalador copia o código em si (`RD_IMAGE` em
`sys/overlay.c`) para o topo da TPA, na página 3, e aponta a porta para
ele. O instalador o chama, o `RAM_LOAD_BANK` o chama quando o kernel traz
um banco para a sua janela (com 128 KiB), e ele lê o COMMAND.COM da
primeira vez, em pedaços, parando abaixo de si; depois fecha a porta, e
essa memória volta a ser TPA. Quando o topo da TPA não está na página 3 (a
página 2 é a janela do instalador), não há indicação. Os pontos e o
spinner existem só na tela e são relidos a cada passo: com 128 KiB, a
página 3 passa um tempo como cópia em outro segmento, e uma variável ali
existiria duas vezes.
Quando o COMMAND.COM foi lido, o mesmo código tira o spinner, põe o cursor
onde ele estava e termina a linha, e o prompt vem abaixo dos pontos. Quando
não houve indicação, o COMMAND.COM (`BOOTLINE` em `command/start.c`)
termina a linha.

## BASIC e CALL SYSTEM

O Disk BASIC é o do próprio kernel, nos bancos em RAM. Quando o usuário digita
`BASIC`, o kernel põe a página da Disk ROM de volta na página 1, e o
`CALL SYSTEM` carrega o `IO.SYS` de novo no mesmo lugar. O `IO.SYS` acha o
kernel publicado e inicia o mesmo `COMMAND.COM` (`tests/basic-roundtrip.*`,
`tests/basic-dsk.*`).

Algumas instruções `CALL` do kernel também funcionam como comandos do shell,
sem o `CALL`: `FDISK`, `MAPDRVL`, `LOCKDRV`, `IDRIVER`, `UDRIVER`,
`SETSCREEN`, `CURDRV` e `MSXDOS` (`command/tables.c`,
`KCALLTAB`). O shell entra no BASIC com `_NOME(...)` no buffer em `80h`. O
kernel executa a linha sem título e sem limpar a tela, e volta ao DOS como o
`CALL SYSTEM`, também depois de um erro (`tests/shell-call.msx2`).

## Espaço livre no FAT16

`DIR`, `FREE`, `_DSPACE` e `_ALLOC` contam os clusters livres lendo a FAT
inteira a cada vez. No FAT16, o `FAST_F16` (`kernel/bank2/misc.c`) grava os
buffers sujos da unidade, toma emprestado um segmento de sistema da mapper, lê
a FAT nele em blocos de 32 setores e conta com um laço desenrolado. Sem
segmento livre, ou com erro de leitura, o caminho antigo (`ALLOC_LOOP`) faz o
trabalho. Num FAT16 de 65 mil clusters, o `DIR` passou de 8,2 s para 3,8 s no
fMSX.

## Drivers de bloco (`.DRV`)

Um arquivo `.DRV` é um driver em RAM da interface de driver v3 (consultas 6 e
7, `_DRVRO`). Ele é ligado em `4100h` e roda do seu próprio segmento da mapper
na página 1, então chega aos registradores da interface por `RDSLT`/`WRSLT` e
copia blocos de 512 bytes com uma rotina posta na pilha.

- `DEVICE=caminho` no `CONFIG.SYS` o carrega na partida, com mensagens no
  estilo do MS-DOS (`Bad or missing <arquivo>`, falta de memória, linha
  desconhecida).
- A rotina de timer é opcional. O kernel só percorre a lista de drivers em RAM
  na interrupção se algum deles a pediu (`RDRVTM`), porque ler a lista toma
  boa parte do tempo entre duas interrupções.
- A assinatura é `MSXDOSv3_DRIVER` (16 bytes em `4100h`).
- Cada dispositivo de setores ganha uma letra para a primeira partição. As
  outras partições são mapeadas com `MAPDRV`.
- Partições FAT16 de até 4 GB, e discos de mais de 4 GB (partições depois do
  setor `800000h`), funcionam nos dois drivers.

## Firmware de partida

O firmware na flash de uma interface (`firmware/core.c` mais a parte do
hardware) funciona como a BIOS de um PC. Ele não conhece sistema de arquivos:

1. No INIT do cartucho, a menos que ESC esteja apertado, ele inicializa os
   dispositivos. O dispositivo da partida é o primeiro cujo setor 0 começa
   com um salto do Z80 (`JR` 18h ou `JP` C3h) e termina com `55h AAh`.
2. No `H.STKE`, que o BASIC chama depois de inicializar todos os cartuchos,
   ele monta um ambiente mínimo (RAM nas páginas 0-2, as rotinas de slot na
   página 0, um BDOS só de console em `0005h`/`F37Dh`). Depois carrega o
   setor 0 em `C000h` e salta para lá com A = dispositivo e IX = descritor.
3. O MBR (`boot/mbr.c`) se muda para `C200h`, carrega o primeiro setor da
   partição ativa em `C000h` e entra nele pelo salto `EBh xx`.
4. O setor de boot (`boot/bootsect.c`) acha o `IO.SYS` na raiz e o carrega em
   `0100h`.

O descritor de partida (`"MSXBOOT2"`, 32 bytes abaixo de `(0006h)`) é a
interface de setores do código de partida e do sistema, como o INT 13h de um
PC:

| Offset | Conteúdo |
|---|---|
| +0 | `"MSXBOOT2"` |
| +8 | `JP`: lê A setores, do setor BC DE (B é o byte mais alto) mais a base em +14, do dispositivo em +19, para HL (fora da página 1); devolve A = 0 se leu, 1 se deu erro |
| +11 | `JP`: reservado (devolve A = FFh) |
| +14 | 4 bytes: a base dos setores de +8; 0 na partida, o MBR põe ali o começo da partição |
| +18 | o slot da interface |
| +19 | o dispositivo de +8 (1 ou 2): o da partida |
| +20 | 11 bytes: o nome do driver da interface, como numa entrada de diretório (`SDMAPPERDRV`) |
| +31 | o slot da RAM |
| +32 | a entrada do BDOS (só console) |

**Dar a partida em outro sistema operacional:** grave no setor 0 código Z80
que comece com `JR` ou `JP` e termine com `55h AAh`. Ele roda em `C000h` (pode
usar até `C3FFh`; a pilha está em `F51Fh`) e lê o que precisar pelo
descritor. Também pode manter o MBR do msxdos e pôr só o seu setor de boot na
partição ativa, começando com `EBh xx`, com `xx` de `1Ch` a `7Fh` (o código
fica em `C002h+xx`).

A imagem do firmware traz a assinatura `MSXDOSFW` em `4010h`, e em `4018h` um
ponteiro para a identificação do hardware (`SDMAPPERv1`, `SDMAPPERv2`,
`SUNRISE`). O `SDMUPD.COM` a usa para reconhecer as imagens.

## Biblioteca de ajuda

Os tópicos de `help/*.txt` (no máximo 39 colunas) são empacotados pelo
`dostool helplib` no `HELP.LIB`:

- um diretório: nome (até 9 letras), posição, tamanho comprimido e real;
- um dicionário de 4 KB com as linhas que mais de um tópico tem;
- cada texto comprimido com um LZ simples: literais `00h-7Fh`; cópias de 3 a
  66 bytes, `80h-BFh` com 1 byte de distância e `C0h-FFh` com 2. Uma cópia
  pode alcançar o dicionário, posto logo antes do texto.

O gerador confere cada tópico descomprimindo-o, e limita dicionário + texto +
comprimido a 16 KB. O `HELP.COM` (`tools/c/help.c`) descomprime o tópico na
TPA e para a cada tela cheia. Uma tela com menos de 40 colunas passa a 40. Ele
roda nos dois kernels: no DOS 1, lê o disco por `command/c/fs.c`, como o
`XDIR`. O que só funciona no kernel DOS 2 fica no fim do índice, e o tópico
avisa.

## Convenções do assembly que fica no C

O kernel passa de assembly para C rotina a rotina, e só quando a versão em C
cabe no banco. Uma rotina fica em `__asm` enquanto o alefc a faria maior ou
mais lenta. Isso vale para a entrada e o despacho do BDOS, troca de banco,
interrupções, chamadas entre slots, cópia de setor, cache de buffers, cadeia
da FAT, busca em diretório, leitura e escrita, saída de caractere e todo
ponto de entrada com registradores fixos.

- **Dados primeiro.** Mensagens, tabelas e estruturas passam para C com os
  mesmos bytes: `static const char NOME[] = "..."` (com o tamanho explícito
  quando o texto não termina em zero), e `static const unsigned short NOME[]`
  para tabelas de endereços. Os dados vão para o `.rodata`, depois do código
  do banco, então nenhum código pode contar com um dado logo depois dele.
- **Nomes** usados nos blocos de assembly: `$NOME` → `D_NOME`, `_$NOME` →
  `S_NOME`, `?NOME` (entrada de um procedimento) → `Q_NOME`, `@NOME`
  (deslocamento de IY) → `IY_NOME`, `.NOME` (código de erro) → `E_NOME`,
  `MODULO.NOME` → `MODULO_NOME`.
- Cada módulo é compilado com `-DBANK=n`.
