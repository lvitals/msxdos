# Building

## Requirements

| Tool | Needed for | Where to get it |
|---|---|---|
| GNU `make` | everything | your distribution |
| `alefc` | compiling the Z80 code and the host tools | <https://github.com/lvitals/alef> |
| `fmsx` (fork) | `make test`, and optionally `make run` | <https://github.com/lvitals/fMSX> |
| `openmsx` | optionally `make run`; with the FS-A1FX or FS-A1ST system ROMs, the optional Sunrise IDE and turbo R tests | your distribution |

The emulators are not dependencies of the project: `make` builds everything
without them. `make run` uses whichever is installed (fMSX first).

The fMSX fork adds the options the tests need: `-frames`, `-keys`,
`-dumpscreen`, `-printer`, `-nortc`, and the SD Mapper (`-sdmapper`, `-sdcard`, `-sdmv2`)
and Sunrise IDE (`-sunrise`, `-hd`) emulation.

### Installing alefc

```sh
git clone https://github.com/lvitals/alef.git
cd alef
make test          # builds build/alefc and runs its own tests
sudo make install  # puts alefc on the PATH
```

alefc needs `gcc` or `clang`, `bison`, `make` and `ar` to build.

### Installing the fMSX fork

```sh
git clone https://github.com/lvitals/fMSX.git
cd fMSX
make
sudo make install  # installs fmsx into /usr/local/bin
```

The SD Mapper and Sunrise tests use the same `fmsx` (`FMSXSD`). Set
`FMSXSD=` (empty) to skip them.

## Make targets

```sh
make            # everything: tools, floppy, drivers, disk image, firmware,
                # updater, install floppy, and a compile check of every kernel module
make utils      # host tools: build/bin/dostool, build/bin/mkdsk
make sys        # build/io/IO.SYS and build/sys/MSXDOS.SYS
make command    # build/command/COMMAND.COM
make tools      # the .COM utilities (build/tools)
make dsk        # floppy image build/msxdos.dsk
make hdimg      # hard disk of WebMSX, build/webmsx-hd.dsk (128 MB)
make img        # SD/IDE disk image build/msxdos.img (MBR + FAT16 partition)
make drivers    # build/drivers/*.DRV
make firmware   # build/firmware/*.ROM
make updater    # build/updater/SDMUPD.COM
make install    # install floppy build/install.dsk
make check      # compile every kernel module, including unused ones
make run        # open the floppy in fMSX or openMSX, whichever is installed
make run EMU=openmsx OPENMSX_MACHINE=Panasonic_FS-A1ST   # choose one
make test       # run the test suite (see testing.md)
make clean      # remove build/
```

## Variables

| Variable | Default | Meaning |
|---|---|---|
| `ALEFC` | `alefc` | Compiler driver |
| `EMU` | `fmsx` if found, else `openmsx` | Emulator for `make run` (`fmsx` or `openmsx`) |
| `FMSX` | `fmsx` | fMSX executable used by `run` and `test` |
| `FMSXSD` | `$(FMSX)` | fMSX fork with SD Mapper and Sunrise emulation; empty skips the hardware tests |
| `OPENMSX` | `openmsx` | openMSX executable used by `run` and the openMSX tests |
| `OPENMSX_MACHINE` | empty (openMSX's default machine) | Machine for `make run EMU=openmsx`; it needs a floppy drive |
| `OPENMSX_EXT` | empty | Extensions for `make run EMU=openmsx` (for example `ram1mb`) |
| `OPENMSX_ROMS` | `~/.openMSX/share/systemroms` | Where the `fs-a1fx_*.rom` and `fs-a1st_*.rom` files are |
| `DISKSIZE` | `720` | Floppy size in KB (`720` or `360`) |
| `IMGSIZE` | `128` | Disk image size in MB |
| `MSX` | `msx2` | Machine for `make run` in fMSX (`msx1` or `msx2`) |
| `DISKFILES` | tools and help | Extra files for the floppy (`mkdsk` arguments) |

Example: a 360 KB floppy and a 512 MB SD image:

```sh
make DISKSIZE=360 dsk
make IMGSIZE=512 img
```

## Outputs

```
build/
├── msxdos.dsk          bootable floppy (system, tools, help)
├── msxdos.img          bootable SD/IDE image (system, drivers, tools, help)
├── install.dsk         install floppy (drivers + INSTALL.COM)
├── io/IO.SYS
├── sys/MSXDOS.SYS
├── command/COMMAND.COM
├── drivers/            SDMAPPER.DRV, SUNRISE.DRV, NEXTOR.DRV, RAMDISK.DRV
├── firmware/           SDMAPPERv1.ROM, SDMAPPERv2.ROM, SUNRISE.ROM, SUNRISE-CLONE.ROM
├── updater/SDMUPD.COM
├── tools/              *.COM
└── tests/              test screens (.scr) and stamps (.ok)
```
