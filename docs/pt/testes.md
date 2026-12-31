# Testes

Cada teste dá a partida num disco msxdos real num emulador de MSX, digita
comandos e compara o que fica na tela (ou na impressora emulada) com um
arquivo de saída esperada em `tests/`. Nenhum teste chama código diretamente:
todos conferem o sistema como o usuário o vê.

## Início rápido

```sh
make test                        # toda a suíte que o seu ambiente pode rodar
make test-core                   # só os testes que precisam apenas do fmsx
make test-openmsx                # testes no openMSX (precisa das ROMs do FS-A1FX ou do FS-A1ST)
make test-hw                     # testes do SD Mapper / Sunrise (fork do fMSX; FMSXSD= os tira)
make build/tests/stock.msx2.ok   # um teste
make -k test                     # continua depois de uma falha e lista todas as falhas
```

Um teste passa quando a marca `build/tests/<nome>.ok` é criada. Um teste que
já passou só roda de novo quando uma das suas entradas muda. Para rodar todos
de novo:

```sh
make clean test
```

## Como um teste funciona

```
 build/msxdos.dsk ─┐
 (ou um disco      │      fmsx -frames N -keys "quadro:tecla,..."
  do teste)        ├────▶      -diska disco -dumpscreen saida.scr
 roteiro de teclas ┘                          │
                                              ▼
                     dostool same saida.scr tests/<nome>.out
                                              │
                         iguais ──▶ build/tests/<nome>.ok
                         diferentes ──▶ o make para e mostra a primeira diferença
```

1. **Disco.** O teste usa o `build/msxdos.dsk` ou monta um disco próprio com
   o `mkdsk`, com os arquivos de sistema e os de `tests/files/`.
2. **Máquina.** O fMSX roda sem janela (`SDL_VIDEODRIVER=dummy`) com tipo de
   máquina fixo (`-msx1`, `-msx2`), tamanho de RAM (`-ram 64k`, `128k`,
   `256k`) e hardware opcional (SD Mapper, Sunrise IDE).
3. **Entrada.** `-keys` aperta teclas em quadros dados, por exemplo
   `2600:v,2620:e,2640:r,2660:RETURN` digita `VER` e Enter. `SHIFT*10`
   segura o Shift por 10 quadros. `dostool keys` desloca um roteiro pelo
   atraso de partida da máquina (`DSKOFS_msx1 = 0`, `DSKOFS_msx2 = 1100`).
4. **Fim.** `-frames N` fecha o emulador depois de N quadros (50 ou 60 por
   segundo). `dostool run 300` o mata depois de 300 s se ele travar.
5. **Conferência.** `-dumpscreen` grava o texto da tela ao sair. `dostool same`
   o compara byte a byte com `tests/<nome>.out`. Alguns testes conferem
   também a imagem do disco com `dostool fatcheck`, ou a saída da impressora
   (`-printer`).

Os testes do openMSX funcionam do mesmo jeito, com um roteiro Tcl
(`tests/*.tcl`, auxiliares em `tests/openmsx/steps.tcl`) no lugar do `-keys`.

## Nomes

| Padrão | Significado |
|---|---|
| `tests/<nome>.msx1.out` | tela esperada num MSX1 |
| `tests/<nome>.msx2.out` | tela esperada num MSX2 |
| `tests/<nome>.out` | tela esperada de um teste com uma só máquina |
| `tests/<nome>.tcl` | roteiro do openMSX |
| `tests/files/` | arquivos que os testes põem nos seus discos (`CONFIG.SYS`, lotes…) |
| `tests/*.c` | programas compilados e rodados dentro do emulador |
| `build/tests/<nome>.scr` | a tela real da última execução |
| `build/tests/<nome>.ok` | marca: o teste passou |

## Níveis de teste

| Nível | Alvo | Requer | Entra quando |
|---|---|---|---|
| Básico | `test-core` | `fmsx` (o fork) no PATH | sempre |
| openMSX | `test-openmsx` | `openmsx` e `fs-a1fx_*.rom` (testes do Sunrise) ou `fs-a1st_*.rom` (teste do turbo R) em `OPENMSX_ROMS` | as ROMs são achadas |
| Hardware | `test-hw` | o fork do fMSX (`FMSXSD`, por padrão o mesmo `fmsx`) | `FMSXSD` não está vazio |

`make test` roda o nível básico e todos os outros cujos requisitos estão
presentes. Os níveis indisponíveis ficam de fora sem erro. Para ver quantos
testes faltam rodar:

```sh
make -n test | grep -c '\.ok'
```

## Catálogo dos testes

### Básico: partida e memória

| Teste | Máquina | O que confere |
|---|---|---|
| `stock.msx1` | MSX1 64 KiB | O disquete na interface de disco da própria máquina: o `COMMAND.COM` vê um kernel DOS 1 e fica nos comandos por FCB. |
| `stock.msx2` | MSX2 128 KiB | O `IO.SYS` instala o kernel; `VER` e `DIR` funcionam. |
| `disk-only-boot.msx1` | MSX1 128 KiB | Atrás de uma Disk ROM DOS 1, o `IO.SYS` traz o seu suporte à mapper e instala o kernel completo. |
| `disk-only-boot.msx2` | MSX2 256 KiB | O disco distribuído parte só com a Disk ROM; `VER` mostra que o `COMMAND.COM` completo roda no kernel publicado. Confere também o log da impressora. |
| `kernel-driver.msx2` | MSX2 | O autoteste do driver de bloco do kernel publicado: um `IO.SYS` de teste imprime `D` na impressora quando o kernel lê pelo driver sem erro (senão `E`). |
| `ram32.msx1`, `ram48.msx1` | MSX1 32/48 KiB | Memória insuficiente para o sistema: a máquina fica no Disk BASIC. |
| `ram64.msx1` | MSX1 64 KiB | Modo DOS 1 da Disk ROM. |
| `ram128.msx1` | MSX1 128 KiB | O kernel completo é instalado. |
| `no-rtc.msx1` | MSX1 128 KiB | Sem chip de relógio (`-nortc` do fork do fMSX): a data começa em 1-1-1984, o `DATE` a muda, e a hora é 0:00:00. |
| `memory.msx1`, `memory.msx2` | ambas | `MEMORY` mostra a RAM, a TPA e a RAM do shell. |
| `stage-free.msx2` | MSX2 128 KiB | A área de instalação volta para a lista livre: `BUFFERS 99` chega a 21 buffers, não 15. |

### Básico: sistema de arquivos

| Teste | Máquina | O que confere |
|---|---|---|
| `dirs.msx1`, `dirs.msx2` | ambas | `MD`, `RNDIR`, `CD`, `RD`, `DIR` em diretórios aninhados. |
| `free510.msx1`, `free510.msx2` | ambas | O espaço livre mostrado pelo `DIR` confere com a FAT de um disquete de 720 KB; `dostool fatcheck` valida a imagem. |
| `full.msx1` | MSX1 | Uma cópia que não cabe falha sem deixar entrada parcial nem clusters perdidos. |
| `fat16` | PC | Conferência estrutural de uma imagem FAT16: as duas FATs, arquivos, diretório, cadeias e espaço livre. |

### Básico: shell e programas

| Teste | Máquina | O que confere |
|---|---|---|
| `prog.msx1`, `prog.msx2` | ambas | Um programa em C (`tests/args.c`) recebe os seus argumentos, pelos comandos por FCB no modo DOS 1 e pelo kernel completo no MSX2. |
| `batch.msx1` | MSX1 | Um lote com `IF`, `FOR` e `GOTO` (`tests/files/TEST.BAT`). |
| `dos1-fn.msx1` | MSX1 64 KiB | Cada função do kernel DOS 1, casos normais e de erro (`tests/dos1fn.c`), e a FAT e o diretório que ele deixa. |
| `dos1-two.msx1` | MSX1 64 KiB | Dois arquivos que crescem alternados, um em cada unidade, que dividem o buffer da FAT; depois os dois são comparados, e as cópias de cada FAT. |
| `dos1-error.msx1` | MSX1 64 KiB | Um erro de disco no modo DOS 1: a rotina de erro de um programa (repetir, ignorar) e a do kernel (Retry, Abort). |
| `dos1-break-own`, `dos1-break-rom` | MSX1 64 KiB | CTRL+C no modo DOS 1, no nosso kernel e no da Disk ROM, quando o nosso não está lá. |
| `dos1-basic.msx1` | MSX1 64 KiB | O DOS e o BASIC gravam no mesmo disco, com `BASIC` e `CALL SYSTEM` entre eles. |
| `dos1-files.msx1` | MSX1 64 KiB | Comandos de arquivo no modo DOS 1: curingas, concatenação, cópia que mantém a data, `/W`, `/H`, atributos, arquivos só de leitura. |
| `dos1-dirs.msx1` | MSX1 64 KiB | `MD`, `MOVE`, `RD /S`, `PATH +` e `PATH -`, `VOL`. |
| `dos1-flow.msx1` | MSX1 64 KiB | Fluxo de lote: `IFF/ELSE/ENDIFF` aninhados, `IF` com `AND/OR/XOR`, `GOSUB/RETURN`, `PUSHD/POPD` (`tests/files/FLOW.BAT`). |
| `dos1-tools.msx1` | MSX1 64 KiB | Os programas voltam a um `COMMAND.COM` recarregado sem perder o estado; uma ferramenta de DOS 2 avisa da versão sem derrubar o sistema; o `XDIR` funciona. |
| `dos1-cmds.msx1` | MSX1 64 KiB | `VERIFY`, `MODE 80` recusado, `HERTZ`, `MEM` e, com `B:` corrente, um programa de `A:`. |
| `dos1-format.msx1` | MSX1 64 KiB | No kernel DOS 1, `FORMAT` pela Disk ROM, depois `DIR` e `CHKDSK`. |
| `dos1-undel.msx1` | MSX1 64 KiB | `FIXDISK /S` dá uma identificação de volume; `UNDEL` recupera o que o `DEL` do shell DOS 1 apagou. |
| `dos1-copy.msx1` | MSX1 64 KiB | `DISKCOPY` de um disco inteiro, `DELALL` recusado, `CHKDSK` da cópia. |
| `dos1-filetools.msx1` | MSX1 64 KiB | `FSIZE`, `CONCLUS`, `MKDSK` e `XCOPY` no kernel DOS 1. |
| `dos1-edlin.msx1` | MSX1 64 KiB | O `EDLIN` muda uma linha e salva, no kernel DOS 1. |
| `dos1-redir.msx1` | MSX1 64 KiB | `<`, `>`, `>>` e um pipe no shell DOS 1, com `INPUT`, uma variável e um programa. |
| `dos1-alias.msx1` | MSX1 64 KiB | Um alias com parâmetros, `^` e `>`, uma extensão executável e o `HISTORY`. |
| `dos1-drives.msx1` | MSX1 64 KiB | `LOCK`, `DSKCHK`, `BOOT`, `BUFFERS`, `ASSIGN` e `DRVINFO` no kernel DOS 1. |
| `format-s.msx1`, `format-s.msx2` | MSX1 64 KiB, MSX2 256 KiB | `FORMAT /S` nos dois kernels; depois a máquina inicia por uma cópia do disco novo. |
| `help.msx1` | MSX1 128 KiB | O `HELP` passa para 40 colunas e descompacta um tópico do `HELP.LIB`. |
| `help-dos1.msx1` | MSX1 64 KiB | O `HELP` no kernel DOS 1: um tópico de `A:\HELP` e um que não existe. |
| `dos1-tab.msx1` | MSX1 64 KiB | O `TAB` no shell do DOS 1: os nomes em sequência e de volta ao primeiro, um caminho, nenhum nome, e as teclas que editam a linha. |
| `dos1-undelfcb.msx1` | MSX1 64 KiB | O `UNDEL` recupera arquivos que um programa apagou por FCB. |
| `dos1-for.msx1` | MSX1 64 KiB | O `FOR` no shell do DOS 1 com um comando lido do disco, um programa, `^` e `>`. |
| `dos1-cdback.msx1` | MSX1 64 KiB | O `CD -` no shell do DOS 1 depois de `PUSHD`, de `POPD` e de um programa, e de volta à unidade anterior. |
| `mkdsk.msx2` | MSX2 256 KiB | O `MKDSK` cria uma imagem e não grava por cima dela; o `MAPDRV` a monta, um arquivo é copiado e o `CHKDSK` não acha erros. |
| `mapdrv-file.msx2` | MSX2 256 KiB | `MAPDRV /F`: os mapeamentos de um arquivo de texto, e um que para na linha com erro. |
| `fat32-image` | só o PC | `mkdsk -part32` e `dostool fatcheck`: raiz com mais de um cluster, clusters acima de `FFFFh`, um arquivo de mais de 2 GB e um volume de mais de 8 GB. |
| `shell-call.msx2` | MSX2 | As instruções `CALL` do kernel rodam como comandos do shell (`CURDRV`, `LOCKDRV`) e voltam ao DOS. |
| `device.msx2` | MSX2 256 KiB | `DEVICE=RAMDISK.DRV` no `CONFIG.SYS` dá a unidade C:, usada por `COPY` e `DIR`. Um arquivo ausente, um que não é driver e uma linha desconhecida dão mensagens no estilo do MS-DOS. |
| `media-change.msx2` | MSX2 256 KiB | Um driver de teste (`tests/mediachg.c`, dispositivo 64) troca seu disco removível com C: e D:, suas duas partições, em uso: C: e D: recebem as partições ativas do disco novo, seja qual for a unidade que o encontra. D: deixa de ser mapeada quando o disco novo só tem uma partição ativa ou não pode ser lido. |
| `media-mount.msx2` | MSX2 256 KiB | O mesmo, com uma imagem de disco de C: montada em E:: C: mantém a partição, D: recebe a outra, e E: continua legível. |
| `shell-vars.msx2` | MSX2 256 KiB | `CD -` volta ao diretório certo depois de `SET`, e `*.TXT` chega como digitado ao alias da extensão. |
| `shell-reboot.msx2` | MSX2 256 KiB | Programas que reiniciam o DOS (`tests/reboot.c`) não deixam memória ocupada no shell. |
| `copy-many.msx2` | MSX2 256 KiB | `COPY` e `TYPE` percorrem vários arquivos de 6000 bytes: o buffer deles não toca na busca nem nas variáveis do shell. |
| `open-file.msx2` | MSX2 256 KiB | Um arquivo aberto não pode ser criado de novo, apagado nem renomeado (`tests/openfile.c`); `COPY` de um arquivo maior que o buffer sobre ele mesmo é recusado, e cópias que estão entre os arquivos a copiar ficam inteiras. |

### Básico: BASIC e FDISK

| Teste | Máquina | O que confere |
|---|---|---|
| `basic-dsk.msx1` | MSX1 128 KiB | Disk BASIC com o kernel na RAM: o `XDIR` chama o `EXTBIO` com a pilha na página 2, e o `FILES` usa os hooks do kernel. |
| `basic-dsk.msx2` | MSX2 128 KiB | `BASIC` e `CALL SYSTEM` duas vezes, depois `FILES`. |
| `basic-roundtrip.msx1`, `basic-roundtrip.msx2` | ambas | O `BASIC` põe a Disk ROM na página 1 e o `CALL SYSTEM` dá a partida no mesmo `COMMAND.COM` de novo. |
| `fdisk.msx2` | MSX2 | O `CALL FDISK` abre e diz "No drivers found" numa máquina só com disquete. |

### Nível openMSX (Sunrise IDE e turbo R)

| Teste | O que confere |
|---|---|
| `sunrise` | `SUNRISE.DRV` carregado por `DEVICE=`: um disco FAT16 de 32 MB vira C:, ganha um diretório e dois arquivos, que são lidos de volta. |
| `sunrise-fdisk` | O `CALL FDISK` cria uma partição, que é C: depois de um reset. |
| `sunrise-big` | Um disco de 8300 MB: o FDISK faz duas partições FAT16 de 4 GB, C: e (pelo `MAPDRV`) D:. |
| `sunrise-boot` | O firmware na flash do Sunrise dá a partida pelo disco, sem disquete. |
| `install-sunrise` | O `INSTALL.COM` instala o sistema no disco do Sunrise IDE. |
| `turbor-1mb` | Precisa das ROMs do FS-A1ST (`fs-a1st_*.rom`). Um turbo R com mapper externa de 1 MB: o kernel guarda as duas mappers, o `XDIR` volta ao prompt e o `MEMORY` mostra a mapper externa com todos os segmentos livres. |

### Nível hardware (fork do fMSX: SD Mapper e Sunrise)

| Teste | O que confere |
|---|---|
| `sdmapper` | Cartão 1: FAT16 de 32 MB, cartão 2 ausente; C: é gravado e lido de volta. |
| `sdmapper-big` | Cartão 2 de 8300 MB: o FDISK faz duas partições de 4 GB; a segunda começa depois de 4 GB (setor 800002h). |
| `sdmapper-boot` | O `SDMAPPERv1.ROM` dá a partida pelo cartão 1 (C:); o cartão 2 é D:. |
| `sdmapper-msx1-cart`, `sdmapper-msx1-internal` | MSX1 64 KiB sem Disk ROM: o firmware parte o sistema completo na mapper de 512 KiB do cartucho. |
| `sdmapperv2-boot`, `sdmapperv2-msx1-cart`, `sdmapperv2-msx1-internal` | O mesmo com o SD Mapper v2 (`SDMAPPERv2.ROM`). |
| `updater-v1`, `updater-v2` | O `SDMUPD.COM` guarda a flash, grava uma imagem nova, confere, recusa a imagem da outra versão e grava a cópia de volta. |
| `updater-info` | `SDMUPD /I` identifica a v1, os clones "1 MB" da v1 e a v2. |
| `floppy-sdmram` | MSX1 64 KiB com Disk ROM + RAM do SD Mapper: o `IO.SYS` leva as quatro páginas para a mapper do cartucho e instala o kernel completo. |
| `install-sdmapper` | O `INSTALL.COM` instala num cartão vazio de 1 GB, que depois parte sem disquete. |
| `install-fdisk` | Menus do `INSTALL.COM`: o FDISK faz uma partição FAT12 de 32 MB e uma FAT16, e o sistema vai na primeira. |
| `chkdsk-lfn` | `CHKDSK /F` em um cartão com nomes longos VFAT, na raiz e em um diretório, não acusa erro e deixa o cartão igual byte a byte. |
| `big-file` | Um arquivo de 2600 MB em um cartão de 4095 MB (`tests/bigfile.c`): leituras e gravações através dos 2 GB, acréscimo, posicionamento e `_GETCLUS` acima do cluster 8002h; o `fatcheck` não acha erro no cartão. |
| `fat32-read` | `tests/fat32rd.c` em um cartão de 300 MB: `_DPARM`, `_ALLOC`, `_GETCLUS`, busca, e leitura por handle e por FCB de arquivos cujos clusters passam de `FFFFh`. |
| `fat32-big` | Um arquivo de 2100 MB com 33600 clusters: leituras em sequência e posicionadas através dos 2 GB, e no fim do arquivo. |
| `fat32-far` | Um volume de 20 GB: `FREE`, um diretório depois dos 8 GB, e `_RDDRV` e `_WRDRV` com um setor de mais de 24 bits. Nestes três testes o cartão fica igual byte a byte. |
| `fat32-files` | `tests/fat32wr.c` em um cartão de 300 MB: cria, aumenta, encurta e apaga arquivos, por handle e por FCB, através do cluster `FFFFh`. Em todos os testes daqui para baixo, o `fatcheck` confere o cartão no fim. |
| `fat32-fat1` | O mesmo, com só a segunda FAT ativa e um FSInfo errado. |
| `fat32-dirs` | Uma raiz e um subdiretório que crescem além de um cluster, e um arquivo que muda de diretório. |
| `fat32-full` | Uma gravação que enche o disco, e outra depois de apagar o arquivo. |
| `fat32-huge` | Um arquivo que chega a 4 GB menos 1 byte e depois é encurtado. |
| `fat32-shell` | `COPY`, `MD`, `MOVE`, `REN`, `DEL`, `RD` e `ATTRIB` depois dos 8 GB. |
| `fat32-mount` | `MAPDRV` de uma imagem de disquete que está depois dos 8 GB: copiar para ela, e o erro ao apagá-la montada. |
| `fat32-undel` | `UNDEL` recupera um arquivo, um diretório e o que havia nele; um nome já em uso vira `FILE0001.UDL`. |
| `fat32-format` | `FORMAT C: /Q`, cópia de arquivos e `CHKDSK` sem erros. |
| `fat32-delall` | O mesmo, com o `DELALL`. |
| `fat32-bad` | `CHKDSK /F` em um volume estragado pelo `dostool fatbreak`: tamanho, cadeia, primeiro cluster, clusters cruzados e perdidos, `..`, FATs diferentes e FSInfo. Depois de apagar os dois arquivos cruzados não resta erro. |
| `fat32-tools` | `CONCLUS`, `VSFT`, `XCOPY`, `XDIR` e as variáveis `@DISK*` em um volume de 20 GB. |
| `fat32-install` | Um cartão de 8 GB: `FDISK` com uma partição FAT32, `INSTALL`, partida pelo cartão e `CHKDSK`. |
| `install-sunrise-fmsx` | O `INSTALL.COM` no slave do Sunrise; a partida seguinte é pelo slave, que vira C:. |

## Integração contínua

O `.github/workflows/test.yml` roda a cada push na `main`, a cada pull
request e sob demanda (*Run workflow*). Ele:

1. compila o `alefc` de <https://github.com/lvitals/alef> e o fork do fMSX de
   <https://github.com/lvitals/fMSX>, e guarda os dois em cache até um dos
   repositórios ganhar um commit novo;
2. roda o `make` (o build inteiro);
3. roda `make -k test-core` e `make -k test-hw`.

O nível openMSX fica de fora no CI porque as ROMs de sistema do FS-A1FX e do
FS-A1ST não podem ser distribuídas. Quando um teste falha, o job publica
`build/tests/*.scr` como o artefato `test-screens`. Baixe-o e compare cada
arquivo com `tests/<nome>.out`. Uma execução verde publica as imagens de
disco, os drivers e o firmware como o artefato `msxdos-build`.

Para reproduzir o CI na sua máquina, rode os mesmos passos:

```sh
make clean
make
make -k test-core
make -k test-hw
```

## Quando um teste falha

```
build/bin/dostool same build/tests/dirs.msx2.scr tests/dirs.msx2.out
... line 7 differs ...
make: *** [Makefile:...: build/tests/dirs.msx2.ok] Error 1
```

1. Compare a tela real com a esperada:
   `diff build/tests/dirs.msx2.scr tests/dirs.msx2.out`
2. Veja o teste rodando: use a linha do `fmsx` que o `make -n` mostra, sem
   `SDL_VIDEODRIVER=dummy` e `-nosync`.
3. Se a tela nova é a certa (uma mudança desejada), aceite-a:
   `cp build/tests/dirs.msx2.scr tests/dirs.msx2.out`. Revise o diff no git
   antes do commit.

## Como acrescentar um teste

1. Escreva a tela esperada em `tests/<nome>.<máquina>.out`. O jeito mais
   fácil é rodar o teste uma vez, conferir o `.scr` à mão e copiá-lo.
2. Acrescente uma regra no Makefile, perto de testes parecidos:

   ```make
   # <uma frase: o que o teste prova>
   MYKEYS = 2600:d,2614:i,2628:r,2642:RETURN
   $(TB)/mytest.msx2.ok: $(BUILD)/msxdos.dsk tests/mytest.msx2.out $(DOSTOOL)
   	$(DOSTOOL) mkdir $(TB)
   	$(DOSTOOL) rm $(TB)/mytest.msx2.scr
   	$(DOSTOOL) cp $(BUILD)/msxdos.dsk $(TB)/mytest.dsk
   	$(FMSXHEAD) -frames 4000 -ram 128k -msx2 -keys '$(MYKEYS)' -diska $(TB)/mytest.dsk \
   	    -dumpscreen $(TB)/mytest.msx2.scr </dev/null >/dev/null 2>&1
   	$(DOSTOOL) same $(TB)/mytest.msx2.scr tests/mytest.msx2.out
   	$(DOSTOOL) cp tests/mytest.msx2.out $@
   ```

3. Ponha a marca na lista do nível certo (`CORETESTS`, `OMSXTESTS` ou
   `SDMTESTS`).
4. Acrescente uma linha no catálogo acima, em `docs/en/testing.md` e em
   `docs/pt/testes.md`.

Regras de um bom teste:

- **Um comportamento por teste**, dito no comentário acima da regra.
- **Copie o disco** antes de rodar (`$(TB)/<nome>.dsk`), para que os testes
  não mudem imagens compartilhadas e possam rodar em qualquer ordem ou em
  paralelo.
- **Rode no MSX1 e no MSX2** quando o comportamento não depende da máquina.
  Nada no kernel pode supor MSX2.
- **Evite saída que dependa do PC**, como a data de arquivos novos. Use
  `DIR /W`, que não mostra datas.
- **Deixe quadros suficientes** depois da última tecla para a saída
  assentar. A partida no MSX2 leva uns 1100 quadros a mais que no MSX1.
