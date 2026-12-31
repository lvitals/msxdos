# Instalação

> **Situação:** tudo abaixo foi testado em emuladores (fMSX e openMSX). O
> firmware de partida e o `SDMUPD.COM` **ainda não rodaram em hardware
> real**. Antes de gravar um chip de flash, tenha um meio de recuperá-lo (veja
> [Gravar o firmware de partida](#4-gravar-o-firmware-de-partida-sd-mapper)).

Compile tudo antes (veja [compilacao.md](compilacao.md)):

```sh
make
```

## 1. Disquete (qualquer MSX com drive)

`build/msxdos.dsk` é um disquete de 720 KB de partida com o sistema, as
ferramentas (`A:\TOOLS`, posto no `PATH` pelo `AUTOEXEC.BAT`) e a biblioteca
de ajuda.

**No emulador:**

```sh
make run              # fMSX (MSX2) ou openMSX, o que estiver instalado
make run MSX=msx1     # MSX1 no fMSX
make run EMU=openmsx OPENMSX_MACHINE=Panasonic_FS-A1ST OPENMSX_EXT=ram1mb
```

**No hardware real:** grave o `build/msxdos.dsk` num disquete de 720 KB com a
ferramenta de costume (por exemplo um drive USB e `dd`, um Gotek com
FlashFloppy ou um copiador de disquetes do MSX) e dê a partida por ele.

O resultado depende da memória (veja
[arquitetura.md](arquitetura.md#configurações-de-memória)): 128 KiB com mapper
rodam o kernel completo, e 64 KiB sem mapper rodam o modo DOS 1.

### WebMSX, com o disco rígido

O disco rígido do WebMSX é uma ROM Nextor. O `msxdos.dsk` parte das duas
formas:

- **No drive de disquete:** os disquetes são `A:` e `B:`, e o disco rígido é
  `C:`, seja qual for a opção do WebMSX. Com 128 KB de RAM o disquete
  parte, mas o disco rígido não fica acessível.
- **No próprio disco rígido:** precisa de 256 KB de RAM (o WebMSX dá 512 KB) e
  do `NEXTOR.DRV` na raiz da imagem. Use o `build/webmsx-hd.dsk`, um disco de
  128 MB em FAT16 com o sistema completo, que o `make` cria (só ele:
  `make hdimg`; outro tamanho: `make hdimg IMGSIZE=64`). O `msxdos.dsk` também
  serve.

Para formatar o disco rígido em FAT32, a partir do disquete (**apaga tudo o
que há nele**):

1. No WebMSX, inicie com o `msxdos.dsk` no drive A e só depois ponha um disco
   rígido novo, de 64 MB ou 128 MB.
2. Digite `FDISK`, tecle `1` (a ROM) e `1` (o disco).
3. Se já houver partições, `D` e `Y`.
4. `T` até aparecer `FAT32`, `A` para uma partição com todo o espaço, `W` e
   `Y` para gravar.
5. Reinicie o MSX. O disco é a unidade `C:`.

Se o MSX cair no BASIC sem ler o disquete: o disco vazio do WebMSX já vem
formatado em FAT16 e, com o disco rígido em primeiro lugar, o Nextor tenta
partir só dele. Tire o disco rígido, reinicie e ponha-o depois da partida, ou
abra o WebMSX com `?PRESETS=HARDDISKC`, que põe o disquete em primeiro.

Uma imagem com partições, como a `msxdos.img`, pode ser usada a partir do
disquete, mas não dá partida por uma ROM Nextor: precisa do firmware da
seção 4.

## 2. Imagem de cartão SD ou disco IDE

`build/msxdos.img` é um disco com MBR e uma partição FAT16 ativa (`IMGSIZE`,
128 MB por padrão). Ele tem o sistema, o `SDMAPPER.DRV`, o `SUNRISE.DRV`, as
ferramentas e a biblioteca de ajuda. A interface precisa ter o firmware de
partida do msxdos na flash (seção 4).

**Linux.** Confira o nome do dispositivo antes, porque gravar no disco errado
o apaga:

```sh
lsblk
sudo dd if=build/msxdos.img of=/dev/sdX bs=4M conv=fsync status=progress
sync
```

**Windows.** Use o Win32 Disk Imager, o Rufus (modo DD) ou o balenaEtcher com
o `msxdos.img`.

Ponha o cartão (slot 1 do SD Mapper) ou ligue o disco (master do Sunrise) e
ligue o MSX. O firmware dá a partida pelo primeiro dispositivo cujo setor 0
seja um registro de partida Z80. Segure **ESC** na partida para pulá-lo e ir
para o disquete ou para o BASIC.

## 3. Instalar com o INSTALL.COM

`build/install.dsk` é um disquete de instalação. O `CONFIG.SYS` dele carrega
o `SDMAPPER.DRV` e o `SUNRISE.DRV`, e o `INSTALL.COM` põe o sistema em
qualquer unidade que eles acharem.

```text
A:\>INSTALL
```

O menu tem três etapas:

1. **Unidade:** todas as unidades e todos os dispositivos dos drivers
   carregados, com o que cada um tem.
2. **Disposição:** num dispositivo vazio, uma partição (FAT12, FAT16 ou FAT32) ou
   as suas próprias partições pelo FDISK. Num dispositivo particionado, a
   partição FAT primária vira a ativa e é formatada.
3. **Confirmação.**

Sem perguntas: `INSTALL d: /Y` dá ao dispositivo da unidade `d:` uma partição
ativa, FAT16 até 4 GB e FAT32 acima disso, e instala o sistema. O INSTALL grava o código do MBR e
do setor de boot, para que o firmware de partida possa partir pelo disco.

Um segundo cartão SD, com o sistema no ar:

```text
A:\>INSTALL B: /Y
```

## 4. Gravar o firmware de partida (SD Mapper)

O SD Mapper precisa do `build/firmware/SDMAPPERv1.ROM` (v1) ou do
`SDMAPPERv2.ROM` (v2) na flash. Quem grava é o `build/updater/SDMUPD.COM`, que
precisa de um sistema compatível com MSX-DOS 2 já rodando.

1. **Identifique o cartucho:** `SDMUPD /I`
2. **Ajuste as chaves (v1):** RAM ligada, modo Mapper (não MegaRAM). Ponha o
   cartucho num slot não expandido.
3. **Tenha uma volta** antes de gravar: um gravador de EPROM/flash com
   adaptador PLCC32 (por exemplo o TL866), outro MSX com drive de disquete, ou
   alguém que possa regravar o chip.
4. **Ensaie no emulador:** os testes do `make test-hw` cobrem todo o
   procedimento.
5. **Guarde e grave:**

   ```text
   A:\>SDMUPD /B:FLASH.ROM SDMAPPERv1.ROM
   ```

   `/B:` guarda a flash atual (128 KB) antes de apagar qualquer coisa. Cada
   bloco é lido de volta depois de gravado. Uma imagem da outra versão é
   recusada, a menos que você passe `/F`.
6. **Volte ao firmware antigo** quando quiser:

   ```text
   A:\>SDMUPD FLASH.ROM
   ```

Outras opções: `SDMUPD /L` lista os chips de flash aceitos, `SDMUPD /E` só
apaga, e `/C` apaga o chip inteiro quando o apagamento por setor falha.

As imagens do Sunrise IDE são o `build/firmware/SUNRISE.ROM`, e o
`SUNRISE-CLONE.ROM` para os clones que ligam os bits de dados da flash
invertidos. Grave-as com um gravador externo.

## 5. Mensagens da partida

| Mensagem | Causa |
|---|---|
| `No active partition` | Nenhuma entrada da tabela de partições está marcada como ativa (80h). |
| `Disk read error` | O primeiro setor da partição não pôde ser lido. |
| `Missing operating system` | A partição ativa não tem setor de partida. |
| `Boot error` | O setor de boot não achou ou não conseguiu ler o `IO.SYS` na raiz. |

Um cartão particionado só pelo FDISK, sem o INSTALL, não tem código no MBR, e o
firmware não parte por ele. Use o INSTALL ou o `msxdos.img`.

O passo a passo do SD Mapper está em
[internos/sd-mapper.md](internos/sd-mapper.md). O descritor de partida, e como
dar a partida em outro sistema operacional, estão em
[internos/kernel.md](internos/kernel.md#firmware-de-partida).
