# Installation

> **Status:** everything below is tested in emulators (fMSX and openMSX). The
> boot firmware and `SDMUPD.COM` have **not yet run on real hardware**. Before
> you write a flash chip, have a way to restore it (see
> [Flashing the boot firmware](#4-flashing-the-boot-firmware-sd-mapper)).

Build everything first (see [building.md](building.md)):

```sh
make
```

## 1. Floppy disk (any MSX with a disk drive)

`build/msxdos.dsk` is a bootable 720 KB floppy with the system, the tools
(`A:\TOOLS`, added to `PATH` by `AUTOEXEC.BAT`) and the help library.

**In an emulator:**

```sh
make run              # fMSX (MSX2) or openMSX, whichever is installed
make run MSX=msx1     # MSX1 in fMSX
make run EMU=openmsx OPENMSX_MACHINE=Panasonic_FS-A1ST OPENMSX_EXT=ram1mb
```

**On real hardware:** write `build/msxdos.dsk` to a 720 KB floppy with your
usual tool (for example a USB floppy drive and `dd`, a Gotek with FlashFloppy,
or an MSX disk copier), then boot from it.

What you get depends on the memory (see
[architecture.md](architecture.md#memory-configurations)): 128 KiB with a
mapper runs the full kernel, and 64 KiB without a mapper runs DOS 1 mode.

### WebMSX, with the hard disk

The WebMSX hard disk is a Nextor ROM. `msxdos.dsk` starts both ways:

- **In the floppy drive:** the floppies are `A:` and `B:`, and the hard disk
  is `C:`, whatever the WebMSX option. With 128 KB of RAM the floppy
  starts, but the hard disk cannot be accessed.
- **In the hard disk itself:** this needs 256 KB of RAM (WebMSX gives 512 KB)
  and `NEXTOR.DRV` in the root of the image. Use `build/webmsx-hd.dsk`, a
  128 MB FAT16 disk with the whole system, which `make` creates (it alone:
  `make hdimg`; another size: `make hdimg IMGSIZE=64`). `msxdos.dsk` works
  too.

To format the hard disk as FAT32, from the floppy (**it erases everything on
the hard disk**):

1. In WebMSX, start with `msxdos.dsk` in drive A, and only then put in a new
   hard disk, of 64 MB or 128 MB.
2. Type `FDISK`, and press `1` (the ROM) and `1` (the disk).
3. If it has partitions already, `D` and `Y`.
4. `T` until `FAT32` shows, `A` for one partition of all the space, `W` and
   `Y` to write it.
5. Reset the MSX. The disk is drive `C:`.

If the MSX goes to BASIC without reading the floppy: the empty disk of WebMSX
is already formatted as FAT16 and, with the hard disk first, Nextor only tries
to start from it. Take the hard disk out, reset, and put it in after the
start, or open WebMSX with `?PRESETS=HARDDISKC`, which puts the floppy first.

An image with partitions, such as `msxdos.img`, can be used from the floppy,
but it does not start from a Nextor ROM: it needs the firmware of section 4.

## 2. SD card or IDE disk image

`build/msxdos.img` is a disk with an MBR and one active FAT16 partition
(`IMGSIZE`, 128 MB by default). It holds the system, `SDMAPPER.DRV`,
`SUNRISE.DRV`, the tools and the help library. The interface must have the
msxdos boot firmware in its flash (section 4).

**Linux.** Check the device name first, because writing to the wrong disk
erases it:

```sh
lsblk
sudo dd if=build/msxdos.img of=/dev/sdX bs=4M conv=fsync status=progress
sync
```

**Windows.** Use Win32 Disk Imager, Rufus (DD mode) or balenaEtcher with
`msxdos.img`.

Insert the card (slot 1 of the SD Mapper) or connect the disk (Sunrise
master) and power on. The firmware boots from the first device whose sector 0
is a Z80 boot record. Hold **ESC** during boot to skip it and go to the floppy
or to BASIC.

## 3. Installing with INSTALL.COM

`build/install.dsk` is an install floppy. Its `CONFIG.SYS` loads
`SDMAPPER.DRV` and `SUNRISE.DRV`, and `INSTALL.COM` puts the system on any
unit they find.

```text
A:\>INSTALL
```

The menu has three steps:

1. **Unit:** every drive and every device of the loaded drivers, with what
   it holds.
2. **Layout:** on an empty device, one partition (FAT12, FAT16 or FAT32) or
   your own partitions through FDISK. On a partitioned device, the primary FAT
   partition becomes the active one and is formatted.
3. **Confirm.**

Non-interactive: `INSTALL d: /Y` gives the device of drive `d:` one active
partition, FAT16 up to 4 GB and FAT32 above that, and installs the system. INSTALL writes the MBR
and boot sector code, so the boot firmware can start the disk.

A second SD card, from a running system:

```text
A:\>INSTALL B: /Y
```

## 4. Flashing the boot firmware (SD Mapper)

The SD Mapper needs `build/firmware/SDMAPPERv1.ROM` (v1) or
`SDMAPPERv2.ROM` (v2) in its flash. `build/updater/SDMUPD.COM` writes it, and
it needs a running MSX-DOS 2 compatible system to run.

1. **Identify the cartridge:** `SDMUPD /I`
2. **Set the switches (v1):** RAM on, Mapper mode (not MegaRAM). Put the
   cartridge in a non-expanded slot.
3. **Have a recovery path** before writing: an EPROM/flash programmer with a
   PLCC32 adapter (for example a TL866), another MSX with a floppy drive, or
   someone who can rewrite the chip.
4. **Rehearse in the emulator:** the `make test-hw` tests cover the whole
   procedure.
5. **Back up and write:**

   ```text
   A:\>SDMUPD /B:FLASH.ROM SDMAPPERv1.ROM
   ```

   `/B:` saves the current flash (128 KB) before anything is erased. Every
   block is read back after it is written. An image for the other version is
   refused unless you pass `/F`.
6. **Restore the old firmware** at any time:

   ```text
   A:\>SDMUPD FLASH.ROM
   ```

Other options: `SDMUPD /L` lists the supported flash chips, `SDMUPD /E` only
erases, and `/C` erases the whole chip when a sector erase fails.

The Sunrise IDE images are `build/firmware/SUNRISE.ROM`, and
`SUNRISE-CLONE.ROM` for clones that wire the flash data bits in reverse.
Write them with an external programmer.

## 5. Boot messages

| Message | Cause |
|---|---|
| `No active partition` | No partition table entry is marked active (80h). |
| `Disk read error` | The first sector of the partition could not be read. |
| `Missing operating system` | The active partition has no boot sector. |
| `Boot error` | The boot sector did not find or could not read `IO.SYS` in the root directory. |

A card partitioned by FDISK alone, without INSTALL, has no MBR code, and the
firmware does not boot from it. Use INSTALL or `msxdos.img`.

The step-by-step SD Mapper guide is in
[internals/sd-mapper.md](internals/sd-mapper.md). The boot descriptor, and how
to boot another operating system, are in
[internals/kernel.md](internals/kernel.md#boot-firmware).
