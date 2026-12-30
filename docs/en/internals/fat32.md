# FAT32

How FAT32 works in the kernel, in the tools and at boot. `FDISK` and `INSTALL`
make FAT32 volumes, `FORMAT /Q` clears them and `CHKDSK` checks them. In the
tests, `mkdsk -part32` makes images, and `dostool fatcheck` checks them.

## Limits

| | |
|---|---|
| Volume | from 33 MB to 2 TB, the most of the partition table |
| File | 4 GB minus 1 byte |
| Kernel | DOS 2 only: DOS 1 mode refuses the volume |
| Driver | only those of msxdos: an old driver takes sectors of 23 bits |
| Mounted image | cannot be FAT32, but its file can be on a FAT32 volume |

Out of scope: long names (only the 8.3 name is seen), exFAT, and sectors other
than 512 bytes.

## Space

Free bytes in each bank of the kernel before FAT32. With reading, writing
and the tools done, 52 are left in bank 2, 2233 in bank 4 and 2420 in bank 6:

| Bank | Free | Use for FAT32 |
|---|---|---|
| 1 | 3847 | |
| 2 | 2913 | FAT, buffers, directories and files: only what runs on every access |
| 3 | 10899 | none: it holds FDISK, which is copied to page 2 |
| 4 | 3261 | free space count, `_GETCLUS`, FSInfo, MSX DPB |
| 6 | 3436 | reading the BPB (`NEW_UPB6`), `FORMAT` |

Bank 2 is full. To make room, `CLEAN_DISK`/`DIRTY_DISK` and `Q_FAT_INIT` can
move to bank 4, because they run rarely.

The structures below live in the data segment of the kernel, in the mapper,
so they take nothing from the TPA.

## Clusters of 32 bits

- **In registers,** a cluster stays in `DE` (or `BC`), and a new variable,
  `CLU_HI`, holds its high word, going in and coming out of `Q_FAT_LOOKUP`,
  `Q_CLU_TO_SEC`, `Q_FAT__SET`, `Q_AL_CLUSTERS` and `Q_FR_CHAIN`. On FAT12
  and FAT16 these routines do not look at it, so those paths only gain a
  test of the volume type. Where there are two clusters, the high word of the
  second one, in `BC`, is in `LNK_HI`: the value that `Q_FAT__SET` writes, and
  the first cluster that `Q_AL_CLUSTERS` returns.
- **End of chain:** `DE` = `FFFFh` and `CLU_HI` = `FFFFh`. In FAT32 `FFFFh`
  alone is the low half of a valid cluster (`1FFFFh`), so every test for a
  negative cluster has to look at both.
- **In the structures,** no field moves. The high words go to new places:

| Structure | Where |
|---|---|
| Unit descriptor | Offsets 106 to 127, in place of the fields of a mounted file (`UD_MOUNT_*`) |
| Open file (`FAB_*`) | At the end; it grows from 55 to 66 bytes |
| FIB | Bytes 56 to 63, unused today |
| FCB | In fields that change meaning, see below |

A mounted image has at most 65535 sectors, which is too few for FAT32, so
one descriptor never needs both uses of offsets 106 to 127. All the
descriptors take 128 bytes, instead of 106. So `BUFFERS 99` reaches 19
buffers on a 128 KiB MSX2, one less than before. The 22 bytes are:

| Size | Field |
|---|---|
| 4 | Sectors per FAT |
| 2 | First data sector, high word |
| 2 | Cluster count, high word |
| 4 | Root cluster |
| 2 | Current directory cluster, high word |
| 2 | Next cluster to allocate, high word |
| 2 | FSInfo sector |
| 4 | Free cluster count |

The active FAT, when the mirroring is off, goes in
`UD_FIRST_ROOT_DIR_SECTOR`, which has no use in FAT32.

The FIB does not have room for everything: bytes 56 to 59 hold the first
cluster of the entry, 60 and 61 the high word of `DE_START`, and 62 and 63
that of `DE_CLUSTER`. `_FNEXT` works out the next cluster and the sector
again from these.

A FCB has no free byte. In FAT32 its first cluster takes offsets 26 to 29,
and the cluster of the directory 24, 25, 30 and 31. The position reached in
the chain, which was there, goes to a variable of the kernel that holds it
for the last FCB used. With another FCB the chain is followed from the start.

## The root directory

The mark of the root stays: a negative cluster in
`UD_CURRENT_DIR_FIRST_CLUSTER`, `DE_START` and `FAB_FIRST_DIR_CLUSTER`.
Only `Q_DI_FIRST` turns it into the root cluster, and from there on the
root is read as a subdirectory. All the existing tests for the root remain
valid, and `..` with cluster 0 still means the root. What has to change is
the code that assumes that the root cannot grow.

## Writing

- **FAT:** the top 4 bits of each entry are kept. Every copy is written, or
  only the active one if mirroring is off.
- **Allocation:** the search goes on from the last cluster allocated, which
  the first time comes from the FSInfo, and goes round the disk once. If the
  disk fills up, what that write had allocated is freed again.
- **FSInfo:** the number of free clusters and the last one allocated are
  written after each allocation and each release. A value larger than the
  volume, or `FFFFFFFFh`, is not used: the whole FAT is counted, but only when
  something asks for the free space; until then the FSInfo has `FFFFFFFFh`.
  See [Speed](#speed). After a write with `_WRDRV` or `_WRABS` the number
  is read again.
- **Size:** a file has at most 4 GB minus 1 byte.

On FAT32, `UNDEL` does not have the late copy of the FAT that it uses on FAT12
and FAT16. It takes the deleted file as if it had been in one piece, from the
first cluster on, which the directory entry keeps. If one of those clusters is
in use by now, the file comes back shorter. A file that was fragmented comes
back with wrong contents, and no warning. To help it, with 65536 free clusters
or more the kernel does not use again soon those that were just freed. The code
is in `tools/lib/undel32.c`.

In a mounted image, the high word of the first cluster and the high byte of the
first sector are in place of `UD_FIRST_DEVICE_SECTOR`, which has no use there.

## Formatting

- **`FDISK`** proposes the first file system that holds the free space: FAT12
  up to 32 MB, FAT16 up to 4 GB and FAT32 from there on. The `T` key takes
  another one. The FAT32 partition is of type `0Ch`, with 32 reserved sectors.
- **`INSTALL`** uses the same geometry.
- **Cluster size:** the one that leaves each FAT with 2048 sectors at most, until
  clusters have 32 KB. A card of 8 GB or less has up to 262 thousand clusters.
- **`FORMAT /Q`** (choice `FBh` of `_FORMAT`) clears the FATs and the root and
  makes the FSInfo again; the boot sector does not change. The FATs are long,
  and to write them sector by sector is slow: choice `FAh` is the same, but the
  caller gives a buffer **already full of zeros**, which is written many
  sectors at a time. `FORMAT` and `DELALL` use `FAh`.
- Choices `FCh` to `FFh`, which change the boot sector, are refused with
  `.IFORM`: they would erase the new fields of the BPB. `FIXDISK` uses them.

## Boot

The MBR code reads the boot sector of the active partition. That of a FAT32
volume (`boot/boot32.c`) starts at `5Ah`, after the larger BPB, and fits in one
sector. It follows the chain of the root, finds `IO.SYS` and reads it; `IO.SYS`
must be in consecutive clusters and have 15872 bytes at most. `IO.SYS` looks
for `MSXDOS.SYS` with clusters and sectors of 32 bits, anywhere on the volume.

The copy of the boot sector is in sector 6, and that of the FSInfo in sector 7.

## CHKDSK

The code is in `tools/lib/chkdsk32.c`. A bit for each cluster does not fit in
memory on every volume, so `CHKDSK` checks the volume in windows of some 120
thousand clusters. For each window it walks the directories, to know which
clusters are in use, and then reads the part of the FAT of that window, to find
the lost ones and compare the copies.

- A card of 8 GB made by `FDISK` has three windows. With many files, the time
  grows with the number of windows.
- With `/F`, each correction is written at once, not at the end as on FAT12 and
  FAT16.
- A chain of lost clusters that goes from one window to another becomes two
  `.CHK` files.
- The free space in the FSInfo is compared with the one counted, and corrected.

## Other programs

| Program | On FAT32 |
|---|---|
| `CONCLUS`, `UNDEL`, `XCOPY`, `XDIR` | They use clusters of 32 bits. `XDIR` shows the free space in K from 4 GB on. |
| `@DISKFREE`, `@DISKTOTAL`, `@DISKUSED` | Exact above 4 GB, also in bytes |
| `VSFT` | Refuses: the cluster count needs no correction |
| `FIXDISK` | Refuses: it is for floppies and images |

## Largest volume

Sectors go from 24 to 32 bits, so the limit is that of the partition table:
2 TB. The high byte is in the buffer descriptor, in place of the distance
between the copies of the FAT, which is now read from the unit descriptor. The drivers already take sectors of 32 bits.

## Speed

The cost on FAT12 and FAT16 volumes, measured on fMSX with an SD card, before
and after FAT32:

| Operation | Difference |
|---|---|
| Following the chain of a large file (FAT16) | +1.5 % |
| Reading 4 MB in blocks of 16 KB | FAT12 +2 %, FAT16 -0.5 % |
| Reading in blocks of 512 bytes | +1.3 % |
| Reading in blocks of 50 bytes | +3 % |
| Opening a file that does not exist | +1.5 % |

On a card of 8 GB made by `FDISK` (262 thousand clusters of 32 KB, a FAT of 2048
sectors), with the system installed, measured on fMSX:

| Operation | Time |
|---|---|
| `DIR` of the root, with 9 files | 1.3 s |
| The first `DIR` or `FREE` if the FSInfo does not give the free space | 32 s more |
| `CHKDSK`, with 35 files | 47 s |

The last two grow with the size of the FAT: on a card of 64 GB it is eight times
larger, and on a volume of 2 TB, 256 times: `CHKDSK` would take hours. Volumes
up to 64 GB were made and checked; from there to 2 TB only the calculations of
`FDISK` were. `FDISK`, `INSTALL` and `FORMAT` leave the FSInfo right, so the count is
rare.

## Compatibility

The rule: **a program that does not know FAT32 gets an error or a limited
value, and never a truncated cluster.**

| Function | On FAT32 |
|---|---|
| `_ALLOC` | Total and free clusters limited to `FFFEh`, or to the reduced values with `RALLOC` on. The FAT sector is the real one. |
| `_DSPACE` | Exact: it already returns 32 bits |
| `_DPARM` | Root entries, sectors per FAT and first root sector are 0. First data sector and maximum cluster are `FFFFh` if they do not fit. Total sectors (+24, 32 bits) is exact. The type (+28) is 2. |
| `_GETCLUS` | Error `.NDOS`, as today. With bit 7 of the drive number set, the program says that it knows FAT32: +12 and +13 of its buffer hold the high word of the cluster going in, and that of the entry coming out; +14 and +15, the high word of the FAT sector. Bit 5 of the flags means FAT32. |
| FIB, bytes 19 and 20 | The first cluster if it fits, or `FFFFh`. The kernel uses bytes 56 to 59. |
| `_RDABS`, `_WRABS` | Only the first 65536 sectors, as on FAT16. `_RDDRV` and `_WRDRV` reach them all. |
