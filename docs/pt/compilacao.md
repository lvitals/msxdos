# Compilação

## Requisitos

| Ferramenta | Para quê | Onde obter |
|---|---|---|
| GNU `make` | tudo | a sua distribuição |
| `alefc` | compilar o código Z80 e as ferramentas do PC | <https://github.com/lvitals/alef> |
| `fmsx` (fork) | `make test` e, se quiser, `make run` | <https://github.com/lvitals/fMSX> |
| `openmsx` | `make run`, se quiser; com as ROMs de sistema do FS-A1FX ou do FS-A1ST, os testes opcionais do Sunrise IDE e do turbo R | a sua distribuição |

Os emuladores não são dependências do projeto: o `make` compila tudo sem
eles. O `make run` usa o que estiver instalado (o fMSX primeiro).

O fork do fMSX acrescenta as opções de que os testes precisam: `-frames`,
`-keys`, `-dumpscreen`, `-printer`, `-nortc`, e a emulação do SD Mapper (`-sdmapper`,
`-sdcard`, `-sdmv2`) e do Sunrise IDE (`-sunrise`, `-hd`).

### Instalar o alefc

```sh
git clone https://github.com/lvitals/alef.git
cd alef
make test          # gera build/alefc e roda os testes dele
sudo make install  # põe o alefc no PATH
```

O build do alefc precisa de `gcc` ou `clang`, `bison`, `make` e `ar`.

### Instalar o fork do fMSX

```sh
git clone https://github.com/lvitals/fMSX.git
cd fMSX
make
sudo make install  # instala o fmsx em /usr/local/bin
```

Os testes do SD Mapper e do Sunrise usam o mesmo `fmsx` (`FMSXSD`). Com
`FMSXSD=` (vazio) eles ficam de fora.

## Alvos do make

```sh
make            # tudo: ferramentas, disquete, drivers, imagem de disco, firmware,
                # gravador, disquete de instalação e compilação de todos os módulos do kernel
make utils      # ferramentas do PC: build/bin/dostool, build/bin/mkdsk
make sys        # build/io/IO.SYS e build/sys/MSXDOS.SYS
make command    # build/command/COMMAND.COM
make tools      # os utilitários .COM (build/tools)
make dsk        # disquete build/msxdos.dsk
make hdimg      # disco rígido do WebMSX, build/webmsx-hd.dsk (128 MB)
make img        # imagem SD/IDE build/msxdos.img (MBR + partição FAT16)
make drivers    # build/drivers/*.DRV
make firmware   # build/firmware/*.ROM
make updater    # build/updater/SDMUPD.COM
make install    # disquete de instalação build/install.dsk
make check      # compila todos os módulos do kernel, também os que nenhum banco usa
make run        # abre o disquete no fMSX ou no openMSX, o que estiver instalado
make run EMU=openmsx OPENMSX_MACHINE=Panasonic_FS-A1ST   # escolhe um
make test       # roda os testes (veja testes.md)
make clean      # apaga build/
```

## Variáveis

| Variável | Padrão | Significado |
|---|---|---|
| `ALEFC` | `alefc` | O compilador |
| `EMU` | `fmsx` se achado, senão `openmsx` | O emulador do `make run` (`fmsx` ou `openmsx`) |
| `FMSX` | `fmsx` | O fMSX usado por `run` e `test` |
| `FMSXSD` | `$(FMSX)` | O fork do fMSX com a emulação do SD Mapper e do Sunrise; vazio tira os testes de hardware |
| `OPENMSX` | `openmsx` | O openMSX usado por `run` e pelos testes do openMSX |
| `OPENMSX_MACHINE` | vazio (a máquina padrão do openMSX) | A máquina do `make run EMU=openmsx`; precisa ter drive de disquete |
| `OPENMSX_EXT` | vazio | Extensões do `make run EMU=openmsx` (por exemplo `ram1mb`) |
| `OPENMSX_ROMS` | `~/.openMSX/share/systemroms` | Onde ficam os arquivos `fs-a1fx_*.rom` e `fs-a1st_*.rom` |
| `DISKSIZE` | `720` | Tamanho do disquete em KB (`720` ou `360`) |
| `IMGSIZE` | `128` | Tamanho da imagem de disco em MB |
| `MSX` | `msx2` | A máquina do `make run` no fMSX (`msx1` ou `msx2`) |
| `DISKFILES` | ferramentas e ajuda | Arquivos a mais no disquete (argumentos do `mkdsk`) |

Exemplo: um disquete de 360 KB e uma imagem SD de 512 MB:

```sh
make DISKSIZE=360 dsk
make IMGSIZE=512 img
```

## Saídas

```
build/
├── msxdos.dsk          disquete de partida (sistema, ferramentas, ajuda)
├── msxdos.img          imagem SD/IDE de partida (sistema, drivers, ferramentas, ajuda)
├── install.dsk         disquete de instalação (drivers + INSTALL.COM)
├── io/IO.SYS
├── sys/MSXDOS.SYS
├── command/COMMAND.COM
├── drivers/            SDMAPPER.DRV, SUNRISE.DRV, NEXTOR.DRV, RAMDISK.DRV
├── firmware/           SDMAPPERv1.ROM, SDMAPPERv2.ROM, SUNRISE.ROM, SUNRISE-CLONE.ROM
├── updater/SDMUPD.COM
├── tools/              *.COM
└── tests/              telas dos testes (.scr) e marcas (.ok)
```
