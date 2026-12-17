# SD Mapper: flashing the firmware and installing msxdos

A step-by-step guide for owners of an SD Mapper (FBLabs) with the factory
firmware who want to write the msxdos boot firmware and install msxdos on SD
cards. The example machine is an MSX1 with 64 KiB and no floppy drive.

## 0. Status

| Step | Status |
|---|---|
| Firmware for the SD Mapper **v1** (msxsdmapper) | ready, tested in the fMSX fork |
| Boot from the card, both cards, FAT16 up to 4 GB | tested in fMSX (MSX2 with 256 KiB) |
| INSTALL.COM on the second card | tested in fMSX |
| **MSX1 64 KiB, no Disk ROM, with the SD Mapper's mapper** | tested in fMSX (`sdmapper-msx1-cart`, `sdmapper-msx1-internal`): full system, 512K mapper, 51K TPA |
| The same, booting from floppy (ESC), with a Disk ROM | tested in fMSX (`floppy-sdmram`): `IO.SYS` moves the pages to the cartridge mapper |
| Writing the flash with `SDMUPD.COM` (`build/updater`), v1 and v2 | tested in the fMSX fork, which emulates the flash (`updater-v1`, `updater-v2`): backup, write, verify and restore; **not tested on hardware** |
| Firmware for the SD Mapper **v2** (msxsdmapperv2), `SDMAPPERv2.ROM` | ready, tested in the fMSX fork (`-sdmv2`; `sdmapperv2-boot`, `sdmapperv2-msx1-cart`, `sdmapperv2-msx1-internal`); `SDMAPPER.DRV` detects v1 or v2 by itself |

**None of this has run on real hardware yet.** Before writing the flash, do
steps 1 to 5 and have the recovery path of step 4 ready.

## 1. What you need

- The SD Mapper and the MSX.
- A PC with an SD card reader (Linux in the examples; for Windows see step 9).
- An SD card with the original system working on the SD Mapper (the card
  you already use). It is how you run the flash writer.
- One or two cards for msxdos (SD or SDHC, up to 32 GB; the system uses FAT16
  partitions of up to 4 GB).
- **A recovery path** (step 4): an EPROM/flash programmer with a PLCC32
  adapter (for example a TL866), another MSX with a floppy drive, or
  someone who can rewrite the chip.
- This repository built on the PC: `make firmware img install`.

## 2. Identify the SD Mapper version

The two versions are not compatible. **Writing the image of one version to
the other bricks the cartridge.**

| | v1 (msxsdmapper) | v2 (msxsdmapperv2) |
|---|---|---|
| Switches | RAM on/off; **Mapper or MegaRAM** | RAM on/off; **firmware choice** (two halves of the flash) |
| Factory driver message | "SDMapper Driver", "Slot expanded and Memory Mapper enabled", "Slot expander and MegaRAM enabled" or "Slot expander/Mapper/MegaRAM disabled" | driver v1.1.x for "SD Mapper v2" |
| Factory flash writer | SDMUPD.COM | FBL-UPD.COM |
| Flash chip | AM29F010 (128 KB, PLCC32) | 256 KB, two halves |

v1 uses `build/firmware/SDMAPPERv1.ROM`. v2 uses
`build/firmware/SDMAPPERv2.ROM`: 128 KB for one half of the flash, with the
firmware in all eight banks, because the v2 SPI port only appears with bank 7
at `4000h-7FFFh`. On the v2 the half switch leaves the original firmware in
the other half, as a fallback. `build/updater/SDMUPD.COM` writes both: it
detects the version from the hardware and refuses an image for the other
one.

### v1 "1 MB" clones

Some v1 clones are sold as "SD Mapper/Megaram 1 MB": 512 KB of mapper and
512 KB of MegaRAM at the same time (the original v1 has one RAM and a
Mapper/MegaRAM switch). msxdos uses only the mapper. On such a clone, run
this on the original system before writing anything:

```text
A:\>SDMUPD /I
A:\>SDMUPD /B:FLASH.ROM
```

The first shows register `4800h` and what each subslot holds. The second
only saves the flash (your fallback). The firmware expects the mapper in
subslot 3 and bits 4 and 5 of `4800h` set with the RAM on. If `/I` shows
something else, the firmware must be adapted to the clone before writing. In
fMSX, `-sdmram -sdmmega` imitates a clone with the MegaRAM in subslot 2 (a
guess: the real clone layout is not known).

## 3. Set the switches (v1)

- **RAM on, Mapper mode** (not MegaRAM). On an MSX1 with 64 KiB, the
  cartridge's 512 KB mapper is the only mapper, and the full kernel needs
  it.
- With the RAM on, the cartridge enables its slot expander (v1: flash and
  cards in subslot 1, mapper in subslot 3; v2: 0 and 1). **Put the
  cartridge in a non-expanded slot.** Cartridge slots on an MSX1 are usually
  not expanded.
- The MegaRAM is for loading MegaROM games from disk. It is not a memory
  mapper, and msxdos does not use it.

Power on with the original system's card and check that the driver message
says "Slot expanded and Memory Mapper enabled".

## 4. Prepare the recovery before writing

`SDMUPD.COM` erases the flash (on the v2, only the half selected by SW1,
sector by sector) and then writes it. If power fails in the middle, or the
image does not work on your machine:

- With an erased flash the MSX ignores the cartridge and starts BASIC. The
  hardware is not damaged, but **without a DOS you cannot run the writer
  again**. On an MSX1 without a floppy drive, recovery means removing the
  PLCC32 chip and rewriting it in a programmer, or using another MSX with a
  floppy drive.
- Keep the original firmware image on the PC, `ORIGINAL.ROM` (128 KB): the
  backup `SDMUPD /B:` makes (step 8), or the image built by the
  msxsdmapper project.
- Check that the chip is in a PLCC32 socket (it usually is). If it is
  soldered, recovery needs rework: think twice.

## 5. Rehearse in the emulator

The fMSX fork (<https://github.com/lvitals/fMSX>) emulates the SD Mapper v1
with both cards. `-sdmram` turns the RAM switch on in Mapper mode (the
expander and the 512 KB mapper), `-sdmv2` selects the v2, and `-sdcard1` and
`-sdcard2` put an image in each card slot. From the repository root:

```sh
make firmware img install
cp --sparse=always build/msxdos.img /tmp/sd1.img
build/bin/dostool sparse 1024 /tmp/sd2.img
fmsx -msx2 -ram 256k -rom 5 build/firmware/SDMAPPERv1.ROM -sdmapper 1 \
   -sdcard1 /tmp/sd1.img -sdcard2 /tmp/sd2.img
```

For the v2: `-rom 5 build/firmware/SDMAPPERv2.ROM -sdmapper 1 -sdmv2`.

In the emulated MSX the system boots from card 1. The empty card 2 gets the
next letter, and `INSTALL D: /Y` (use its letter) partitions it, formats it
and copies the system.

Your case, an MSX1 with 64 KiB and no floppy, with the cartridge RAM on:

```sh
fmsx -msx1 -ram 64k -nodiskrom -sdmapper 1 -sdmram -rom 5 build/firmware/SDMAPPERv1.ROM \
   -sdcard1 /tmp/sd1.img -sdcard2 /tmp/sd2.img
```

The system boots from card 1, which is A:. `MEM` shows the cartridge's 512K
mapper (slot 1-3; on the v2, 1-1). Add `-sdmlate` to rehearse a BIOS that
keeps the internal RAM (the firmware then swaps it for the cartridge
mapper).

## 6. The files

After `make firmware img`:

| File | Purpose |
|---|---|
| `build/firmware/SDMAPPERv1.ROM` | v1 flash image (128 KB: firmware in the first bank, FFh in the rest) |
| `build/firmware/SDMAPPERv2.ROM` | image of one half of the v2 flash (128 KB: firmware in all eight banks) |
| `build/msxdos.img` | card image: MBR and one FAT16 partition with the system, the `.DRV` files and the tools |
| `build/updater/SDMUPD.COM` | the flash writer for v1 and v2 (`updater/`) |

The card image is 128 MB by default. For a larger partition:
`make img IMGSIZE=4000` (up to 4095 MB per partition; the file is sparse).

`SDMUPD.COM` needs a DOS compatible with MSX-DOS 2 (the factory firmware
works). It:

- finds the v1 (port `5Fh`) or the v2 (flash page at `7000h`) from the
  hardware, and on the v2 reports the flash half (switch SW1);
- recognizes the image (the msxdos firmware by its `MSXDOSFW` signature, the
  original firmware by its driver name) and refuses an image for the other
  version (`/F` writes it anyway);
- saves the flash before erasing with `/B:file`;
- erases only what is not already erased, sector by sector, so on the v2 the
  other half stays. If the chip cannot erase sectors, `/C` erases the whole
  chip (on the v2, both halves);
- verifies every block and, at the end, the whole flash against the image.

`SDMUPD /L` lists the supported chips, and `SDMUPD /E` only erases.
`SDMUPD /I` only reads: it shows the interface status register and what each
subslot holds (RAM, MegaRAM, mapper and its size), to check a clone before
writing. Chips that write by pages (AT29C010A, SST29EE010) are not
supported.

## 7. Copy the writer and the image to the original system's card

On the PC, with the original system's card in the reader (its first
partition is FAT16):

```sh
lsblk                                   # find the card, for example sdb
sudo mount /dev/sdb1 /mnt
sudo cp build/updater/SDMUPD.COM build/firmware/SDMAPPERv1.ROM ORIGINAL.ROM /mnt/
sudo umount /mnt
```

## 8. Write the flash (on the MSX)

1. Put the original system's card in slot 1 of the SD Mapper and power on.
2. At the prompt:

   ```text
   A:\>SDMUPD /B:FLASH.ROM SDMAPPERv1.ROM
   ```

3. Expected output (in fMSX):

   ```text
   SD Mapper flash updater
   SD Mapper v1 in slot 1, AMD AM29F010
   Image: MSXDOS firmware, SD Mapper v1
   Saving the flash to FLASH.ROM ................................ OK
   Erasing ................................ OK
   Writing ................................ OK
   Verifying ................................ OK
   Done: turn the MSX off and on.
   ```

   `FLASH.ROM` is a copy of what the flash held. Keep it: it is your way
   back (step 12). On the v2 the first line says
   `SD Mapper v2 in slot 1-0, ..., half 0 (SW1)` and the image is
   `SDMAPPERv2.ROM`.
4. **Do not power off or reset while it writes.** If it stops before
   "Erasing" (image refused, wrong file, unknown chip), nothing was erased.
5. Power off the MSX.

## 9. Write msxdos to a card

This erases the whole card. Do not use the original system's card.

Linux (check the device with `lsblk` first; writing to the wrong disk erases
your PC):

```sh
lsblk
sudo dd if=build/msxdos.img of=/dev/sdX bs=4M conv=fsync status=progress
sync
```

Windows: Win32 Disk Imager, Rufus (DD mode) or balenaEtcher, with
`msxdos.img`.

## 10. First boot

1. Put the msxdos card in slot 1 of the SD Mapper.
2. Power on. The firmware reads sector 0 of each card and boots from the
   first one that holds a boot record (see
   [kernel.md](kernel.md#boot-firmware)):

   ```text
   Starting MSX-DOS..........
   ```

   The boot card gets the first free letter (A: without a floppy drive),
   and the other card the next one.
3. Holding **ESC** during boot skips the card (the machine goes on to the
   floppy or to BASIC).

The MBR and the boot sector are written by `mkdsk -part ... -mbr` (the
`msxdos.img` images) and by `INSTALL.COM`. A card partitioned only by FDISK,
without INSTALL, has no MBR code, and the firmware does not boot from it. A
card without partitions (file system in sector 0) does not boot either: it
needs an MBR.

MBR and boot sector messages (any key restarts; with ESC held at boot, BASIC
starts):

| Message | Cause |
|---|---|
| `No active partition` | no partition table entry is marked 80h |
| `Disk read error` | the first sector of the partition could not be read |
| `Missing operating system` | the active partition has no boot sector (`55h AAh` and the `EBh` jump) |
| `Boot error` | the boot sector did not find `IO.SYS` in the root, or could not read it |

## 11. The second card

With the system running, put an empty card in slot 2 and type:

```text
A:\>INSTALL B: /Y
```

Use the letter of the second card. It partitions the whole card (one FAT16
partition of up to 4 GB), formats it and copies the system, the drivers and
the tools, with a `CONFIG.SYS` and an `AUTOEXEC.BAT`. INSTALL refuses the
boot drive.

Without `/Y`, INSTALL is a 40-column menu in three steps (arrows and RETURN,
or the number; ESC goes back):

1. the unit, among all found: floppy drives and every device of the drivers
   (SD Mapper, Sunrise IDE…), with or without a drive letter, and what each
   one holds;
2. where: on a card without partitions, one partition for the whole card
   (FAT16 or FAT12), or your own partitions with FDISK, which opens directly
   on the card (T chooses FAT12 or FAT16, A adds, W writes) and returns to
   INSTALL on ESC. On a card with partitions, the primary FAT partition,
   which is formatted and made active;
3. a summary to confirm.

On a floppy, INSTALL only copies the files (the floppy must be formatted).

A single 8 GB card does not become an 8 GB drive: FAT16 limits each drive to
4 GB. A larger card can have several partitions, and `MAPDRV` maps the other
partitions to letters.

## 12. Going back to the original firmware

On msxdos, with `SDMUPD.COM` and the backup `FLASH.ROM` (or
`ORIGINAL.ROM`) on a card:

```text
A:\>SDMUPD FLASH.ROM
```

Then power off. This was tested in fMSX, not on hardware. If it fails,
recover with the original system's card on an MSX with a floppy drive, or
with a chip programmer.

## 13. Troubleshooting

| Symptom | Likely cause |
|---|---|
| The machine starts BASIC | no card with a boot record in sector 0 (a card made on a PC, or only by FDISK, has none), ESC held, or an empty flash |
| It boots, but card 2 has no letter | card missing or not recognized; reinsert it and reset |
| "Configuration too large for memory" | the mapper is smaller than needed (today 256 KiB; the goal is 128 KiB) |
| "No SD Mapper found" in SDMUPD | the cartridge is in an expanded slot with the RAM on, or the flash did not answer |
| "Flash ID ... not known" | a chip SDMUPD does not know (`SDMUPD /L` lists the supported ones) |
| The v2 does not boot with the v1 image (or the reverse) | wrong image: write the right one with SDMUPD.COM (on the v2 the other half, chosen by SW1, still has what it had) |
