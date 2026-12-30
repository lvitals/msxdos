# FAT32: design

How FAT32 will enter the kernel. **Nothing of this is in the kernel yet:**
today it refuses a FAT32 volume. What exists is `mkdsk -part32`, which makes
test images, and `dostool fatcheck`, which checks them.

Out of scope: long names (only the 8.3 name is seen), exFAT, the DOS 1
kernel, and sectors other than 512 bytes.

## Space

Free bytes in each bank of the kernel:

| Bank | Free | Use for FAT32 |
|---|---|---|
| 1 | 3847 | |
| 2 | 2913 | FAT, buffers, directories and files: only what runs on every access |
| 3 | 10899 | none: it holds FDISK, which is copied to page 2 |
| 4 | 3261 | free space count, `_GETCLUS`, FSInfo, MSX DPB |
| 6 | 3436 | reading the BPB (`NEW_UPB6`), `FORMAT` |

If bank 2 fills up, `CLEAN_DISK`/`DIRTY_DISK` and `Q_FAT_INIT` move to
bank 4 first, because they run rarely.

The structures below live in the data segment of the kernel, in the mapper,
so they take nothing from the TPA.

## Clusters of 32 bits

- **In registers,** a cluster stays in `DE` (or `BC`), and a new variable,
  `CLU_HI`, holds its high word, going in and coming out of `Q_FAT_LOOKUP`,
  `Q_CLU_TO_SEC`, `Q_FAT__SET`, `Q_AL_CLUSTERS` and `Q_FR_CHAIN`. On FAT12
  and FAT16 these routines do not look at it, so those paths only gain a
  test of the volume type.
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
descriptors take 128 bytes, instead of 106. The 22 bytes are:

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

## Largest volume

Sectors go from 24 to 32 bits, so the limit is that of the partition table:
2 TB. A buffer descriptor gains one byte, before its data. It takes no more
RAM, because 523 bytes were already rounded up to 524. The distance between
the copies of the FAT does not fit in its byte, and is read from the unit
descriptor. The drivers already take sectors of 32 bits.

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

Until the write phase is finished, writing to FAT32 fails with the
write-protected disk error.
