# Architecture

msxdos is a disk operating system for MSX computers (MSX1, MSX2, MSX2+ and
turbo R). Everything is written in C99 with inline Z80 assembly
(`__asm ... __endasm` blocks). The project has no separate `.asm`, `.mac`,
`.s` or `.inc` files. It is built with `make` and the
[alefc](https://github.com/lvitals/alef) toolchain only.

## System files

A bootable msxdos disk holds three files:

| File | Role |
|---|---|
| `IO.SYS` | Bootstrap and hardware layer. It finds the memory mapper, relocates itself to the top of RAM, loads the kernel banks from `MSXDOS.SYS` into mapper segments and publishes the kernel. It contains only what is needed to load the kernel. |
| `MSXDOS.SYS` | The kernel: the only kernel implementation. Seven 16 KB banks (see below). |
| `COMMAND.COM` | The command interpreter (shell): internal commands, batch files, aliases, history and environment variables. |

The same three files are used everywhere: on a floppy disk (`.dsk`), on an SD
card or IDE disk image (`.img`), and on the install floppy. The boot medium
chooses only the bootstrap and the block driver. It never chooses the kernel,
the file system or the shell.

## Boot sequence

```
 Floppy                                   SD card / IDE disk
 ──────                                   ──────────────────
 Disk ROM loads the boot sector           Boot firmware in the interface flash
 (boot/bootsect.c) at C000h               (firmware/core.c) reads sector 0
          │                                         │
          │                               MBR (boot/mbr.c) loads the boot
          │                               sector of the active partition
          ▼                                         ▼
       boot sector loads IO.SYS at 0100h and jumps to it
                              │
                              ▼
   IO.SYS (sys/): relocates itself, detects the mapper, loads the
   kernel banks from MSXDOS.SYS into mapper segments, installs hooks
                              │
                              ▼
   MSXDOS.SYS kernel initializes (CONFIG.SYS, drivers, drives)
                              │
                              ▼
   COMMAND.COM runs AUTOEXEC.BAT and shows the prompt
```

### Memory configurations

| Machine | Result |
|---|---|
| 32 or 48 KiB RAM | Not enough memory: the system does not start. |
| 64 KiB, no mapper | **DOS 1 mode**: our small [DOS 1 kernel](internals/kernel.md#the-dos-1-kernel) runs, and `COMMAND.COM` works through FCB functions with most of its commands. |
| 128 KiB or more with a memory mapper | **Full kernel**: `IO.SYS` installs `MSXDOS.SYS`, and the banks share a mapper segment. |
| MSX1 64 KiB + SD Mapper with RAM enabled | Full kernel in the cartridge's 512 KiB mapper. |

## The kernel (`kernel/`)

The kernel is split into 16 KB banks, all seen at `4000h-7FFFh`. They are
linked in a single pass by `kernel/kernel.mem`:

| Bank | Directory | Contents |
|---|---|---|
| 0 | `kernel/bank0` | Header, start-up, Disk BASIC, BDOS entry, RAM drive, driver glue |
| 1 | `kernel/bank1` | Initialization, hooks, mapper set-up, messages |
| 2 | `kernel/bank2` | Core: file system, FAT, directories, handles, buffers, errors |
| 3 | `kernel/bank3` | The part of FDISK that is copied to page 2 |
| 4 | `kernel/bank4` | FCB functions, environment, CP/M compatibility, partitions, clock |
| 5 | `kernel/fdisk` | Partition editor (`CALL FDISK`), linked as a separate program |
| 6 | `kernel/bank6` | Format, line editor, boot messages, persistent storage, driver loading |

Banks 1, 4 and 6 reach the core (bank 2) only through `kernel/kcore.h` and
`kernel/memmodel.h`. The build fails if any other bank-2 global is referenced
from them (`dostool xref`). Details: [internals/kernel.md](internals/kernel.md).

## Drivers (`drivers/`)

Block device drivers are `.DRV` files. Each one is linked at `4100h` and lives
in a mapper segment of its own. They are loaded by `DEVICE=` in `CONFIG.SYS`
or by `DRVROP.COM`.

| Driver | Hardware |
|---|---|
| `SDMAPPER.DRV` | SD Mapper / Megaram v1 and v2 (two SD card slots). The version is detected automatically. |
| `SUNRISE.DRV` | Sunrise IDE and compatible interfaces (master and slave). |
| `NEXTOR.DRV` | The devices of a Nextor 2 ROM (the one of an interface, or the WebMSX hard disk), through the driver routines of the ROM itself. `IO.SYS` loads it by itself when it starts under Nextor, and the drives of the ROM come after the floppies (`C:` with two drives). |
| `RAMDISK.DRV` | Example RAM-loadable driver: a 14 KB RAM disk, a timer hook and a `CALL PRINT` command. |

## Boot firmware (`firmware/`)

The firmware goes in the flash of a disk interface and works like a PC BIOS.
It knows no file system. It reads sector 0 of the first device that has a Z80
boot record and runs it. `firmware/core.c` is shared, and
`firmware/sdmapper.c` and `firmware/sunrise.c` hold the hardware parts.

| Image | Target |
|---|---|
| `SDMAPPERv1.ROM` | SD Mapper v1 (128 KB) |
| `SDMAPPERv2.ROM` | SD Mapper v2 (128 KB, one half of the flash) |
| `SUNRISE.ROM` | Sunrise IDE |
| `SUNRISE-CLONE.ROM` | Sunrise IDE clones that wire the flash data bits in reverse order |

## Other components

| Directory | Contents |
|---|---|
| `boot/` | Boot sector (`bootsect.c`) and MBR code (`mbr.c`) |
| `sys/` | `IO.SYS`: relocator, overlay that loads the kernel, resident part, messages |
| `command/` | `COMMAND.COM`. `command/c/` holds the DOS 1 mode code. |
| `tools/` | `.COM` utilities (CHKDSK, MAPDRV, UNDEL, XCOPY, XDIR, INSTALL, EDLIN…) and their C library (`tools/clib`, `tools/lib`) |
| `updater/` | `SDMUPD.COM`, which writes the SD Mapper flash |
| `utils/` | Host tools: `dostool` (all file work of the build) and `mkdsk` (disk images) |
| `include/` | Shared headers: DOS functions, error codes, driver interface, BIOS and work area |
| `help/` | One text file per `HELP` topic, packed into `HELP.LIB` |
| `dsk/`, `img/`, `install/` | `AUTOEXEC.BAT` and `CONFIG.SYS` for each disk |
| `tests/` | Expected screen output (`.out`), test programs and fixtures |
| `docs/` | This documentation |

## Build rules

- C99 plus the GNU extensions that alefc implements (`__asm__`,
  `__asm ... __endasm`, `__attribute__((naked))`).
- `utils/dostool.c` does all the file work of the build. It creates and
  removes directories and files, copies, joins and cuts files, pads images to
  a size, turns the MBR and boot sector code into C headers, packs
  `HELP.LIB`, and checks size limits and cross-bank references. It also
  validates FAT12/16/32 images (`fatcheck`), compares a test screen with the
  expected one (`same`) and runs the emulator with a time limit (`run`).
- Size limits are build errors: the kernel must fit its banks, the page-3
  work area must not grow, and the boot sector and MBR must fit their
  sectors.
- Tool paths come from variables (`ALEFC`, `FMSX`, `OPENMSX`) with defaults.
