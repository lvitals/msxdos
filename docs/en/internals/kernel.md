# Kernel internals

This document describes how the msxdos kernel is built, installed and called.
Read [architecture.md](../architecture.md) first for the overview.

## Design rules

These rules are part of the architecture. A change that breaks one of them
needs an explicit decision.

- **One kernel.** There is one implementation of the BDOS, the file system
  and the kernel services. `build/kernel/msxdos.base` is the canonical image
  of the seven banks, and `build/sys/MSXDOS.SYS` starts with a byte-for-byte
  copy of it. The one exception is a small DOS 1 kernel for 64 KiB without a
  mapper, after the seven banks ([The DOS 1 kernel](#the-dos-1-kernel)).
- **The medium never chooses the kernel.** The floppy (`.dsk`) and the disk
  image (`.img`) contain the same `IO.SYS`, `MSXDOS.SYS` and `COMMAND.COM`.
  The medium only selects the bootstrap and the block driver.
- **No system ROM.** The project has no MSX-DOS ROM. What goes into a
  cartridge flash is only the boot firmware of a disk interface, which is
  not a DOS (see [Boot firmware](#boot-firmware)).
- **`IO.SYS` is only a loader.** It holds the bootstrap, the hardware
  adapter and the resident state. It never implements FAT, directories,
  handles or FCBs.
- **Drivers are the only per-device variation:** the Disk ROM/BIOS for the
  floppy, and `.DRV` files loaded from disk for IDE, SD and SCSI.
- **One `COMMAND.COM`,** complete and identical on every medium. There is no
  reduced shell and no substitute `.COM` for internal commands.
- **Language:** C99 with the GNU extensions alefc accepts. Assembly only in
  `__asm` blocks inside `.c` files. No `.asm`, `.s`, `.mac` or `.inc` files.
- **Compatibility:** MSX-DOS 1 and MSX-DOS 2 behavior for every interface
  that is implemented.
- **Machines:** MSX1, MSX2, MSX2+ and turbo R. Nothing in the kernel may
  assume MSX2 (mapper, clock, VDP) without checking.

## Memory requirements

| Machine | Mode |
|---|---|
| 32 or 48 KiB | not supported: the machine stays in Disk BASIC |
| 64 KiB without mapper | DOS 1 mode: [the DOS 1 kernel](#the-dos-1-kernel), with the DOS 1 part of `COMMAND.COM` |
| 128 KiB or more with mapper | full kernel: the banks take turns in a mapper segment |
| 256 KiB or more | full kernel with all nine segments reserved at once |

The kernel banks that run on every call add up to about 58 KiB of code, plus
about 7 KiB of data, so a resident full kernel cannot fit in 64 KiB with a
usable TPA. See [future-work.md](../future-work.md#64-kib-without-a-mapper).

## Banks and segments

The seven 16 KB banks are linked in one pass by `kernel/kernel.mem`. Every
bank starts with the same header (bank count at `40FEh`, bank number at
`40FFh`) and ends with the bank-switch code at `7FD0h`.

| Bank | Starts with | Notes |
|---|---|---|
| 0 | compiler frame routines (64 bytes) | calls to bank 1 at `4140h`, then `init` with the fixed MSX-DOS 1 entry points (`41E8h` on) at their usual addresses; the driver glue at `7700h` and `COMMON_INIT` at `7ED0h` |
| 1, 4, 6 | compiler frame routines | the bank's jump table at `4140h` |
| 2 | the code that runs in RAM | copied from `4100h` to `0000h` of page 0, so it is linked at `0000h` and has no frame routines |
| 3 | second part of FDISK | copied to page 2 by the routine at `4100h` |
| 5 | frame routines | FDISK entry at `4140h` |

With the full kernel installed, `IO.SYS` reserves nine mapper segments: the
seven banks, `CODE_SEG` (bank 2 materialized without its header) and
`DATA_SEG` (fixed variables and heap).

## How a BDOS call runs

During a kernel call the memory map is:

| Page | Contents |
|---|---|
| 0 (`0000h-3FFFh`) | `CODE_SEG`: the core (bank 2) copied to RAM and run there |
| 1 (`4000h-7FFFh`) | the segment of one of banks 0, 1, 3, 4, 5 or 6 |
| 2 (`8000h-BFFFh`) | `DATA_SEG`: fixed kernel variables and the heap (`RAM_PTR`) |
| 3 (`C000h-FFFFh`) | system: the kernel's page-3 area (stacks, resident code, `BUF_1..3`), `IO.SYS`, BIOS |

A call through `0005h`:

1. The `IO.SYS` resident code in page 3 copies FIBs and names that are in
   the program's memory into its page-3 buffers (`sys/sys.c`,
   `BUFF1`..`BUFF3`). The program's page 1 is still visible there.
2. It calls `F37Dh`. `_BDOS_JUMP` (`kernel/bank6/download.c`) does a CALSLT
   to `D_BDOS`, the `BDOS_GO` of bank 0 (`kernel/bank0/bdos.c`).
3. `BDOS_GO` switches to the BDOS stack (page 3), copies the parameters to
   `BUF_1..BUF_3` and calls `GO_BDOS`.
4. `_PUT_BDOS` saves the program's slots and segments (`P0_TPA..P2_TPA`),
   puts `CODE_SEG` in page 0 and `DATA_SEG` in page 2, and calls `KBDOS` in
   page 0.
5. On return, `_PUT_USER` restores what was there.

Through `F37Dh` (Disk BASIC), parameters in page 1 are not accepted.

### Transfers to and from the TPA

- `Q_GET_SEGMENT` (`kernel/bank2/rw.c`) turns a program address into
  "segment + address in page 0" through `P0_TPA..P3_TPA`.
- `_P0_LDIR` (`download.c`) puts that segment in page 0, with interrupts
  off, and copies to or from the page-2 buffers.
- `_P0_CALL` puts the BIOS in page 0 to call it and then restores
  `CODE_SEG`.
- `_IRQ` handles interrupts with either `CODE_SEG` or the TPA segment in
  page 0.

### Hook gateways

The BIOS calls `H.TIMI` (timer interrupt) and `EXTBIO` with its own
inter-slot call, which would find the TPA in page 1. Both hooks therefore jump
to gateways in the kernel's page-3 code (`_KG_TIMI`, `_KG_EXTBIO` and
`_kgate` in `kernel/bank6/download.c`), which call the kernel slot.

- While a bank is being read into the window, there is no current bank, and
  the gateway returns without entering the kernel.
- A caller whose stack is below page 3 gets the gateway's own stack, because
  a bank read into the window passes through page 2.
- The gateway must be reentrant. On a 128 KiB machine a bank is read from
  disk during a call, the disk ROM may enable interrupts, and the timer
  interrupt then comes through the gateway while an `EXTBIO` call is still
  inside. So the caller's SP is kept in IY and on the stack in use, never in
  a fixed variable (`tests/basic-dsk.msx1` covers this).
- After the kernel's own timer work, the chain goes on through `TIMI_SAVE`.
  When a bootstrap publishes the kernel over a DOS 1 Disk ROM, `TIMI_SAVE`
  gets the far call to that ROM that `H.TIMI` held, so the ROM still turns
  the drive motor off. The bootstrap (`sys/overlay.c`) treats a Disk ROM as
  DOS 1 when its `HOOKSAV` entry is not a far call to itself. A hook to
  anything else, such as the DOS 2 kernel being replaced, would run stale
  code, so the chain ends there.

### Nested timer interrupts and the keyboard

The BIOS enables interrupts after `H.TIMI` and only then scans the keyboard.
An interrupt held back by a disk transfer can start so late that the next one
cuts that scan. If both scan, the second one changes the row selected in the
PPI, the first one takes a pressed key as released, and the key is entered
twice (a second `RETURN` gave an extra prompt). `_IRQ` marks the interrupt in
`IRQ_STATE`, and `TIME_IRQ`, when it finds one already in its `H.TIMI`, sets
`SCNCNT` to 2, so that the BIOS leaves the scan to the next interrupt.

## The memory-model layer

All memory switching goes through named entries, so that the memory layout
can change without touching the call sites:

- `kernel/memmodel.h`: `MM_ENTER`, `MM_LEAVE`, `MM_KERNEL`, `MM_KERNEL_HL`,
  `MM_BIOS_CALL`, `MM_TPA_ADDR`, `MM_TPA_COPY`, `MM_P1_COPY` and
  `MM_SLOT_COPY`. Today each name is the page-3 or core routine itself.
- `kernel/kcore.h`: the core-call layer, 65 `K_*` names. Banks 1, 4 and 6
  reach bank 2 only through these names (131 call sites: 118 calls, 6 tail
  jumps, 5 function pointers in `kernel/bank1/kinit1.c`, and one
  self-modifying write to `GE_BANK_VAR` in `kernel/bank1/dosinit.c`).
- `dostool xref` runs on every kernel link. It reads the globals of the
  bank-2 objects from the link map and fails the build if one of them is
  used directly in banks 1, 4 or 6.

This fixes today's ABI as a contract: a `K_*` or `MM_*` name can become a
trampoline later without changing any call site.

In the other direction, bank 2 reaches the page-1 banks through the fixed
header entries (`C4PBK`/`BK4_ADD`, `CALBNK` at `4042h`, the same address in
every bank).

## Kernel data

Measured on a 128 KiB MSX2, stopped in `Q_F_DOSVER`:

| Item | Bytes |
|---|---|
| fixed variables (`B1CCh-BFFFh`) | 3 636 |
| heap allocated at boot (5 sector buffers of 524 bytes, FABs, UPBs…), measured before FAT32 | 3 604 |
| **total at boot** | **~7 240**, plus 22 per unit and 10 per open file |

Heap block sizes (`kernel/kvar.h`; each block is the size rounded to even,
plus a 2-byte header):

| Structure | Size | Block |
|---|---|---|
| sector buffer | `BD_DESC_SIZE` 523 | 526 |
| unit | `UD_SIZE` 128 | 130 |
| device | `DD_DESC_SIZE` 43 | 46 |
| open file (FAB) | `FAB_DESC_SIZE` 66 | 68 |
| handle vector | `MAX_FILE_HANDLES`+1 = 64 | 66 |
| environment item | name + value + 4 | even + 2 |

## The DOS 1 kernel

In 64 KiB without a mapper, `0005h` is served by `kernel/dos1/dos1.c`, and
the Disk ROM is left with the hardware only (`DSKIO`, `DSKCHG`, `GETDPB`).
DOS 1 mode is then the same on every machine.

- **Scope:** FAT12, FCBs, functions `00h`-`1Bh`, `21h`-`24h`, `26h`-`28h` and
  `2Ah`-`30h`. No subdirectories, handles or environment. It is written from
  the public documentation and from tests of the behavior, not from the code
  of any other kernel. It is in assembly: in C it did not fit.
- **On disk:** at `1C000h` of `MSXDOS.SYS`, after the seven banks, with its
  relocation table (`dostool relocs`). `IO.SYS` has no room for it, because
  the boot sector loads 15 872 bytes at most.
- **In memory:** two parts, moved by page (`sys/dos1.c`). `IO.SYS` does not
  stay: the kernel takes its place and loads `COMMAND.COM` itself. The first
  part ends below the slot routines the Disk ROM keeps from `(DOSHIM)`,
  `F34Bh`, to `HIMEM`. The second, with the variables and the stack, goes in
  the FAT buffers of the Disk ROM.
- **One FAT buffer** serves all the drives, so files open in two drives make
  the FATs be read again at each turn. This is done only if the buffers of the
  Disk ROM are where they are expected: from `HIMEM`, 1537 bytes each, one for
  each drive. Otherwise each drive keeps its own, and the second part goes
  below the slot routines, 1 280 bytes less of TPA.
- **Cost, measured** on a 64 KiB MSX1 in fMSX with two drives: `(0006h)`, as
  a program sees it, goes from `C960h` with the Disk ROM kernel to `C360h`.
  The TPA goes from 51 296 to 49 760 bytes.
- **Installation:** `sys/dos1.c`. The kernel of the Disk ROM stays, with
  `IO.SYS`, if that is a DOS 2 one, or if ours is not in `MSXDOS.SYS`.
- **BASIC:** `BASIC` gives the disks back to the Disk ROM kernel, and
  `CALL SYSTEM` installs ours again.

**Disk tools on the DOS 1 kernel.** `CHKDSK`, `DISKCOPY`, `UNDEL`, `DELALL` and
`FIXDISK` call `D2CALL` (`tools/lib/dos2on1.c`) instead of `0005h`. On a DOS 2
kernel it only jumps there. On a DOS 1 one it makes the missing functions:
`_DPARM` from the boot sector, `_RDDRV` and `_WRDRV` through `2Fh` and `30h`,
`_DEFER`, `_TERM` with the error text. `dos2path.c` adds the path functions
for `UNDEL`, and `dos2fmt.c` those of `_FORMAT` for `DELALL` and `FIXDISK`. A
sector for memory below `8000h` goes through the last 512 bytes of the TPA,
because the ROM is in page 1 during a disk call. `FORMAT` is a command of the
DOS 1 shell (`command/c/cmd2.c`): it calls `CHOICE` and `DSKFMT` of the disk
ROM. On a disk with a volume id, deleting in this shell keeps the last copy of
the FAT and the first letter of the name, as MSX-DOS 2 does. The kernel does
the same for a program that deletes with an FCB (`DELBEG` and `DELEND` in
`kernel/dos1/dos1.c`), so `UNDEL` finds those files too.

**File functions by handle.** `XCOPY`, `FSIZE`, `MKDSK`, `CONCLUS` and `EDLIN`
also link `tools/lib/dos2file.c`: the directory, handle and path functions of
MSX-DOS 2 over `command/c/fs.c`, which works on sectors. It has six handles
from 5 on, `NUL` as its only device, and files up to 32 MiB. It takes 1536
bytes at the end of the TPA, and about 17 KB in each program.

**The DOS 1 shell is in two parts** of `COMMAND.COM`. The first is read after
each program. The second (`command/c/sh2.c`) has the commands that are seldom
used, and is read from the disk each time one of them is typed: `ALIAS /S` and
`/L`, `ASSIGN`, `ATDIR`, `ATTRIB`, `BOOT`, `BUFFERS`, `COLOR`, `DATE`,
`DRVINFO`, `DSKCHK`, `FORMAT`, `FREE`, `HERTZ`, `HISTORY`, `LOCK`, `MEM`, `MODE`, `MOVE`, `MVDIR`, `POPD`,
`PUSHD`, `RD`, `TIME`, `VER`, `VERIFY`, `VOL` and `YENSLASH`.

- The aliases and the history (256 bytes each) are in the work area above the
  TPA, so they survive the programs. They do not survive `BASIC`.
- **The line typed** (`askline` in `command/c/sh.c`) is edited by the shell, not
  by function `0Ah`: the history, and `TAB` for the names, through the shell's
  own directory code. `CSTYLE` says whether text is inserted or overwritten.
- **Redirection and pipes** (`command/c/redir.c`): a block below the shell
  takes the place of the DOS entry, and sends the console functions to or from
  a file. Programs work too, if they write through `0005h`. The input file has
  up to 64 KB, and the output up to 64 clusters. The echo of a key read
  with function `01h` still goes to the screen.
- **`LOCK`, `DSKCHK`, `ASSIGN` and `BUFFERS`** (`command/c/hooks.c`): the
  kernel has no free bytes, so three of its instructions in the RAM are changed
  to go through code in the work area. They need our kernel, and are undone when
  BASIC starts. A disk error that is aborted does not unlock the drive.
  Each buffer takes 512 bytes of the TPA, and only as many as fit are made.

It gives the same answers as a Disk ROM kernel (`tests/dos1fn.c`), except
that:

- `24h` computes the random record as documented; the ROM's always gives 1;
- a read-only file cannot be written over, deleted or renamed;
- a file cannot be created with the name of a directory;
- TAB counts the column as the other functions do.

## Installation and publication

`IO.SYS` installs the kernel as a transaction. Nothing is visible to
programs until every step has passed, and any failure rolls back to the
boot state.

1. **Load.** `sys/overlay.c` opens `MSXDOS.SYS`, checks its size
   (114 688 bytes, and then the DOS 1 kernel), the `AB` and `DOS3` signatures and the headers and IDs of
   the seven banks, and reads it as one contiguous run of sectors.
2. **Reserve.** It detects the mapper (EXTBIO `0401h`/`0402h`), reserves the
   segments and loads the banks. `RAM_CHGBNK` is applied only to the RAM
   copies, and bank 2 is materialized in `CODE_SEG`.
3. **Record.** `KERNEL_INSTALL_STATE`, in the resident part of `IO.SYS`,
   keeps the segments, slots, unit, origin sector and mapper tables. The
   driver slot comes from `DRVTBL`, not from the slot that was in page 1 when
   the boot sector ran.
4. **Self-tests.** Four mandatory tests run on the retained state: read the
   last bank through the retained driver; an impossible sector must fail;
   read the version through `D_DOSVER` of bank 0; an `ALL_SEG`/`FRE_SEG`
   cycle. The result mask is in `KIS_SELFTEST`. `tests/kernel-preflight.out`
   checks it.
5. **`COMMON_INIT`.** Called through a versioned descriptor, it builds the
   mapper and segment tables, the buffers, `UC_TAB`, and an image of the
   fixed page-3 area (`F1C9h-F37Fh`) and of the kernel's page-3 area, in
   `DATA_SEG`. Page 3 itself is only read at this stage.
6. **Publish.** Only after `KINIT` succeeds, the page-3 image, the hooks,
   `0005h`/`F37Dh` and the page-0 entry points are written in one step. The
   transient installer is then dropped, and its stage memory goes back to
   the free chain (`tests/stage-free.msx2`).

The kernel keeps up to four mapper records plus the null record
(`IO_MAP_RECORDS` in `sys/sys.h`). They sit at the top of the kernel's page-3
area, beyond what the kernel may use of it (`IO_P3_CAPACITY`), so they take
no TPA. A turbo R with an external mapper has two: the internal one is the
primary mapper, and the external one gives the system free segments. A
machine with more than four mappers is refused, so that no memory is
invisible to the kernel.

On an MSX1 with 64 KiB and a cartridge mapper (SD Mapper with its RAM
enabled), `IO.SYS` first moves the four pages to the larger mapper
(`OVERLAY_MOVE_RAM`) and then installs the kernel there
(`tests/floppy-sdmram`).

### Boot feedback

While it loads, `IO.SYS` shows progress after "Starting MSX-DOS" on the
text screens (SCREEN 0 and 1): a spinner (`- \ | /`) that turns a step at
every read, with a dot more before it at each of its turns. When a row
fills up, the dots go on at the start of the next one. Long reads go by
cylinders of 18 sectors, so that the spinner keeps turning without costing
a turn of the floppy. On Japanese machines the font shows the backslash as
`¥`.

Most reads run with interrupts disabled, so the feedback is written
straight to the VRAM. Its code costs no TPA: the resident messages
(`sys/messages.c`, `RD_FEED`) hold only a small entry point, and the
installer copies the code itself (`RD_IMAGE` in `sys/overlay.c`) to the
top of the TPA, in page 3, and points the entry point at it. The
installer calls it, `RAM_LOAD_BANK` calls it when the kernel loads a bank
into its window (on 128 KiB), and it reads COMMAND.COM the first time, in
pieces, stopping below itself; then it turns the entry point off, and that
memory is TPA again. When the top of the TPA is not in page 3 (page 2 is
the installer's window), there is no feedback. The dots and the spinner
live only on the screen and are read back at every step: on 128 KiB,
page 3 is for a while a copy in another segment, and a variable there
would exist twice.
When COMMAND.COM has been read, the same code removes the spinner, puts the
cursor where it was and ends the line, so the prompt comes below the dots.
When there was no feedback, COMMAND.COM (`BOOTLINE` in `command/start.c`)
ends the line.

## BASIC and CALL SYSTEM

Disk BASIC is the kernel's own, in the RAM banks. When the user types
`BASIC`, the kernel puts the Disk ROM page back in page 1, and `CALL SYSTEM`
loads `IO.SYS` again at the same place. `IO.SYS` finds the published kernel
and starts the same `COMMAND.COM` (`tests/basic-roundtrip.*`,
`tests/basic-dsk.*`).

Some kernel `CALL` statements also work as shell commands, without `CALL`:
`FDISK`, `MAPDRVL`, `LOCKDRV`, `IDRIVER`, `UDRIVER`,
`SETSCREEN`, `CURDRV` and `MSXDOS` (`command/tables.c`, `KCALLTAB`). The
shell enters BASIC with `_NAME(...)` in the buffer at `80h`. The kernel runs
the line without a title or a screen clear, and returns to DOS as
`CALL SYSTEM` does, also after an error (`tests/shell-call.msx2`).

## Free space on FAT16

`DIR`, `FREE`, `_DSPACE` and `_ALLOC` count free clusters by reading the
whole FAT each time. On FAT16, `FAST_F16` (`kernel/bank2/misc.c`) flushes the
unit's dirty buffers, borrows a system mapper segment, reads the FAT into it
in blocks of 32 sectors, and counts with an unrolled loop. Without a free
segment, or on a read error, the old path (`ALLOC_LOOP`) does the work. On a
65 000-cluster FAT16, `DIR` went from 8.2 s to 3.8 s in fMSX.

## Block drivers (`.DRV`)

A `.DRV` file is a RAM driver for the v3 driver interface (queries 6 and 7,
`_DRVRO`). It is linked at `4100h` and runs from its own mapper segment in
page 1, so it reaches the interface registers through `RDSLT`/`WRSLT` and
copies 512-byte blocks with a routine placed on the stack.

- `DEVICE=path` in `CONFIG.SYS` loads it at boot, with MS-DOS style
  messages (`Bad or missing <file>`, not enough memory, unknown line).
- The timer routine is optional. The kernel goes through the list of RAM drivers
  in the interrupt only if one of them asked for it (`RDRVTM`), because reading
  the list takes much of the time between two interrupts.
- The signature is `MSXDOSv3_DRIVER` (16 bytes at `4100h`).
- Each sector device gets a drive letter for its first partition. The
  other partitions are mapped with `MAPDRV`.
- FAT16 partitions up to 4 GB, and disks larger than 4 GB (partitions past
  sector `800000h`), work with both drivers.

## Boot firmware

The firmware in an interface flash (`firmware/core.c` plus the hardware
part) works like a PC BIOS. It knows no file system:

1. At the cartridge INIT, unless ESC is held, it initializes the devices.
   The boot device is the first one whose sector 0 starts with a Z80 jump
   (`JR` 18h or `JP` C3h) and ends with `55h AAh`.
2. In `H.STKE`, called by BASIC after every cartridge is initialized, it
   sets up a minimal environment (RAM in pages 0-2, slot routines in page 0,
   a console-only BDOS at `0005h`/`F37Dh`). It then loads sector 0 at
   `C000h` and jumps there with A = device and IX = descriptor.
3. The MBR (`boot/mbr.c`) moves to `C200h`, loads the first sector of the
   active partition at `C000h`, and enters it through its `EBh xx` jump.
4. The boot sector (`boot/bootsect.c`) finds `IO.SYS` in the root and loads
   it at `0100h`.

The boot descriptor (`"MSXBOOT2"`, 32 bytes below `(0006h)`) is the sector
interface for the boot code and the system, like INT 13h on a PC:

| Offset | Contents |
|---|---|
| +0 | `"MSXBOOT2"` |
| +8 | `JP`: read A sectors from sector BC DE (B is the high byte) plus the base at +14, of the device at +19, to HL (outside page 1); returns A = 0 on success, 1 on error |
| +11 | `JP`: reserved (returns A = FFh) |
| +14 | 4 bytes: sector base for +8; 0 at boot, the MBR sets it to the partition start |
| +18 | interface slot |
| +19 | device for +8 (1 or 2): the boot device |
| +20 | 11 bytes: interface driver name, as in a directory entry (`SDMAPPERDRV`) |
| +31 | RAM slot |
| +32 | BDOS entry (console only) |

**Booting another operating system:** write Z80 code to sector 0 that starts
with `JR` or `JP` and ends with `55h AAh`. It runs at `C000h` (it may use up
to `C3FFh`; the stack is at `F51Fh`) and reads whatever it needs through the
descriptor. It can also keep the msxdos MBR and put only its own boot sector
in the active partition, starting with `EBh xx` where `xx` is `1Ch-7Fh` (the
code is at `C002h+xx`).

The firmware image carries the signature `MSXDOSFW` at `4010h`, and at
`4018h` a pointer to the hardware ID (`SDMAPPERv1`, `SDMAPPERv2`,
`SUNRISE`). `SDMUPD.COM` uses it to recognize images.

## HELP library

The `help/*.txt` topics (at most 39 columns) are packed by `dostool helplib`
into `HELP.LIB`:

- a directory: name (up to 9 letters), offset, packed and real size;
- a 4 KB dictionary of the lines shared by several topics;
- each text compressed with a simple LZ: literals `00h-7Fh`; copies of 3 to
  66 bytes, `80h-BFh` with a 1-byte distance and `C0h-FFh` with 2. A copy
  may reach into the dictionary, which is placed just before the text.

The generator checks every topic by decompressing it, and limits
dictionary + text + packed data to 16 KB. `HELP.COM` (`tools/c/help.c`)
unpacks the topic in the TPA and stops at each full page. A screen narrower
than 40 columns switches to 40. It runs on both kernels: on the DOS 1 one it
reads the disk through `command/c/fs.c`, as `XDIR` does. What
works only on the DOS 2 kernel is at the end of the index, and its topic
says so.

## Conventions for assembly kept in C

The kernel moves from assembly to C routine by routine, and only when the C
version fits the bank. A routine stays in `__asm` while alefc would make it
larger or slower. This covers BDOS entry and dispatch, bank switching,
interrupts, inter-slot calls, sector copy, buffer cache, FAT chains,
directory search, read/write, character output, and every entry point with
fixed registers.

- **Data first.** Messages, tables and structures move to C with the same
  bytes: `static const char NAME[] = "..."` (with an explicit size when the
  text has no trailing zero), and `static const unsigned short NAME[]` for
  address tables. Data goes to `.rodata` after the bank's code, so no code
  may rely on data following it.
- **Name mapping** used in the assembly blocks: `$NAME` → `D_NAME`,
  `_$NAME` → `S_NAME`, `?NAME` (a procedure entry) → `Q_NAME`, `@NAME` (IY
  offset) → `IY_NAME`, `.NAME` (error code) → `E_NAME`, `MODULE.NAME` →
  `MODULE_NAME`.
- Each module is compiled with `-DBANK=n`.
