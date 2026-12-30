# Arquitetura

O msxdos é um sistema operacional de disco para computadores MSX (MSX1, MSX2,
MSX2+ e turbo R). Tudo é escrito em C99 com assembly Z80 embutido (blocos
`__asm ... __endasm`). O projeto não tem arquivos `.asm`, `.mac`, `.s` nem
`.inc` à parte. O build usa só `make` e a toolchain
[alefc](https://github.com/lvitals/alef).

## Arquivos de sistema

Um disco msxdos de partida tem três arquivos:

| Arquivo | Papel |
|---|---|
| `IO.SYS` | Bootstrap e camada de hardware. Acha a memory mapper, se reloca para o topo da RAM, carrega os bancos do kernel do `MSXDOS.SYS` em segmentos da mapper e publica o kernel. Contém só o necessário para carregar o kernel. |
| `MSXDOS.SYS` | O kernel: a única implementação do kernel. Sete bancos de 16 KB (abaixo). |
| `COMMAND.COM` | O interpretador de comandos (shell): comandos internos, lotes, aliases, histórico e variáveis de ambiente. |

Os mesmos três arquivos servem a todos os meios: disquete (`.dsk`), imagem de
cartão SD ou disco IDE (`.img`) e disquete de instalação. O meio de partida
escolhe só o bootstrap e o driver de bloco. Ele nunca escolhe o kernel, o
sistema de arquivos ou o shell.

## Sequência de partida

```
 Disquete                                 Cartão SD / disco IDE
 ────────                                 ─────────────────────
 A Disk ROM carrega o setor de boot       O firmware na flash da interface
 (boot/bootsect.c) em C000h               (firmware/core.c) lê o setor 0
          │                                         │
          │                               O MBR (boot/mbr.c) carrega o setor
          │                               de boot da partição ativa
          ▼                                         ▼
     o setor de boot carrega o IO.SYS em 0100h e salta para ele
                              │
                              ▼
   IO.SYS (sys/): se reloca, detecta a mapper, carrega os bancos do
   kernel do MSXDOS.SYS em segmentos da mapper, instala os hooks
                              │
                              ▼
   O kernel MSXDOS.SYS inicializa (CONFIG.SYS, drivers, unidades)
                              │
                              ▼
   O COMMAND.COM roda o AUTOEXEC.BAT e mostra o prompt
```

### Configurações de memória

| Máquina | Resultado |
|---|---|
| 32 ou 48 KiB de RAM | Memória insuficiente: o sistema não parte. |
| 64 KiB, sem mapper | **Modo DOS 1**: roda o nosso [kernel DOS 1](internos/kernel.md#o-kernel-dos-1), pequeno, e o `COMMAND.COM` trabalha pelas funções de FCB, com a maior parte dos seus comandos. |
| 128 KiB ou mais com memory mapper | **Kernel completo**: o `IO.SYS` instala o `MSXDOS.SYS`, e os bancos revezam num segmento da mapper. |
| MSX1 64 KiB + SD Mapper com a RAM ligada | Kernel completo na mapper de 512 KiB do cartucho. |

## O kernel (`kernel/`)

O kernel é dividido em bancos de 16 KB, todos vistos em `4000h-7FFFh`. Eles
são ligados numa passada só pelo `kernel/kernel.mem`:

| Banco | Diretório | Conteúdo |
|---|---|---|
| 0 | `kernel/bank0` | Cabeçalho, partida, Disk BASIC, entrada do BDOS, RAM drive, ligação com o driver |
| 1 | `kernel/bank1` | Inicialização, hooks, preparação da mapper, mensagens |
| 2 | `kernel/bank2` | Núcleo: sistema de arquivos, FAT, diretórios, handles, buffers, erros |
| 3 | `kernel/bank3` | A parte do FDISK copiada para a página 2 |
| 4 | `kernel/bank4` | Funções de FCB, ambiente, compatibilidade CP/M, partições, relógio |
| 5 | `kernel/fdisk` | Editor de partições (`CALL FDISK`), ligado como programa à parte |
| 6 | `kernel/bank6` | Formatação, editor de linha, mensagens de partida, armazenamento persistente, carga de drivers |

Os bancos 1, 4 e 6 só chegam ao núcleo (banco 2) por `kernel/kcore.h` e
`kernel/memmodel.h`. O build falha se eles usarem qualquer outro global do
banco 2 (`dostool xref`). Detalhes: [internos/kernel.md](internos/kernel.md).

## Drivers (`drivers/`)

Os drivers de dispositivos de bloco são arquivos `.DRV`. Cada um é ligado em
`4100h` e fica num segmento da mapper só dele. Eles são carregados por
`DEVICE=` no `CONFIG.SYS` ou pelo `DRVROP.COM`.

| Driver | Hardware |
|---|---|
| `SDMAPPER.DRV` | SD Mapper / Megaram v1 e v2 (dois slots de cartão SD). A versão é detectada sozinha. |
| `SUNRISE.DRV` | Sunrise IDE e compatíveis (master e slave). |
| `NEXTOR.DRV` | Os dispositivos de uma ROM Nextor 2 (a de uma interface ou o disco rígido do WebMSX), pelas rotinas do driver da própria ROM. O `IO.SYS` o carrega sozinho quando parte sob um Nextor, e as unidades da ROM ficam depois dos disquetes (`C:` com dois drives). |
| `RAMDISK.DRV` | Exemplo de driver carregável na RAM: um RAM disk de 14 KB, um hook do timer e o comando `CALL PRINT`. |

## Firmware de partida (`firmware/`)

O firmware fica na flash da interface de disco e funciona como a BIOS de um
PC. Ele não conhece sistema de arquivos. Lê o setor 0 do primeiro dispositivo
que tiver um registro de partida Z80 e o executa. `firmware/core.c` é comum,
e `firmware/sdmapper.c` e `firmware/sunrise.c` têm as partes de hardware.

| Imagem | Destino |
|---|---|
| `SDMAPPERv1.ROM` | SD Mapper v1 (128 KB) |
| `SDMAPPERv2.ROM` | SD Mapper v2 (128 KB, uma metade da flash) |
| `SUNRISE.ROM` | Sunrise IDE |
| `SUNRISE-CLONE.ROM` | Clones do Sunrise IDE que ligam os bits de dados da flash em ordem invertida |

## Outros componentes

| Diretório | Conteúdo |
|---|---|
| `boot/` | Setor de boot (`bootsect.c`) e código do MBR (`mbr.c`) |
| `sys/` | `IO.SYS`: relocador, overlay que carrega o kernel, parte residente, mensagens |
| `command/` | `COMMAND.COM`. `command/c/` tem o código do modo DOS 1. |
| `tools/` | Utilitários `.COM` (CHKDSK, MAPDRV, UNDEL, XCOPY, XDIR, INSTALL, EDLIN…) e a biblioteca C deles (`tools/clib`, `tools/lib`) |
| `updater/` | `SDMUPD.COM`, que grava a flash do SD Mapper |
| `utils/` | Ferramentas do PC: `dostool` (todo o trabalho com arquivos do build) e `mkdsk` (imagens de disco) |
| `include/` | Cabeçalhos comuns: funções do DOS, códigos de erro, interface de driver, BIOS e área de trabalho |
| `help/` | Um arquivo de texto por tópico do `HELP`, empacotados no `HELP.LIB` |
| `dsk/`, `img/`, `install/` | `AUTOEXEC.BAT` e `CONFIG.SYS` de cada disco |
| `tests/` | Saída de tela esperada (`.out`), programas de teste e arquivos de apoio |
| `docs/` | Esta documentação |

## Regras do build

- C99 mais as extensões GNU que o alefc implementa (`__asm__`,
  `__asm ... __endasm`, `__attribute__((naked))`).
- O `utils/dostool.c` faz todo o trabalho com arquivos do build: cria e
  apaga diretórios e arquivos, copia, junta e corta arquivos, preenche
  imagens até um tamanho, gera os cabeçalhos C com o código do MBR e do setor
  de boot, empacota o `HELP.LIB`, confere limites de tamanho e referências
  entre bancos, valida imagens FAT12/16/32 (`fatcheck`), compara a tela de um
  teste com a esperada (`same`) e roda o emulador com limite de tempo (`run`).
- Os limites de tamanho são erros de build: o kernel tem de caber nos
  bancos, a área de trabalho da página 3 não pode crescer, e o setor de boot
  e o MBR têm de caber nos seus setores.
- Os caminhos das ferramentas vêm de variáveis (`ALEFC`, `FMSX`, `OPENMSX`)
  com valor padrão.
