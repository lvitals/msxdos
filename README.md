# msxdos

[![build-and-test](https://github.com/lvitals/msxdos/actions/workflows/test.yml/badge.svg)](https://github.com/lvitals/msxdos/actions/workflows/test.yml)

A disk operating system for MSX computers (MSX1, MSX2, MSX2+ and turbo R),
written in C99 with inline Z80 assembly and built with `make` and the
[alefc](https://github.com/lvitals/alef) toolchain.

**Version:** 3.0

- **One kernel for every medium.** The same `IO.SYS`, `MSXDOS.SYS` and
  `COMMAND.COM` boot from a floppy, an SD card or an IDE disk.
- **Runs on MSX1.** 64 KiB without a mapper runs DOS 1 mode. With 128 KiB, or
  an SD Mapper with its RAM enabled, you get the full kernel.
- **FAT12 and FAT16**, partitions up to 4 GB, `CALL FDISK`, and `INSTALL.COM`.
  **FAT32** partitions up to 2 TB, on the DOS 2 kernel.
- **Drivers** for the SD Mapper v1/v2 and the Sunrise IDE, loaded with
  `DEVICE=` in `CONFIG.SYS`.
- **Boot firmware** for the SD Mapper and Sunrise IDE flash, which works like
  a PC BIOS (sector 0 → MBR → boot sector → `IO.SYS`).
- **Full shell:** batch files with `IFF/ELSE`, `GOSUB`, `PUSHD/POPD`,
  aliases, history, environment variables and `HELP`, plus more than 25
  utilities (`XCOPY`, `XDIR`, `CHKDSK`, `UNDEL`, `MAPDRV`, `EDLIN`…).

> Status: beta. Tested in fMSX and openMSX. The boot firmware has not yet run
> on real hardware.

## Quick start

```sh
# 1. Toolchain
git clone https://github.com/lvitals/alef.git
make -C alef test && sudo make -C alef install

# 2. Emulator, optional: make run uses fMSX or openMSX if one is installed;
#    make test needs the fMSX fork, which has the options the tests use
git clone https://github.com/lvitals/fMSX.git
make -C fMSX && sudo make -C fMSX install

# 3. Build and run
git clone https://github.com/lvitals/msxdos.git
cd msxdos
make            # build everything into build/
make run        # boot the floppy in fMSX or openMSX, whichever is installed
```

## Installation

| You have | Use | Guide |
|---|---|---|
| An MSX with a floppy drive | `build/msxdos.dsk` | [Floppy](docs/en/installation.md#1-floppy-disk-any-msx-with-a-disk-drive) |
| An SD Mapper or Sunrise IDE with the msxdos firmware | `build/msxdos.img` written to the card or disk | [SD/IDE image](docs/en/installation.md#2-sd-card-or-ide-disk-image) |
| An interface with drivers and a floppy | `build/install.dsk`, then `INSTALL` | [INSTALL.COM](docs/en/installation.md#3-installing-with-installcom) |
| An SD Mapper with other firmware | `SDMUPD.COM` + `SDMAPPERv1/v2.ROM` | [Flashing](docs/en/installation.md#4-flashing-the-boot-firmware-sd-mapper) |

Writing the SD image on Linux (check the device with `lsblk` first):

```sh
sudo dd if=build/msxdos.img of=/dev/sdX bs=4M conv=fsync status=progress
```

## Testing

Each test boots msxdos in an emulator, types commands, and compares the final
screen with an expected file in `tests/`.

```sh
make test                        # every tier that your setup supports
make test-core                   # needs only fmsx
make test-openmsx                # openMSX tests (needs the FS-A1FX or FS-A1ST ROMs)
make test-hw                     # SD Mapper / Sunrise in the fMSX fork (FMSXSD)
make build/tests/stock.msx2.ok   # a single test
make -k test                     # report every failure instead of stopping at the first
```

Every push and pull request runs the build and the core and hardware test
tiers on GitHub Actions (`.github/workflows/test.yml`).

A passing test leaves `build/tests/<name>.ok`. When a test fails, compare
`build/tests/<name>.scr` (actual) with `tests/<name>.out` (expected). The full
catalog and the guide to writing tests are in
[docs/en/testing.md](docs/en/testing.md).

## Documentation

| English | Português |
|---|---|
| [Building](docs/en/building.md) | [Compilação](docs/pt/compilacao.md) |
| [Installation](docs/en/installation.md) | [Instalação](docs/pt/instalacao.md) |
| [Testing](docs/en/testing.md) | [Testes](docs/pt/testes.md) |
| [Architecture](docs/en/architecture.md) | [Arquitetura](docs/pt/arquitetura.md) |
| [Kernel internals](docs/en/internals/kernel.md) | [Internos do kernel](docs/pt/internos/kernel.md) |
| [Shell commands](docs/en/internals/shell-commands.md) | [Comandos do shell](docs/pt/internos/comandos-do-shell.md) |
| [SD Mapper guide](docs/en/internals/sd-mapper.md) | [Guia do SD Mapper](docs/pt/internos/sd-mapper.md) |
| [Future work](docs/en/future-work.md) | [Trabalho futuro](docs/pt/trabalho-futuro.md) |

## Repository layout

```
boot/       boot sector and MBR
sys/        IO.SYS (bootstrap and hardware layer)
kernel/     MSXDOS.SYS (kernel banks 0-6, FDISK)
command/    COMMAND.COM
drivers/    SDMAPPER.DRV, SUNRISE.DRV, NEXTOR.DRV, RAMDISK.DRV
firmware/   boot firmware for SD Mapper and Sunrise IDE
tools/      .COM utilities and their C library
updater/    SDMUPD.COM (SD Mapper flash writer)
utils/      host tools: dostool, mkdsk
include/    shared headers
help/       HELP topics
tests/      expected outputs, test programs and fixtures
docs/       documentation (en, pt)
```

## Credits

Some components are adapted from other people's work. Their source files
keep the original notices, and [NOTICE](NOTICE) reproduces the licenses
that require it:

- `kernel/`, `sys/`, `tools/`: derived from
  [Nextor](https://github.com/Konamiman/Nextor), © 2018 Nestor Soriano
  Vilchez, a fork of MSX-DOS 2, © 2018 The MSX Licensing Corporation. The
  terms are in [NOTICE](NOTICE): among others, no commercial use, and
  derivative works need the permission of the copyright holders. The DOS 1
  kernel (`kernel/dos1/`) was written for this project.
- `drivers/sdmapper.c`, `updater/sdmupd.c`: SD Mapper driver and flash
  writer, © 2014 Fabio Belavenuto (CERN OHL v1.1), enhanced by FRS. v2
  support follows the work of Fabio R. Schmidlin. Flash routines are based on
  FL2 2.2 by Ramones.
- `drivers/sunrise.c`: Sunrise IDE driver by Zetaman, Piter Punk and FRS.
- `drivers/ramdisk.c`: RAM-loadable example driver by Zetaman.
- `command/`: based on COMMAND.COM 2.31 © 1986 IS Systems Ltd and on the
  COMMAND2.COM 2.40/2.41 additions by Fokke Post, released as freeware in
  2003.
