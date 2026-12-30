# FAT32

How FAT32 works in the kernel. It reads and writes. `FORMAT` does not make
FAT32 volumes yet, and `CHKDSK` does not check them yet. `mkdsk -part32` makes
test images, and `dostool fatcheck` checks them.

A FAT32 volume is refused in DOS 1 mode, in the drives of the old drivers,
which take sectors of 23 bits, and inside a mounted file. The mounted image
file itself can be on a FAT32 volume.

Out of scope: long names (only the 8.3 name is seen), exFAT, the DOS 1
kernel, and sectors other than 512 bytes.

## Space

Free bytes in each bank of the kernel before FAT32. With reading and writing
done, 52 are left in bank 2, 2239 in bank 4 and 3046 in bank 6:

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
  On 300 MB with one sector per cluster that
  takes more than a minute. After a write with `_WRDRV` or `_WRABS` the number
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
