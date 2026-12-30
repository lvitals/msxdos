# Future work

What is still missing in msxdos, grouped by area. Items marked
**known issue** are bugs or gaps that have been observed.

## Status and known issues

- **Fallback mode under a DOS 2 disk ROM:** when `IO.SYS` refuses to
  publish the kernel (on a turbo R, for example), the system goes on with
  that ROM's kernel and COMMAND.COM in its DOS 1 mode. Returning from a
  program reads the whole of COMMAND.COM from the disk again, which takes a
  few seconds on a floppy. It could read only the DOS 1 part, as it already
  does under a DOS 1 ROM.
- **Real hardware.** Nothing has run on real hardware yet: the boot
  firmware, `SDMUPD.COM`, `SUNRISE.DRV` on the Sunrise IDE clone, and
  `SDMAPPER.DRV`. Writing the v2 flash with the factory `FBL-UPD.COM` was
  not tried. `SDMUPD /E` and `/C` are untested.
- **v1 "1 MB" clones:** the real layout (subslots, register `4800h`) is not
  known. The firmware may need to be adapted.

## Drivers and disks

- Detect each supported interface in any slot, primary or expanded, from
  the hardware itself, and map its units to letters.
- `DEVICE=` should give letters to the other partitions of each device too
  (today only the first; the others through `MAPDRV`).
- New drivers:
  - `MFRSD.DRV`: MegaFlashROM SCC+ SD;
  - `SPC.DRV`: MEGA-SCSI and WAVE-SCSI (MB89352 controller);
  - `WD33C93.DRV`: Gouda/Novaxis SCSI (WD33C93 controller).
- Test each driver and the installation in openMSX with the extension of
  each interface, and in WebMSX when it emulates the interface.
- Third-party drivers for the v3 interface should work by changing only the
  signature (same jump table and fixed addresses). Decide what the kernel
  does with a third-party driver with another signature found in another
  slot: ignore it, or accept its signature for compatibility.
- A C SDK for alefc (headers, driver and tool templates), installed in
  `PREFIX/lib/msxdos`.

## Boot firmware

- A neutral SD Mapper v1 firmware: boot from the boot sector of the active
  partition and offer a documented sector interface (INIT, INFO, STATUS,
  READ, WRITE) that any MSX operating system can use. msxdos's boot sector
  reads the system through it.
- The msxdos driver as an adapter of that sector interface, in page 3 or in
  a segment of another mapper, so that the full system runs with 128 KiB,
  also when booted by the firmware.
- The same model for the Sunrise IDE: neutral firmware and adapter.
- Lower the memory needed when booting from the firmware from 256 KiB to
  128 KiB ("Configuration too large for memory" today).

## Memory

### 64 KiB without a mapper

Today a 64 KiB machine runs DOS 1 mode. A full kernel there would need a
kernel in overlays, built from the same canonical banks: core, FCB, console
and entry resident, and Disk BASIC, formatting, partitions and the rest read
from disk when used. The plan:

1. **Prototype (P1):** load the overlay kernel from floppy and measure the
   TPA and the time to open, read 1 KiB and close, `DIR` and `COPY` on a
   64 KiB MSX1. Decide from the numbers whether to continue.
2. **Page-1 transitions.** If the core runs in page 1, the program's page 1
   is not visible during the call. Copies to the TPA in page 1 must go
   through a routine resident in page 3. Its code, stack, state and return
   address must all be in page 3. It switches only the slot (never the
   bank), keeps interrupts off only for short blocks (a whole page with
   interrupts off takes ~105 ms), and restores the kernel's page-1 slot and
   secondary register before returning. Test cases: RAM and ROM in
   different primary slots; in the same expanded primary slot; RAM expanded
   with ROM primary; nested calls; interrupts during every window.
3. **TPA limit.** Without a mapper, the kernel data stays at the same
   addresses in page 2. `ALL_P2` must refuse (`E_NORAM`) any allocation below
   a `HEAP_FLOOR = B212h - H`, where `H` is the heap budget. Today it only
   refuses below `8000h` (`kernel/bank2/kinit.c`). Example budget: 3 604
   (boot) + 464 (8 extra open files) + 512 (environment) + 66 (one nested
   process) + 128 (fragmentation) = 4 774 bytes, giving `HEAP_FLOOR = 9F6Ch`
   and a TPA of ~39 KiB. The kernel must compute the TPA at boot from the
   same floor, and tests must check `MEMORY` and "Bytes free".
4. **Points to handle:** `bank2/err.c` reads the current bank from `40FFh`;
   `bank2/val.c` jumps to the driver table in bank 0; `bank2/misc.c` returns
   the bank-0 version text for `_DOSVER`; `GE_BANK_VAR` is self-modifying
   code in bank 2 and cannot run from ROM. `.BTM` files and `SHELLRAM` in
   `COMMAND.COM` need an alternative without a mapper segment.

The `rom-prototype` branch keeps an earlier, frozen prototype of a kernel
without a mapper (layout D, measured with `make bench`). It is reference
material only.

### A DOS 1 kernel of our own

Decided on 2026-12-30, not implemented: in 64 KiB, `IO.SYS` installs a small
DOS 1 kernel in RAM, and the Disk ROM is left with the hardware only (`DSKIO`,
`DSKCHG`, `GETDPB`). DOS 1 mode is then the same on every machine. It is the
one exception to the rule "One kernel" ([kernel.md](internals/kernel.md)), and
the ROM kernel stays as the fallback when the installation fails.

- **Scope:** FAT12, FCBs, functions `00h`-`1Bh`, `21h`-`24h`, `26h`-`28h` and
  `2Ah`-`30h`. No subdirectories, handles or environment. It is written from
  the public documentation of the functions and from tests of their behavior.
- **Memory, measured** on a 64 KiB MSX1 in fMSX with one drive: the TPA is
  `0100h`-`C3CFh`, 49 872 bytes. The DOS 1 part of `COMMAND.COM` takes
  `0100h`-`91D2h`, 37 075 bytes, without its stack and buffers. `IO.SYS`
  has `C3D0h`-`DF94h`, and the Disk ROM kernel `DF95h`-`F197h`, more or less.
- **Limit:** `(0006h)` no lower than `A100h`, a TPA of 40 KiB. This leaves
  8 912 bytes for the code; more only with what is taken from the resident part
  of `IO.SYS`, which this kernel makes partly useless.
- **Map:** the code goes right below `C3D0h`, in pages 2 and 3. Its buffers
  take the place of the ones of the Disk ROM kernel. Nothing goes in page 1,
  which is the Disk ROM's during `DSKIO`; a transfer to page 1 of the program
  goes through a sector buffer in page 3.

### Other memory items

- Support 128 KiB with reuse, without needing nine free segments.
- Support 256 KiB or more with the eager layout.
- Detect the mapper separately from the MSX generation and VDP.
- Distribute more than 4 MB over several mappers and slots (the kernel has
  room for four mapper records today).
- BASIC must restore slots, pages, hooks and the driver before returning,
  and `CALL SYSTEM` must find or reinstall the same kernel and shell. Repeat
  BASIC → system → BASIC without losing the drive, state or segments.

## COMMAND.COM

- Remove the reduced FCB shell and its selection by environment.
- Validate syntax, parameters, options, limits, return codes and effects of
  the 78 commands against
  [internals/shell-commands.md](internals/shell-commands.md).
- Validate `.COM`, `.BAT`/`.BTM`, aliases, variables, functions, pipes and
  redirection.
- Validate `MODE 40/80` by the VDP's capability, not by the boot medium.
- Japanese messages (`command/jmessages.c` is in the source; it is not
  linked yet).
- A `CALL` command as in MS-DOS (a batch file calling another and
  returning). The name is free.

## Kernel

- Move routines from `__asm` to C, one by one, when the C version fits the
  bank. This depends on alefc code generation for the Z80 (see
  [Compiler](#compiler)).
- Remaining tables of bytes and addresses in the modules (`err`, `kinit1`,
  `dev`, `find`, `buf`…) to C, after checking that no code relies on their
  position.
- `struct` definitions for the DPB, the directory entry and the UPB (boot
  sector); unit, device, buffer, FIB, FAB and FCB are in
  `kernel/structs.h`.
- C code in banks 2 and 3 needs the compiler frame routines placed in those
  banks (in bank 2, linked at the page-0 address).
- Japanese kernel messages (today only the `NO_J_MSG` variant).
- `include/`: `_SEEK` is defined with two values. Check `include/` against
  `kernel/sdk.h`.

## Build and identity

- Verify size, signature and hash of each bank in every artifact, and the
  hashes of `IO.SYS`, `MSXDOS.SYS` and `COMMAND.COM` across media.
- Fail the build on divergence, overflow or a substitute command.
- Reproducible builds from a clean tree.
- Remove development instrumentation from the final artifacts, and any
  remaining provisional paths and dead code.

## Tests

- Boot the floppy without a system ROM at 64, 128 and 256 KiB or more, and
  boot the disk image on IDE.
- Confirm by version and signature that the active kernel is msxdos's.
- Run all 78 commands and compare output, return code and effects.
- External commands, batch files, aliases, pipes and redirection.
- Create, read, change, copy, move and delete files; create, enter, rename
  and remove directories; persistence after a reset.
- One test per BDOS function, with the error cases.
- File systems: FAT12 (360K, 720K) and FAT16 (32 MB, 2 GB, 4 GB).
- Disk BASIC: `FILES`, `SAVE`/`LOAD`, `OPEN`/`FIELD`/`GET`/`PUT`, `DSKI$`,
  `DSKO$`.
- Every tool `.COM`.
- Performance: cycles of `_READ`/`_WRITE` of 64 KB and `_FFIRST`.
- openMSX on MSX1, MSX2, MSX2+ and turbo R in Z80 and R800 modes.

## Compiler

Items that belong to the alef toolchain
(<https://github.com/lvitals/alef>), with a test there:

- The compiler support routines (frame, multiply, divide, 32-bit:
  `runtime/bare/z80/rtsoft_*`) are linked only in the first region. C code in
  another `SEGMENT` that calls them jumps to the wrong bank. The kernel works
  around it with `kernel/rt.c`. alef-ld needs a way to place the routines in
  every segment at the same address.
- Z80 code generation close to hand-written code (arguments in registers,
  8/16-bit locals in registers, 8-bit arithmetic in A, `djnz` and pointer
  pairs). This is what allows most of the kernel to move to C.
- alef-as: `.rept` with a counter; 8-bit immediates with a symbol from
  another object; `.ds` with a size that is a difference of symbols;
  `.globl` of an absolute symbol.
- alefc: `#if` on a name that is not a macro is zero without a warning;
  `ex af,af'` inside `__asm` makes the preprocessor warn;
  `--target=z80-bare -fsyntax-only` calls the assembler and fails.
