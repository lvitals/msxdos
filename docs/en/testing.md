# Testing

Every test boots a real msxdos disk in an MSX emulator, types commands, and
compares what ends up on the screen (or on the emulated printer) with an
expected output file under `tests/`. No test calls code directly: they all
check the system as a user sees it.

## Quick start

```sh
make test                        # the whole suite that your setup can run
make test-core                   # only the tests that need just fmsx
make test-openmsx                # openMSX tests (needs the FS-A1FX or FS-A1ST ROMs)
make test-hw                     # SD Mapper / Sunrise tests (fMSX fork; FMSXSD= skips them)
make build/tests/stock.msx2.ok   # one test
make -k test                     # keep going after a failure and list every failure
```

A test passes when its stamp `build/tests/<name>.ok` is created. A test that
already passed is not run again until one of its inputs changes. To run every
test again:

```sh
make clean test
```

## How a test works

```
 build/msxdos.dsk ─┐
 (or a test disk)  │      fmsx -frames N -keys "frame:key,..."
                   ├────▶      -diska disk -dumpscreen out.scr
 key script ───────┘                          │
                                              ▼
                     dostool same out.scr tests/<name>.out
                                              │
                         equal ──▶ build/tests/<name>.ok
                         different ──▶ make stops, the first difference is printed
```

1. **Disk.** The test uses `build/msxdos.dsk`, or builds a disk of its own
   with `mkdsk` from the system files and fixtures in `tests/files/`.
2. **Machine.** fMSX runs headless (`SDL_VIDEODRIVER=dummy`) with a fixed
   machine type (`-msx1`, `-msx2`), RAM size (`-ram 64k`, `128k`, `256k`),
   and optional hardware (SD Mapper, Sunrise IDE).
3. **Input.** `-keys` presses keys at given frames, for example
   `2600:v,2620:e,2640:r,2660:RETURN` types `VER` and Enter. `SHIFT*10`
   holds Shift for 10 frames. `dostool keys` shifts a script by the boot
   delay of the machine (`DSKOFS_msx1 = 0`, `DSKOFS_msx2 = 1100`).
4. **Stop.** `-frames N` quits the emulator after N frames (50 or 60 per
   second). `dostool run 300` kills it after 300 s if it hangs.
5. **Check.** `-dumpscreen` writes the text screen at exit. `dostool same`
   compares it byte by byte with `tests/<name>.out`. Some tests also check the
   disk image with `dostool fatcheck`, or the printer output (`-printer`).

The openMSX tests work the same way with a Tcl script
(`tests/*.tcl`, helpers in `tests/openmsx/steps.tcl`) instead of `-keys`.

## Naming

| Pattern | Meaning |
|---|---|
| `tests/<name>.msx1.out` | expected screen on an MSX1 |
| `tests/<name>.msx2.out` | expected screen on an MSX2 |
| `tests/<name>.out` | expected screen for a test with a single machine |
| `tests/<name>.tcl` | openMSX script |
| `tests/files/` | files that tests put on their disks (`CONFIG.SYS`, batch files…) |
| `tests/*.c` | programs compiled and run inside the emulator |
| `build/tests/<name>.scr` | actual screen of the last run |
| `build/tests/<name>.ok` | stamp: the test passed |

## Test tiers

| Tier | Target | Requires | Selected when |
|---|---|---|---|
| Core | `test-core` | `fmsx` (the fork) on the PATH | always |
| openMSX | `test-openmsx` | `openmsx` and `fs-a1fx_*.rom` (Sunrise tests) or `fs-a1st_*.rom` (turbo R test) in `OPENMSX_ROMS` | the ROMs are found |
| Hardware | `test-hw` | the fMSX fork (`FMSXSD`, by default the same `fmsx`) | `FMSXSD` is not empty |

`make test` runs the core tier plus every other tier whose requirements are
present. Tiers that are not available are skipped without an error. Check
which ones are active with:

```sh
make -n test | grep -c '\.ok'
```

## Test catalog

### Core: boot and memory

| Test | Machine | What it checks |
|---|---|---|
| `stock.msx1` | MSX1 64 KiB | The floppy on the machine's own disk interface: `COMMAND.COM` sees a DOS 1 kernel and stays on FCB commands. |
| `stock.msx2` | MSX2 128 KiB | `IO.SYS` installs the kernel, `VER` and `DIR` work. |
| `disk-only-boot.msx1` | MSX1 128 KiB | Behind a DOS 1 disk ROM, `IO.SYS` brings its own mapper support and installs the full kernel. |
| `disk-only-boot.msx2` | MSX2 256 KiB | The distributable disk boots with only the disk ROM; `VER` shows that the full `COMMAND.COM` runs on the published kernel. Also checks the printer log. |
| `kernel-driver.msx2` | MSX2 | The block-driver self-test of the published kernel: a test build of `IO.SYS` prints `D` on the printer when the kernel reads through its driver without error (`E` otherwise). |
| `ram32.msx1`, `ram48.msx1` | MSX1 32/48 KiB | Not enough memory for the system: the machine falls back to Disk BASIC. |
| `ram64.msx1` | MSX1 64 KiB | DOS 1 mode of the disk ROM. |
| `ram128.msx1` | MSX1 128 KiB | The full kernel is installed. |
| `no-rtc.msx1` | MSX1 128 KiB | No clock chip (`-nortc` of the fMSX fork): the date starts at 1-1-1984, `DATE` changes it, and the time is 0:00:00. |
| `memory.msx1`, `memory.msx2` | both | `MEMORY` reports RAM, TPA and the shell RAM. |
| `stage-free.msx2` | MSX2 128 KiB | The install stage goes back to the free chain: `BUFFERS 99` reaches 21 buffers, not 15. |

### Core: file system

| Test | Machine | What it checks |
|---|---|---|
| `dirs.msx1`, `dirs.msx2` | both | `MD`, `RNDIR`, `CD`, `RD`, `DIR` on nested directories. |
| `free510.msx1`, `free510.msx2` | both | Free space reported by `DIR` matches the FAT of a 720 KB floppy; `dostool fatcheck` validates the image. |
| `full.msx1` | MSX1 | A copy that does not fit fails without leaving a partial entry or lost clusters. |
| `fat16` | host | Structural check of a FAT16 image: both FATs, files, directory, chains and free space. |

### Core: shell and programs

| Test | Machine | What it checks |
|---|---|---|
| `prog.msx1`, `prog.msx2` | both | A C program (`tests/args.c`) receives its arguments, through FCB commands in DOS 1 mode and through the full kernel on MSX2. |
| `batch.msx1` | MSX1 | A batch file with `IF`, `FOR` and `GOTO` (`tests/files/TEST.BAT`). |
| `dos1-fn.msx1` | MSX1 64 KiB | Every function of the DOS 1 kernel, normal and error cases (`tests/dos1fn.c`), and the FAT and directory it leaves. |
| `dos1-two.msx1` | MSX1 64 KiB | Two files that grow in turns, one in each drive, which share the FAT buffer; then both are compared, and the copies of each FAT. |
| `dos1-error.msx1` | MSX1 64 KiB | A disk error in DOS 1 mode: the error routine of a program (retry, ignore), and the kernel's own (Retry, Abort). |
| `dos1-break-own`, `dos1-break-rom` | MSX1 64 KiB | CTRL+C in DOS 1 mode, on our kernel and on the Disk ROM's when ours is not there. |
| `dos1-basic.msx1` | MSX1 64 KiB | DOS and BASIC write to the same disk, with `BASIC` and `CALL SYSTEM` between them. |
| `dos1-files.msx1` | MSX1 64 KiB | DOS 1 mode file commands: wildcards, concatenation, date-preserving copy, `/W`, `/H`, attributes, read-only files. |
| `dos1-dirs.msx1` | MSX1 64 KiB | `MD`, `MOVE`, `RD /S`, `PATH +` and `PATH -`, `VOL`. |
| `dos1-flow.msx1` | MSX1 64 KiB | Batch flow: nested `IFF/ELSE/ENDIFF`, `IF` with `AND/OR/XOR`, `GOSUB/RETURN`, `PUSHD/POPD` (`tests/files/FLOW.BAT`). |
| `dos1-tools.msx1` | MSX1 64 KiB | Programs return to a reloaded `COMMAND.COM` without losing state; a DOS 2 tool reports the version without crashing; `XDIR` works. |
| `dos1-cmds.msx1` | MSX1 64 KiB | `VERIFY`, `MODE 80` refused, `HERTZ`, `MEM`, and with `B:` current a program of `A:`. |
| `dos1-format.msx1` | MSX1 64 KiB | On the DOS 1 kernel, `FORMAT` through the disk ROM, then `DIR` and `CHKDSK`. |
| `dos1-undel.msx1` | MSX1 64 KiB | `FIXDISK /S` gives a volume id; `UNDEL` recovers what the `DEL` of the DOS 1 shell deleted. |
| `dos1-copy.msx1` | MSX1 64 KiB | `DISKCOPY` of a whole disk, `DELALL` refused, `CHKDSK` of the copy. |
| `dos1-filetools.msx1` | MSX1 64 KiB | `FSIZE`, `CONCLUS`, `MKDSK` and `XCOPY` on the DOS 1 kernel. |
| `dos1-edlin.msx1` | MSX1 64 KiB | `EDLIN` changes a line and saves, on the DOS 1 kernel. |
| `dos1-redir.msx1` | MSX1 64 KiB | `<`, `>`, `>>` and a pipe in the DOS 1 shell, with `INPUT`, a variable and a program. |
| `dos1-alias.msx1` | MSX1 64 KiB | An alias with parameters, `^` and `>`, an executable extension, and `HISTORY`. |
| `dos1-drives.msx1` | MSX1 64 KiB | `LOCK`, `DSKCHK`, `BOOT`, `BUFFERS`, `ASSIGN` and `DRVINFO` on the DOS 1 kernel. |
| `format-s.msx1`, `format-s.msx2` | MSX1 64 KiB, MSX2 256 KiB | `FORMAT /S` on both kernels; the machine then starts from a copy of the new disk. |
| `help.msx1` | MSX1 128 KiB | `HELP` switches to 40 columns and unpacks a topic from `HELP.LIB`. |
| `help-dos1.msx1` | MSX1 64 KiB | `HELP` on the DOS 1 kernel: a topic of `A:\HELP`, and one that does not exist. |
| `dos1-tab.msx1` | MSX1 64 KiB | `TAB` in the DOS 1 shell: the names in turn and round to the first, a path, no match, and the keys that edit the line. |
| `dos1-undelfcb.msx1` | MSX1 64 KiB | `UNDEL` recovers files that a program deleted with an FCB. |
| `dos1-for.msx1` | MSX1 64 KiB | `FOR` in the DOS 1 shell with a command read from the disk, a program, `^` and `>`. |
| `dos1-cdback.msx1` | MSX1 64 KiB | `CD -` in the DOS 1 shell after `PUSHD`, `POPD` and a program, and back to the drive before. |
| `mkdsk.msx2` | MSX2 256 KiB | `MKDSK` makes an image and does not write over it; `MAPDRV` mounts it, a file is copied and `CHKDSK` finds no error. |
| `mapdrv-file.msx2` | MSX2 256 KiB | `MAPDRV /F`: the mappings of a text file, and one that stops at the line with an error. |
| `fat32-image` | the PC only | `mkdsk -part32` and `dostool fatcheck`: a root of more than one cluster, clusters above `FFFFh`, a file of more than 2 GB and a volume of more than 8 GB. |
| `shell-call.msx2` | MSX2 | Kernel `CALL` statements run as shell commands (`CURDRV`, `LOCKDRV`) and return to DOS. |
| `device.msx2` | MSX2 256 KiB | `DEVICE=RAMDISK.DRV` in `CONFIG.SYS` gives drive C:, which `COPY` and `DIR` use. A missing file, a non-driver file and an unknown line give MS-DOS style messages. |
| `media-change.msx2` | MSX2 256 KiB | A test driver (`tests/mediachg.c`, device 64) changes its removable disk when C: and D:, its two partitions, are in use: C: and D: get the active partitions of the new disk, whichever drive finds it. D: is unmapped when the new disk has only one active partition, or cannot be read. |
| `media-mount.msx2` | MSX2 256 KiB | The same, with a disk image of C: mounted in E:: C: keeps its partition, D: gets the other one, and E: can still be read. |
| `shell-vars.msx2` | MSX2 256 KiB | `CD -` goes back to the right directory after `SET`, and `*.TXT` reaches the alias of the extension as typed. |
| `shell-reboot.msx2` | MSX2 256 KiB | Programs that restart the DOS (`tests/reboot.c`) leave no memory taken in the shell. |
| `copy-many.msx2` | MSX2 256 KiB | `COPY` and `TYPE` go through several files of 6000 bytes: their buffer leaves the search and the shell variables alone. |
| `open-file.msx2` | MSX2 256 KiB | A file that is open cannot be created again, deleted or renamed (`tests/openfile.c`); `COPY` of a file larger than its buffer onto itself is refused, and copies that are among the files to copy stay whole. |

### Core: BASIC and FDISK

| Test | Machine | What it checks |
|---|---|---|
| `basic-dsk.msx1` | MSX1 128 KiB | Disk BASIC on the kernel in RAM: `XDIR` calls `EXTBIO` with the stack in page 2, and `FILES` uses the kernel hooks. |
| `basic-dsk.msx2` | MSX2 128 KiB | `BASIC` and `CALL SYSTEM` twice, then `FILES`. |
| `basic-roundtrip.msx1`, `basic-roundtrip.msx2` | both | `BASIC` replaces page 1 with the disk ROM and `CALL SYSTEM` boots the same `COMMAND.COM` again. |
| `fdisk.msx2` | MSX2 | `CALL FDISK` opens and reports "No drivers found" on a floppy-only machine. |

### openMSX tier (Sunrise IDE and turbo R)

| Test | What it checks |
|---|---|
| `sunrise` | `SUNRISE.DRV` loaded by `DEVICE=`: a 32 MB FAT16 disk becomes C:, gets a directory and two files, and they are read back. |
| `sunrise-fdisk` | `CALL FDISK` creates one partition, which is C: after a reset. |
| `sunrise-big` | An 8300 MB disk: FDISK makes two 4 GB FAT16 partitions, C: and (through `MAPDRV`) D:. |
| `sunrise-boot` | The boot firmware in the Sunrise flash starts the system from the disk with no floppy. |
| `install-sunrise` | `INSTALL.COM` installs the system on the Sunrise IDE disk. |
| `turbor-1mb` | Needs the FS-A1ST ROMs (`fs-a1st_*.rom`). A turbo R with a 1 MB external mapper: the kernel keeps both mappers, `XDIR` comes back to the prompt, and `MEMORY` shows the external mapper with all its segments free. |

### Hardware tier (fMSX fork: SD Mapper and Sunrise)

| Test | What it checks |
|---|---|
| `sdmapper` | Card 1: 32 MB FAT16, card 2 missing; C: is written and read back. |
| `sdmapper-big` | Card 2 of 8300 MB: FDISK makes two 4 GB partitions; the second starts past 4 GB (sector 800002h). |
| `sdmapper-boot` | `SDMAPPERv1.ROM` boots from card 1 (C:); card 2 is D:. |
| `sdmapper-msx1-cart`, `sdmapper-msx1-internal` | MSX1 64 KiB with no disk ROM: the firmware starts the full system in the cartridge's 512 KiB mapper. |
| `sdmapperv2-boot`, `sdmapperv2-msx1-cart`, `sdmapperv2-msx1-internal` | The same with the SD Mapper v2 (`SDMAPPERv2.ROM`). |
| `updater-v1`, `updater-v2` | `SDMUPD.COM` backs up the flash, writes a new image, verifies it, refuses an image for the other version, and restores the backup. |
| `updater-info` | `SDMUPD /I` identifies v1, v1 "1 MB" clones and v2. |
| `floppy-sdmram` | MSX1 64 KiB with disk ROM + SD Mapper RAM: `IO.SYS` moves the four pages to the cartridge mapper and installs the full kernel. |
| `install-sdmapper` | `INSTALL.COM` installs on an empty 1 GB card, which then boots with no floppy. |
| `install-fdisk` | `INSTALL.COM` menus: FDISK makes a 32 MB FAT12 and a FAT16 partition, and the system is installed on the first. |
| `chkdsk-lfn` | `CHKDSK /F` on a card with VFAT long names, in the root and in a directory, reports no error and leaves the card byte for byte as it was. |
| `big-file` | A file of 2600 MB on a 4095 MB card (`tests/bigfile.c`): reads and writes across 2 GB, appends, seeks, `_GETCLUS` above cluster 8002h; `fatcheck` finds no error in the card. |
| `fat32-read` | `tests/fat32rd.c` on a 300 MB card: `_DPARM`, `_ALLOC`, `_GETCLUS`, find, and reads by handle and by FCB of files whose clusters are above `FFFFh`. |
| `fat32-big` | A file of 2100 MB with 33600 clusters: reads in sequence and after seeks across 2 GB, and at the end of the file. |
| `fat32-far` | A volume of 20 GB: `FREE`, a directory beyond 8 GB, and `_RDDRV` and `_WRDRV` of a sector of more than 24 bits. In these three tests the card stays the same, byte by byte. |
| `fat32-files` | `tests/fat32wr.c` on a 300 MB card: it makes, grows, shortens and deletes files, by handle and by FCB, across cluster `FFFFh`. In all the tests from here on, `fatcheck` checks the card at the end. |
| `fat32-fat1` | The same, with only the second FAT active and a wrong FSInfo. |
| `fat32-dirs` | A root directory and a subdirectory that grow past one cluster, and a file moved between directories. |
| `fat32-full` | A write that fills the disk, and another one after the file is deleted. |
| `fat32-huge` | A file that reaches 4 GB minus 1 byte and is then shortened. |
| `fat32-shell` | `COPY`, `MD`, `MOVE`, `REN`, `DEL`, `RD` and `ATTRIB` beyond 8 GB. |
| `fat32-mount` | `MAPDRV` of a floppy image that is beyond 8 GB: a copy to it, and the error when it is deleted while mounted. |
| `fat32-undel` | `UNDEL` recovers a file, a directory and what was in it; a name that is in use becomes `FILE0001.UDL`. |
| `fat32-format` | `FORMAT C: /Q`, a copy of files and a `CHKDSK` with no errors. |
| `fat32-delall` | The same, with `DELALL`. |
| `fat32-bad` | `CHKDSK /F` on a volume damaged by `dostool fatbreak`: size, chain, first cluster, cross linked and lost clusters, `..`, FATs that differ and FSInfo. After the two cross linked files are deleted there is no error left. |
| `fat32-tools` | `CONCLUS`, `VSFT`, `XCOPY`, `XDIR` and the `@DISK*` variables on a volume of 20 GB. |
| `fat32-install` | A card of 8 GB: `FDISK` with one FAT32 partition, `INSTALL`, boot from the card and `CHKDSK`. |
| `install-sunrise-fmsx` | `INSTALL.COM` on the Sunrise slave; the next boot is from the slave, which becomes C:. |

## Continuous integration

`.github/workflows/test.yml` runs on every push to `main`, on every pull
request, and on demand (*Run workflow*). It:

1. builds `alefc` from <https://github.com/lvitals/alef> and the fMSX fork
   from <https://github.com/lvitals/fMSX>, and caches both until either
   repository gets a new commit;
2. runs `make` (the whole build);
3. runs `make -k test-core` and `make -k test-hw`.

The openMSX tier is skipped in CI because the FS-A1FX and FS-A1ST system
ROMs cannot be distributed. When a test fails, the job uploads `build/tests/*.scr` as the
`test-screens` artifact. Download it and compare each file with
`tests/<name>.out`. A green run uploads the disk images, drivers and
firmware as the `msxdos-build` artifact.

To reproduce CI locally, run the same steps:

```sh
make clean
make
make -k test-core
make -k test-hw
```

## When a test fails

```
build/bin/dostool same build/tests/dirs.msx2.scr tests/dirs.msx2.out
... line 7 differs ...
make: *** [Makefile:...: build/tests/dirs.msx2.ok] Error 1
```

1. Compare the actual screen with the expected one:
   `diff build/tests/dirs.msx2.scr tests/dirs.msx2.out`
2. Watch the test: run the same `fmsx` command line that `make -n` prints,
   without `SDL_VIDEODRIVER=dummy` and `-nosync`.
3. If the new screen is the correct one (an intended change), accept it:
   `cp build/tests/dirs.msx2.scr tests/dirs.msx2.out`. Review the diff in
   git before you commit.

## Adding a test

1. Write the expected screen in `tests/<name>.<machine>.out`. The easiest
   way is to run the test once, check the `.scr` by hand, and copy it.
2. Add a rule to the Makefile, next to similar tests:

   ```make
   # <one sentence: what the test proves>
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

3. Add the stamp to the right tier list (`CORETESTS`, `OMSXTESTS` or
   `SDMTESTS`).
4. Add a line to the catalog above, in both `docs/en/testing.md` and
   `docs/pt/testes.md`.

Rules for a good test:

- **One behavior per test**, stated in the comment above the rule.
- **Copy the disk** before the run (`$(TB)/<name>.dsk`), so that tests do
  not change shared images and can run in any order or in parallel.
- **Run it on MSX1 and on MSX2** when the behavior does not depend on the
  machine. Nothing in the kernel may assume MSX2.
- **Avoid host-dependent output**, such as the dates of new files. Use
  `DIR /W`, which shows no dates.
- **Leave enough frames** after the last key for the output to settle. Boot
  on MSX2 takes about 1100 frames more than on MSX1.
