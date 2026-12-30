# COMMAND.COM internal commands

This is the functional specification of the `CMDTAB` table in
`command/tables.c`. It describes the single `COMMAND.COM` used on every
medium. Square brackets mark optional parameters and `...` allows
repetition. `source` and `dest` accept the names, paths and wildcards of the
DOS parser.

The table has 77 entries, in this order:

```text
IF CD RD MD CDD CLS CPU DEL DIR END ERA IFF MEM REM REN SET VER VOL
BEEP BOOT COPY DATE DIRB ECHO ELSE EXIT FREE GOTO LOCK MODE MOVE
PATH POPD THEN TIME TYPE ALIAS ATDIR BASIC CHDIR COLOR ECHOS ERASE GOSUB
HERTZ INKEY INPUT MKDIR MVDIR PAUSE PUSHD RESET RMDIR RNDIR SHIFT ASSIGN
ATTRIB CDPATH CONCAT DSKCHK ENDIFF FORMAT MAPDRV MEMORY RALLOC RENAME
RETURN VERIFY BUFFERS DEVINFO DRIVERS DRVINFO HISTORY RAMDISK Z80MODE
SHELLRAM YENSLASH
```

Some kernel `CALL` statements also run as commands, without `CALL` (see
[kernel.md](kernel.md#basic-and-call-system)). The per-topic user help is in
[`help/`](../../../help/).

## Files, directories and volumes

| Command | Syntax | Effect |
|---|---|---|
| `CD`, `CHDIR` | `CD [drive:][path]` | Shows or changes the current directory. Searches `CDPATH`; `-` goes back to the previous directory. |
| `CDD` | `CDD [drive:][path]` | Like `CHDIR`, and also changes the current drive. |
| `PUSHD` | `PUSHD [drive:][path]` | Pushes the current directory and changes to the target. Without a target, swaps with the top of the stack. |
| `POPD` | `POPD` | Restores and removes the directory at the top of the stack. |
| `MD`, `MKDIR` | `MD path` | Creates a directory. |
| `RD`, `RMDIR` | `RD path... [/S] [/P] [/H]` | Removes directories. `/S` also removes their contents (DOS 1 mode only), `/P` asks for confirmation, `/H` includes hidden and system entries. |
| `DIR` | `DIR [file...] [/W] [/2] [/S] [/P] [/H]` | Lists directories. `/W` wide format, `/2` two columns, `/S` walks subdirectories (each with its files, as in MS-DOS 5), `/H` includes hidden and system files, `/P` pages. Sizes follow `DIRK`. |
| `DIRB` | `DIRB [file...] [/W] [/2] [/S] [/P] [/H]` | Same as `DIR`, with sizes always in bytes. |
| `VOL` | `VOL [drive:] [label]` | Shows or changes the volume label. |
| `FREE` | `FREE [drive:]` | Shows total, used and free space. |
| `COPY` | `COPY source... dest [/T]` | Copies one or more files. Accepts wildcards and concatenation of sources. `/T` keeps the date and time. |
| `CONCAT` | `CONCAT source... dest [/V] [/A] [/B] [/H] [/P] [/S]` | Concatenates sources. `/V` verifies, `/A` text up to `^Z`, `/B` binary, `/H` includes hidden and system files, `/P` confirms or pages, `/S` walks subdirectories (DOS 1 mode only). |
| `TYPE` | `TYPE file... [/A] [/B] [/H] [/P] [/S]` | Shows files: text or binary, hidden and system files (`/H`), paging, recursive search (`/S`, DOS 1 mode only). |
| `DEL`, `ERA`, `ERASE` | `DEL file... [/S] [/P] [/H]` | Deletes files. Accepts wildcards, recursion (`/S`, DOS 1 mode only), confirmation and hidden and system files (`/H`). |
| `REN`, `RENAME` | `REN source new_name [/S] [/P] [/H]` | Renames files, including sets selected by wildcards. |
| `RNDIR` | `RNDIR source new_name [/S] [/P] [/H]` | `RENAME` for directories only. |
| `MOVE` | `MOVE source... dest [/S] [/P] [/H]` | Moves files to another path or directory. `/S` (DOS 1 mode only) includes those in subdirectories. |
| `MVDIR` | `MVDIR source... dest [/S] [/P] [/H]` | `MOVE` for directories only. |
| `ATTRIB` | `ATTRIB [{+\|-}{R\|H\|A}]... [file...] [/S] [/P] [/H]` | Sets or clears the read-only, hidden and archive attributes. The system attribute is not offered, because a system `IO.SYS` or `MSXDOS.SYS` does not boot. Without `+`/`-` it lists the files with their attributes (without a file: all files). `/S` includes subdirectories. |
| `ATDIR` | `ATDIR {+H\|-H}... directory... [/S] [/P] [/H]` | `ATTRIB` for directories only. |
| `FORMAT` | `FORMAT [drive:] [choice] [/Q] [/X] [/S]` | Formats a drive, and may ask for the drive. `/Q` requests a quick format, and `/X` skips the warning before it starts. `/S` also writes the boot sector and copies `IO.SYS`, `MSXDOS.SYS` and `COMMAND.COM` from the boot drive, which cannot be the one formatted. |
| `VERIFY` | `VERIFY [ON\|OFF]` | Shows or changes DOS write verification. |
| `DSKCHK` | `DSKCHK [ON\|OFF]` | Shows or changes the disk change check. |
| `LOCK` | `LOCK [drive:] [ON\|OFF]` | Shows or changes the drive lock, when the driver supports it. |

## Environment, shell and display

| Command | Syntax | Effect |
|---|---|---|
| `SET` | `SET`, `SET name`, `SET name=value`, `SET /P` | Lists, shows, sets or removes environment items. `/P` pages the list. |
| `ALIAS` | `ALIAS`, `ALIAS name`, `ALIAS name=text`, `ALIAS /R`, `ALIAS /S file`, `ALIAS /L file` | Lists, shows and sets aliases. Clears, saves or loads the set. |
| `PATH` | `PATH [list]`, `PATH + item...`, `PATH - item...` | Shows, replaces, adds or removes directories of the program search path. |
| `CDPATH` | `CDPATH [list]`, `CDPATH + item...`, `CDPATH - item...` | The list that `CHDIR` searches for directories. |
| `HISTORY` | `HISTORY`, `HISTORY /P`, `HISTORY /D`, `HISTORY size` | Lists from oldest to newest. `/P` pages, `/D` clears, and `size` sets the buffer to 128-4095 bytes and clears it. Needs `SHELLRAM` on. |
| `SHELLRAM` | `SHELLRAM [ON\|OFF] [/T]` | Shows or changes the use of the shell's private mapper segment. `/T` does not save the choice. |
| `YENSLASH` | `YENSLASH [ON\|OFF] [/T]` | Shows or changes the display of backslash instead of the yen sign. `/T` is temporary. |
| `ECHO` | `ECHO [text\|ON\|OFF]` | Shows text, or shows or changes batch echo. |
| `ECHOS` | `ECHOS [text]` | Shows text without the line ending of `ECHO`. |
| `REM` | `REM [text]` | Comment; no effect. |
| `PAUSE` | `PAUSE [message]` | Shows an optional message and waits for a key. |
| `CLS` | `CLS` | Clears the screen. |
| `COLOR` | `COLOR fore [back [border]]` | Sets colors 0 to 15 through the BIOS variables and routine. |
| `MODE` | `MODE columns [lines]` | Selects 1-80 columns and 1-26 lines. Refuses more than 40 columns when the VDP cannot show them (MSX1). |
| `BEEP` | `BEEP` | Sends BEL. |
| `HERTZ` | `HERTZ 50\|60` | Selects the VDP frequency on compatible machines. No effect on MSX1. |
| `INKEY` | `INKEY [prompt] %%name [flags]` | Reads a key into a variable. Flags: `1` does not wait, `2` empties the buffer, `4` stores the hex code; they can be added (0-7). |
| `INPUT` | `INPUT [prompt] %%name` | Reads an editable line into an environment variable. |
| `DATE` | `DATE [date]` | Shows or changes the date, in the regional format. |
| `TIME` | `TIME [time]` | Shows or changes the time. |
| `VER` | `VER` | Shows the MSX generation (MSXVER, BIOS `002Dh`), the CPU (GETCPU on turbo R, Z80 on others), the kernel version, the MSX-DOS API version (`_DOSVER`) and the `COMMAND.COM` version. In DOS 1 mode the API shows `3.0 (MSX-DOS 1 mode)` when the master Disk ROM is this system's (signature `DOS3` at `407Bh`), and `Not available` / `MSX-DOS 1` with another DOS 1 Disk ROM. |

## Batch and flow control

| Command | Syntax | Effect |
|---|---|---|
| `IF` | `IF [NOT] condition [AND\|OR\|XOR condition...] [THEN] command` | Runs a command conditionally. Supports comparisons, `EXIST`, negation, boolean operators and values protected by `{...}`. |
| `IFF` | `IFF [NOT] condition [AND\|OR\|XOR condition...] [THEN]` | Opens a conditional block, which can be nested. |
| `THEN` | `THEN` | Marks the true branch of `IFF`. |
| `ELSE` | `ELSE` | Switches to the false branch of the block. |
| `ENDIFF` | `ENDIFF` | Closes the `IFF` block. |
| `GOTO` | `GOTO label` | Jumps to a label in the current batch file. |
| `GOSUB` | `GOSUB label [arguments...]` | Calls a batch subroutine. The stack holds up to eight levels. |
| `RETURN` | `RETURN` | Returns from `GOSUB`. |
| `SHIFT` | `SHIFT [/n]` | Shifts the batch parameters. `/n` chooses the first parameter affected. |
| `END` | `END` | Ends the current batch file. |
| `EXIT` | `EXIT [code]` | Ends this shell invocation, with an optional code. |

## Memory, CPU, boot and BASIC

| Command | Syntax | Effect |
|---|---|---|
| `MEM` | `MEM` | Shows a summary of system and shell memory. |
| `MEMORY` | `MEMORY [/K] [/P]` | Shows total, free and used RAM per mapper, TPA, history, aliases and shell swap. `/K` uses KiB, `/P` pages. |
| `BUFFERS` | `BUFFERS [count]` | Shows or changes the number of kernel buffers. |
| `RAMDISK` | `RAMDISK`, `RAMDISK size[K] [/D]`, `RAMDISK /D` | Shows, creates, resizes or destroys the RAM disk, rounded to 16 KiB segments. |
| `RALLOC` | `RALLOC`, `RALLOC drive:`, `RALLOC drive: ON\|OFF` | Lists drives in reduced allocation mode, shows one drive, or toggles the mode that limits `_ALLOC` to 32 MiB. `ZALLOC=ON` allows reporting zero free without scanning the FAT. |
| `CPU` | `CPU [Z80\|R800-ROM\|R800-DRAM]` | Shows or selects the processor and mode on the turbo R. Reports that it is not available on other machines. |
| `Z80MODE` | `Z80MODE slot[-subslot]\|0 [ON\|OFF]` | Shows or changes the switch to Z80 when the given MSX-DOS driver is called. `0` selects the master Disk ROM. turbo R only. |
| `BOOT` | `BOOT drive:` | Sets the drive (A: to H:) used the next time the system is entered. |
| `BASIC` | `BASIC` | Restores the required state and returns to BASIC. |
| `RESET` | `RESET` | Runs the BIOS reset entry. |

## Drivers, devices and mapping

| Command | Syntax | Effect |
|---|---|---|
| `ASSIGN` | `ASSIGN`, `ASSIGN drive:`, `ASSIGN source: dest:` | Clears all assignments, shows one drive, or creates or removes a drive assignment. |
| `MAPDRV` | `MAPDRV [/L] drive: partition\|d\|u\|s [device] [slot[-subslot][:segment]]`; `MAPDRV drive: [/]file [/RO]`; `MAPDRV /F list` | Maps a partition (`0` is the whole device), restores the boot map (`d`), unmaps (`u`), looks up the partition on every access (`s`), or mounts an image file. `/L` locks after mapping, `/RO` mounts a file read-only, and `/` forces a name that starts with a digit. `/F` runs each line of a text file as the arguments of `MAPDRV`, up to the first error; lines that start with `;` are comments. |
| `DRIVERS` | `DRIVERS` | Lists the installed drivers, their slots and drives. |
| `DRVINFO` | `DRVINFO` | Shows detailed information on the drivers and their drives and LUNs. |
| `DEVINFO` | `DEVINFO slot[-subslot][:segment]\|0` | Lists the devices of an MSX-DOS driver: manufacturer, names, serial, type, capacity and flags. `0` selects the master Disk ROM. |

## Special names

`MEM` and `MEMORY` are different commands. The groups `CD`/`CHDIR`,
`RD`/`RMDIR`, `MD`/`MKDIR`, `DEL`/`ERA`/`ERASE` and `REN`/`RENAME` are
required aliases. `ATDIR`, `MVDIR` and `RNDIR` select directories, while
their pairs `ATTRIB`, `MOVE` and `RENAME` select files.

Keep this specification in step with changes to `CMDTAB` and to the
parsers.
