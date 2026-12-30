/*
 * Partition and FAT filesystem structures and constants.
 */

#ifndef __PARTIT_H
#define __PARTIT_H

#include "types.h"

#define MAX_PARTITIONS_TO_HANDLE 256
#define MIN_DEVICE_SIZE_IN_K 10
#define MIN_DEVICE_SIZE_FOR_PARTITIONS_IN_K 1024
#define MIN_REMAINING_SIZE_FOR_NEW_PARTITIONS_IN_K 100
#define MIN_PARTITION_SIZE_IN_K 100
#define MAX_DEVICE_SIZE_FOR_DIRECT_FORMAT_IN_K 32768
#define MAX_FAT16_PARTITION_SIZE_IN_M 4096
#define MAX_FAT16_PARTITION_SIZE_IN_K ((ulong)MAX_FAT16_PARTITION_SIZE_IN_M * (ulong)1024)
#define MAX_FAT12_PARTITION_SIZE_IN_K 32768
//At least 4085 clusters of one sector, with the FATs and the root
#define MIN_FAT16_PARTITION_SIZE_IN_K 2100
//At least 65525 clusters of one sector, with the FATs
#define MIN_FAT32_PARTITION_SIZE_IN_K 33300
#define MAX_FAT32_PARTITION_SIZE_IN_K ((ulong)0x7FFFFFFF)
#define MAX_SECTORS_PER_TRACK 63
//Each partition has 1 extra sector for MBR
#define EXTRA_PARTITION_SECTORS 1

#define PARTYPE_UNUSED 0
#define PARTYPE_FAT12 1
#define PARTYPE_FAT16_SMALL 4
#define PARTYPE_EXTENDED 5
#define PARTYPE_EXTENDED_LBA 15
#define PARTYPE_FAT16 6
#define PARTYPE_FAT16_LBA 0x0E
#define PARTYPE_FAT32 0x0B
#define PARTYPE_FAT32_LBA 0x0C

#define PSTATE_EXISTS 0
#define PSTATE_ADDED 1
#define PSTATE_DELETED 2

#define MAX_FAT12_CLUSTER_COUNT 4084
#define MAX_FAT16_CLUSTER_COUNT 65524
#define FAT12_ROOT_DIR_ENTRIES 112
#define FAT16_ROOT_DIR_ENTRIES 512
#define DIR_ENTRIES_PER_SECTOR (512 / 32)
#define MAX_FAT12_SECTORS_PER_FAT 12
#define MAX_FAT16_SECTORS_PER_FAT 256
#define FAT_COPIES 2
#define FAT32_RESERVED_SECTORS 32
#define FAT32_BACKUP_SECTOR 6

/*
 * On-disk FAT boot sector layout (sector 0 of a FAT partition).
 */
typedef struct {
	byte jumpInstruction[3];
	char oemNameString[8];
	uint sectorSize;
	byte sectorsPerCluster;
	uint reservedSectors;
	byte numberOfFats;
	uint rootDirectoryEntries;
	uint smallSectorCount;
	byte mediaId;
	uint sectorsPerFat;
	uint sectorsPerTrack;
	uint numberOfHeads;
	union {
		struct {
			ulong hiddenSectors;
			ulong bigSectorCount;
			byte physicalDriveNum;
			byte reserved;
			byte extendedBlockSignature;
			ulong serialNumber;
			char volumeLabelString[11];
			char fatTypeString[8];
		} standard;
		struct {
			uint hiddenSectors;
			byte z80JumpInstruction[2];
			char volIdString[6];
			byte dirtyDiskFlag;
			ulong serialNumber;
			char volumeLabelString[11];
			char fatTypeString[8];
			byte z80BootCode;
		} DOS220;
		struct {
			ulong hiddenSectors;
			ulong bigSectorCount;
			ulong sectorsPerFat;
			uint flags;
			uint version;
			ulong rootCluster;
			uint fsInfoSector;
			uint backupBootSector;
			byte reserved[12];
			byte physicalDriveNum;
			byte reserved2;
			byte extendedBlockSignature;
			ulong serialNumber;
			char volumeLabelString[11];
			char fatTypeString[8];
		} fat32;
	} params;
	byte emptySpace[512 - 2 - 28 - 62];	/* 62: the largest one, fat32 */
	uint mbrSignature;
} fatBootSector;

/*
 * On-disk MBR partition-table entry layout (16 bytes).
 *
 * Embedded inside masterBootRecord below.
 */
typedef struct {
	byte status;
	byte chsOfFirstSector[3];
	byte partitionType;
	byte chsOfLastSector[3];
	ulong firstAbsoluteSector;
	ulong sectorCount;
} partitionTableEntry;

/*
 * On-disk Master Boot Record layout (sector 0 of a partitioned device).
 *
 * Not returned by any DOS call; can be read or written via 
 * raw absolute-sector DOS access:
 *   _RDABS (2Fh) / _WRABS (30h) - via a logical drive letter
 *   _RDDRV (73h) / _WRDRV (74h) - via a driver slot/device/LUN
 *
 * For just *querying* an existing partition entry by index without
 * reading the MBR yourself, use _GPART (7Ah).
 */
typedef struct {
    byte jumpInstruction[3];
	char oemNameString[8];
	byte emptySpace[435];
	partitionTableEntry primaryPartitions[4];
	uint mbrSignature;
} masterBootRecord;


#endif   //__PARTIT_H