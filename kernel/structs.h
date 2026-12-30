/* The structures of the kernel as C types, for the code in C. The
 * layout is the one of kvar.h, which the code in __asm uses: every
 * offset and every size is checked against it here, so the two cannot
 * drift apart. Multi-byte fields are little-endian, as the Z80 stores
 * them; a field of 3 bytes or of a size with no C type is an array. */
#ifndef KERNEL_STRUCTS_H
#define KERNEL_STRUCTS_H

#include <stddef.h>
#include "kvar.h"

/* unit descriptor */
struct unit {
	unsigned char	slot;	/* Slot address of appropriate disk driver */
	unsigned char	device_number;	/* Device number (for msxdos drivers) */
	unsigned short	dpb_address;	/* Address of MSX DPB in system RAM */
	unsigned char	flags;	/* Various flags for the unit: */
	unsigned char	dflags;	/* More flags for the unit: */
	unsigned char	ram_segment;	/* Segment number for RAM based drivers, FFh for ROM based drivers */
	unsigned char	physical_unit;	/* Physical unit number. */
	unsigned char	time;	/* Down counter decremented every interrupt */
	unsigned char	cluster_mask;	/* Cluster mask */
	unsigned char	cluster_shift;	/* Cluster shift */
	unsigned short	reserved_sectors;	/* Reserved sectors */
	unsigned char	number_of_fats;	/* Number of FAT's */
	unsigned char	odd_dir_entries;	/* Odd directory entries (0...0Fh) */
	unsigned char	whole_dir_sectors;	/* Whole directory sectors */
	unsigned char	sectors_per_fat;	/* Sectors per FAT */
	unsigned short	first_root_dir_sector;	/* First root directory sector */
	unsigned short	first_data_sector;	/* First data sector */
	unsigned short	cluster_count;	/* Total number of clusters */
	unsigned char	dirty_disk_flag;	/* Dirty disk flag */
	unsigned long	volume_id;	/* Current volume ID */
	unsigned char	media_desc_byte;	/* Media descriptor byte */
	unsigned short	current_dir_first_cluster;	/* First cluster of current directory */
	unsigned char	current_dir_path[64];	/* Current directory path */
	unsigned short	reduced_cluster_count;	/* Reduced total number of clusters */
	unsigned long	first_device_sector;	/* First device sector (only for block devices on msxdos drivers) */
	unsigned short	chksum;
	unsigned char	relative_unit_number;	/* Relative unit number for unit handler */
	unsigned short	allocation_cluster;	/* Next cluster to check for allocation -1 */
	unsigned char	mount_flags;	/* Flags. Bit 0: read-only mount */
	unsigned char	mount_drive;	/* Drive where the mounted file is */
	unsigned short	mount_max_sector;	/* Maximum sector number */
	unsigned short	mount_start_cluster;	/* Start cluster (used to check if file is already mounted) */
	unsigned char	mount_first_drive_sector[3];	/* Start sector relative to the drive where the mounted file is */
	unsigned char	mount_filename[13];	/* File name */
};
_Static_assert(offsetof(struct unit, slot) == UD_SLOT, "UD_SLOT");
_Static_assert(offsetof(struct unit, device_number) == UD_DEVICE_NUMBER, "UD_DEVICE_NUMBER");
_Static_assert(offsetof(struct unit, dpb_address) == UD_DPB_ADDRESS, "UD_DPB_ADDRESS");
_Static_assert(offsetof(struct unit, flags) == UD_FLAGS, "UD_FLAGS");
_Static_assert(offsetof(struct unit, dflags) == UD_DFLAGS, "UD_DFLAGS");
_Static_assert(offsetof(struct unit, ram_segment) == UD_RAM_SEGMENT, "UD_RAM_SEGMENT");
_Static_assert(offsetof(struct unit, physical_unit) == UD_PHYSICAL_UNIT, "UD_PHYSICAL_UNIT");
_Static_assert(offsetof(struct unit, time) == UD_TIME, "UD_TIME");
_Static_assert(offsetof(struct unit, cluster_mask) == UD_CLUSTER_MASK, "UD_CLUSTER_MASK");
_Static_assert(offsetof(struct unit, cluster_shift) == UD_CLUSTER_SHIFT, "UD_CLUSTER_SHIFT");
_Static_assert(offsetof(struct unit, reserved_sectors) == UD_RESERVED_SECTORS, "UD_RESERVED_SECTORS");
_Static_assert(offsetof(struct unit, number_of_fats) == UD_NUMBER_OF_FATS, "UD_NUMBER_OF_FATS");
_Static_assert(offsetof(struct unit, odd_dir_entries) == UD_ODD_DIR_ENTRIES, "UD_ODD_DIR_ENTRIES");
_Static_assert(offsetof(struct unit, whole_dir_sectors) == UD_WHOLE_DIR_SECTORS, "UD_WHOLE_DIR_SECTORS");
_Static_assert(offsetof(struct unit, sectors_per_fat) == UD_SECTORS_PER_FAT, "UD_SECTORS_PER_FAT");
_Static_assert(offsetof(struct unit, first_root_dir_sector) == UD_FIRST_ROOT_DIR_SECTOR, "UD_FIRST_ROOT_DIR_SECTOR");
_Static_assert(offsetof(struct unit, first_data_sector) == UD_FIRST_DATA_SECTOR, "UD_FIRST_DATA_SECTOR");
_Static_assert(offsetof(struct unit, cluster_count) == UD_CLUSTER_COUNT, "UD_CLUSTER_COUNT");
_Static_assert(offsetof(struct unit, dirty_disk_flag) == UD_DIRTY_DISK_FLAG, "UD_DIRTY_DISK_FLAG");
_Static_assert(offsetof(struct unit, volume_id) == UD_VOLUME_ID, "UD_VOLUME_ID");
_Static_assert(offsetof(struct unit, media_desc_byte) == UD_MEDIA_DESC_BYTE, "UD_MEDIA_DESC_BYTE");
_Static_assert(offsetof(struct unit, current_dir_first_cluster) == UD_CURRENT_DIR_FIRST_CLUSTER, "UD_CURRENT_DIR_FIRST_CLUSTER");
_Static_assert(offsetof(struct unit, current_dir_path) == UD_CURRENT_DIR_PATH, "UD_CURRENT_DIR_PATH");
_Static_assert(offsetof(struct unit, reduced_cluster_count) == UD_REDUCED_CLUSTER_COUNT, "UD_REDUCED_CLUSTER_COUNT");
_Static_assert(offsetof(struct unit, first_device_sector) == UD_FIRST_DEVICE_SECTOR, "UD_FIRST_DEVICE_SECTOR");
_Static_assert(offsetof(struct unit, chksum) == UD_CHKSUM, "UD_CHKSUM");
_Static_assert(offsetof(struct unit, relative_unit_number) == UD_RELATIVE_UNIT_NUMBER, "UD_RELATIVE_UNIT_NUMBER");
_Static_assert(offsetof(struct unit, allocation_cluster) == UD_ALLOCATION_CLUSTER, "UD_ALLOCATION_CLUSTER");
_Static_assert(UD_MOUNT_CLUSTER_HI == UD_FIRST_DEVICE_SECTOR && UD_MOUNT_SECTOR_HI == UD_FIRST_DEVICE_SECTOR + 2, "UD_MOUNT_CLUSTER_HI");
_Static_assert(offsetof(struct unit, mount_flags) == UD_MOUNT_FLAGS, "UD_MOUNT_FLAGS");
_Static_assert(offsetof(struct unit, mount_drive) == UD_MOUNT_DRIVE, "UD_MOUNT_DRIVE");
_Static_assert(offsetof(struct unit, mount_max_sector) == UD_MOUNT_MAX_SECTOR, "UD_MOUNT_MAX_SECTOR");
_Static_assert(offsetof(struct unit, mount_start_cluster) == UD_MOUNT_START_CLUSTER, "UD_MOUNT_START_CLUSTER");
_Static_assert(offsetof(struct unit, mount_first_drive_sector) == UD_MOUNT_FIRST_DRIVE_SECTOR, "UD_MOUNT_FIRST_DRIVE_SECTOR");
_Static_assert(offsetof(struct unit, mount_filename) == UD_MOUNT_FILENAME, "UD_MOUNT_FILENAME");
_Static_assert(sizeof(struct unit) == UD_SIZE, "UD_SIZE");

/* the last 22 bytes of the unit descriptor of a FAT32 volume */
struct unit32 {
	unsigned char	common[106];	/* As in struct unit */
	unsigned long	sectors_per_fat;	/* Sectors per FAT */
	unsigned short	data_hi;	/* first_data_sector, high word */
	unsigned short	count_hi;	/* cluster_count, high word */
	unsigned long	root;	/* First cluster of the root directory */
	unsigned short	cdir_hi;	/* current_dir_first_cluster, high word */
	unsigned short	alloc_hi;	/* allocation_cluster, high word */
	unsigned short	fsinfo;	/* Sector of the FSInfo */
	unsigned long	free;	/* Number of free clusters */
};
_Static_assert(offsetof(struct unit32, sectors_per_fat) == UD32_SECTORS_PER_FAT, "UD32_SECTORS_PER_FAT");
_Static_assert(offsetof(struct unit32, data_hi) == UD32_DATA_HI, "UD32_DATA_HI");
_Static_assert(offsetof(struct unit32, count_hi) == UD32_COUNT_HI, "UD32_COUNT_HI");
_Static_assert(offsetof(struct unit32, root) == UD32_ROOT, "UD32_ROOT");
_Static_assert(offsetof(struct unit32, cdir_hi) == UD32_CDIR_HI, "UD32_CDIR_HI");
_Static_assert(offsetof(struct unit32, alloc_hi) == UD32_ALLOC_HI, "UD32_ALLOC_HI");
_Static_assert(offsetof(struct unit32, fsinfo) == UD32_FSINFO, "UD32_FSINFO");
_Static_assert(offsetof(struct unit32, free) == UD32_FREE, "UD32_FREE");
_Static_assert(sizeof(struct unit32) == UD_SIZE, "UD_SIZE of unit32");

/* device descriptor */
struct device {
	unsigned short	next_desc_address;	/* Pointer to next device descriptor */
	unsigned char	device_handler_address[8];	/* Pointer to device handler */
	unsigned char	mode;	/* Device flags. copied to FAB_MODE when a */
	unsigned char	device_name[32];	/* Device name as a directory entry */
};
_Static_assert(offsetof(struct device, next_desc_address) == DD_NEXT_DESC_ADDRESS - (-2), "DD_NEXT_DESC_ADDRESS");
_Static_assert(offsetof(struct device, device_handler_address) == DD_DEVICE_HANDLER_ADDRESS - (-2), "DD_DEVICE_HANDLER_ADDRESS");
_Static_assert(offsetof(struct device, mode) == DD_MODE - (-2), "DD_MODE");
_Static_assert(offsetof(struct device, device_name) == DD_DEVICE_NAME - (-2), "DD_DEVICE_NAME");
_Static_assert(sizeof(struct device) == DD_DESC_SIZE, "DD_DESC_SIZE");

/* sector buffer descriptor */
struct buffer {
	unsigned short	next_desc_address;	/* 16 bit pointer to next buffer descriptor */
	unsigned char	physical_unit_number;	/* Physical unit number of contents */
	unsigned char	flags;	/* Flags, only valid if BD_PHYSICAL_UNIT_NUMBER<>0. */
	unsigned short	sector_number;	/* Absolute sector number of contents (bit0-15) */
	unsigned char	number_of_copies;	/* Number of disk copies */
	unsigned char	sector_high;	/* Absolute sector number of contents (bit24-31) */
	unsigned char	ex_sector_number;	/* Absolute sector number of contents (bit16-22) : compatible "DSKEX" in FAT16PATCH */
	unsigned short	unit_descriptor_address;	/* Address of owning unit descriptor */
	unsigned char	data[512];	/* Space for one sectors worth of data */
};
_Static_assert(offsetof(struct buffer, next_desc_address) == BD_NEXT_DESC_ADDRESS, "BD_NEXT_DESC_ADDRESS");
_Static_assert(offsetof(struct buffer, physical_unit_number) == BD_PHYSICAL_UNIT_NUMBER, "BD_PHYSICAL_UNIT_NUMBER");
_Static_assert(offsetof(struct buffer, flags) == BD_FLAGS, "BD_FLAGS");
_Static_assert(offsetof(struct buffer, sector_number) == BD_SECTOR_NUMBER, "BD_SECTOR_NUMBER");
_Static_assert(offsetof(struct buffer, number_of_copies) == BD_NUMBER_OF_COPIES, "BD_NUMBER_OF_COPIES");
_Static_assert(offsetof(struct buffer, sector_high) == BD_SECTOR_HIGH, "BD_SECTOR_HIGH");
_Static_assert(offsetof(struct buffer, ex_sector_number) == BD_EX_SECTOR_NUMBER, "BD_EX_SECTOR_NUMBER");
_Static_assert(offsetof(struct buffer, unit_descriptor_address) == BD_UNIT_DESCRIPTOR_ADDRESS, "BD_UNIT_DESCRIPTOR_ADDRESS");
_Static_assert(offsetof(struct buffer, data) == BD_DATA, "BD_DATA");
_Static_assert(sizeof(struct buffer) == BD_DESC_SIZE, "BD_DESC_SIZE");

/* fileinfo block */
struct fib {
	unsigned char	id_byte;	/* Always 0FFh - differentiates ASCIIZ string */
	unsigned char	filename[13];	/* ASCIIZ filename string */
	unsigned char	attributes;	/* Attributes byte */
	unsigned short	modified_time;	/* Last modified time */
	unsigned short	modified_date;	/* Last modified date */
	unsigned short	start_cluster;	/* Start cluster number */
	unsigned long	file_size;	/* File size */
	unsigned char	drive_number;	/* Logical drive number (never zero) */
	unsigned long	volume_id;	/* Volume id. (or device descriptor & jump */
	unsigned char	mode;	/* Device flag (bit-7) */
	unsigned char	search_attributes;	/* Search attributes */
	unsigned char	expanded_search_pattern[11];	/* Expanded pattern matching filename */
	unsigned char	directory_variables[13];	/* Storage for directory variables (size = DE_FSTV-DE_LSTV = 13) : compatible "SDIR_1", "SDIR_2", "SDIR_3" in FAT16PATCH */
	unsigned long	cluster32;	/* Start cluster number, 32 bits */
	unsigned short	de_start_hi;	/* High words of two of the directory variables */
	unsigned short	de_cluster_hi;
};
_Static_assert(offsetof(struct fib, id_byte) == FIB_ID_BYTE, "FIB_ID_BYTE");
_Static_assert(offsetof(struct fib, filename) == FIB_FILENAME, "FIB_FILENAME");
_Static_assert(offsetof(struct fib, attributes) == FIB_ATTRIBUTES, "FIB_ATTRIBUTES");
_Static_assert(offsetof(struct fib, modified_time) == FIB_MODIFIED_TIME, "FIB_MODIFIED_TIME");
_Static_assert(offsetof(struct fib, modified_date) == FIB_MODIFIED_DATE, "FIB_MODIFIED_DATE");
_Static_assert(offsetof(struct fib, start_cluster) == FIB_START_CLUSTER, "FIB_START_CLUSTER");
_Static_assert(offsetof(struct fib, file_size) == FIB_FILE_SIZE, "FIB_FILE_SIZE");
_Static_assert(offsetof(struct fib, drive_number) == FIB_DRIVE_NUMBER, "FIB_DRIVE_NUMBER");
_Static_assert(offsetof(struct fib, volume_id) == FIB_VOLUME_ID, "FIB_VOLUME_ID");
_Static_assert(offsetof(struct fib, mode) == FIB_MODE, "FIB_MODE");
_Static_assert(offsetof(struct fib, search_attributes) == FIB_SEARCH_ATTRIBUTES, "FIB_SEARCH_ATTRIBUTES");
_Static_assert(offsetof(struct fib, expanded_search_pattern) == FIB_EXPANDED_SEARCH_PATTERN, "FIB_EXPANDED_SEARCH_PATTERN");
_Static_assert(offsetof(struct fib, directory_variables) == FIB_DIRECTORY_VARIABLES, "FIB_DIRECTORY_VARIABLES");
_Static_assert(offsetof(struct fib, cluster32) == FIB_CLUSTER32, "FIB_CLUSTER32");
_Static_assert(offsetof(struct fib, de_start_hi) == FIB_DE_START_HI, "FIB_DE_START_HI");
_Static_assert(offsetof(struct fib, de_cluster_hi) == FIB_DE_CLUSTER_HI, "FIB_DE_CLUSTER_HI");
_Static_assert(sizeof(struct fib) == FIB_DESC_SIZE, "FIB_DESC_SIZE");

/* file access block */
struct fab {
	unsigned short	next_address;	/* Link into chain */
	unsigned char	reference_count;	/* Reference count */
	unsigned char	id_byte;	/* Always 0FFh - differentiates ASCIIZ string */
	unsigned char	filename[13];	/* ASCIIZ filename string */
	unsigned char	attributes;	/* Attributes byte */
	unsigned short	modified_time;	/* Last modified time */
	unsigned short	modified_date;	/* Last modified date */
	unsigned short	start_cluster;	/* Start cluster number */
	unsigned long	file_size;	/* File size */
	unsigned char	drive_number;	/* Logical drive number (never zero) */
	unsigned long	volume_id;	/* Volume id. (or device descriptor address) */
	unsigned char	mode;	/* File handle mode flags: */
	unsigned char	search_attributes;	/* Search attributes */
	unsigned short	end_of_fib;	/* End of FIB compatability */
	unsigned short	directory_sector;	/* Directory sector          > comparing in */
	unsigned char	ex_directory_sector;	/* Directory sector (bit16-22) */
	unsigned char	entries_per_sector;	/* Entries number in sector / "FAB_SCAN". */
	unsigned short	first_dir_cluster;	/* First directory cluster (-ve => root) */
	unsigned short	first_physical_cluster;	/* First physical cluster */
	unsigned short	last_accessed_physical_cluster;	/* Last accessed physical cluster */
	unsigned short	last_accessed_logical_cluster;	/* Last accessed logical cluster */
	unsigned long	file_pointer;	/* File pointer */
	unsigned char	access_mode;	/* Access mode flags: */
	unsigned char	temp_paging_mode;	/* Temporary paging mode */
	unsigned short	first_dir_hi;	/* The high words of the clusters, for FAT32 */
	unsigned short	last_phys_hi;
	unsigned short	first_phys_lo;	/* first_physical_cluster at the time of opening */
	unsigned short	first_phys_hi;
	unsigned short	last_log_hi;
	unsigned char	dir_sector_hi;	/* directory_sector (bit24-31) */
};
_Static_assert(offsetof(struct fab, end_of_fib) == FAB_UNIT_DESCRIPTOR_ADDRESS - (-3), "FAB_UNIT_DESCRIPTOR_ADDRESS");
_Static_assert(offsetof(struct fab, next_address) == FAB_NEXT_ADDRESS - (-3), "FAB_NEXT_ADDRESS");
_Static_assert(offsetof(struct fab, reference_count) == FAB_REFERENCE_COUNT - (-3), "FAB_REFERENCE_COUNT");
_Static_assert(offsetof(struct fab, id_byte) == FAB_ID_BYTE - (-3), "FAB_ID_BYTE");
_Static_assert(offsetof(struct fab, filename) == FAB_FILENAME - (-3), "FAB_FILENAME");
_Static_assert(offsetof(struct fab, attributes) == FAB_ATTRIBUTES - (-3), "FAB_ATTRIBUTES");
_Static_assert(offsetof(struct fab, modified_time) == FAB_MODIFIED_TIME - (-3), "FAB_MODIFIED_TIME");
_Static_assert(offsetof(struct fab, modified_date) == FAB_MODIFIED_DATE - (-3), "FAB_MODIFIED_DATE");
_Static_assert(offsetof(struct fab, start_cluster) == FAB_START_CLUSTER - (-3), "FAB_START_CLUSTER");
_Static_assert(offsetof(struct fab, file_size) == FAB_FILE_SIZE - (-3), "FAB_FILE_SIZE");
_Static_assert(offsetof(struct fab, drive_number) == FAB_DRIVE_NUMBER - (-3), "FAB_DRIVE_NUMBER");
_Static_assert(offsetof(struct fab, volume_id) == FAB_VOLUME_ID - (-3), "FAB_VOLUME_ID");
_Static_assert(offsetof(struct fab, mode) == FAB_MODE - (-3), "FAB_MODE");
_Static_assert(offsetof(struct fab, search_attributes) == FAB_SEARCH_ATTRIBUTES - (-3), "FAB_SEARCH_ATTRIBUTES");
_Static_assert(offsetof(struct fab, end_of_fib) == FAB_END_OF_FIB - (-3), "FAB_END_OF_FIB");
_Static_assert(offsetof(struct fab, directory_sector) == FAB_DIRECTORY_SECTOR - (-3), "FAB_DIRECTORY_SECTOR");
_Static_assert(offsetof(struct fab, ex_directory_sector) == FAB_EX_DIRECTORY_SECTOR - (-3), "FAB_EX_DIRECTORY_SECTOR");
_Static_assert(offsetof(struct fab, entries_per_sector) == FAB_ENTRIES_PER_SECTOR - (-3), "FAB_ENTRIES_PER_SECTOR");
_Static_assert(offsetof(struct fab, first_dir_cluster) == FAB_FIRST_DIR_CLUSTER - (-3), "FAB_FIRST_DIR_CLUSTER");
_Static_assert(offsetof(struct fab, first_physical_cluster) == FAB_FIRST_PHYSICAL_CLUSTER - (-3), "FAB_FIRST_PHYSICAL_CLUSTER");
_Static_assert(offsetof(struct fab, last_accessed_physical_cluster) == FAB_LAST_ACCESSED_PHYSICAL_CLUSTER - (-3), "FAB_LAST_ACCESSED_PHYSICAL_CLUSTER");
_Static_assert(offsetof(struct fab, last_accessed_logical_cluster) == FAB_LAST_ACCESSED_LOGICAL_CLUSTER - (-3), "FAB_LAST_ACCESSED_LOGICAL_CLUSTER");
_Static_assert(offsetof(struct fab, file_pointer) == FAB_FILE_POINTER - (-3), "FAB_FILE_POINTER");
_Static_assert(offsetof(struct fab, access_mode) == FAB_ACCESS_MODE - (-3), "FAB_ACCESS_MODE");
_Static_assert(offsetof(struct fab, temp_paging_mode) == FAB_TEMP_PAGING_MODE - (-3), "FAB_TEMP_PAGING_MODE");
_Static_assert(offsetof(struct fab, first_dir_hi) == FAB_FIRST_DIR_HI - (-3), "FAB_FIRST_DIR_HI");
_Static_assert(offsetof(struct fab, last_phys_hi) == FAB_LAST_PHYS_HI - (-3), "FAB_LAST_PHYS_HI");
_Static_assert(offsetof(struct fab, first_phys_lo) == FIB_CLUSTER32 - (-3), "FIB_CLUSTER32 of the FAB");
_Static_assert(offsetof(struct fab, first_phys_hi) == FAB_FIRST_PHYS_HI - (-3), "FAB_FIRST_PHYS_HI");
_Static_assert(offsetof(struct fab, last_log_hi) == FAB_LAST_LOG_HI - (-3), "FAB_LAST_LOG_HI");
_Static_assert(offsetof(struct fab, dir_sector_hi) == FAB_DIR_SECTOR_HI - (-3), "FAB_DIR_SECTOR_HI");
_Static_assert(sizeof(struct fab) == FAB_DESC_SIZE, "FAB_DESC_SIZE");

/* CP/M file control block */
struct fcb {
	unsigned char	drive_number;	/* Drive number 0=>default */
	unsigned char	filename[8];	/* Filename */
	unsigned char	filename_extension[3];	/* Filename extension */
	unsigned char	extent_low;	/* Low byte of extent in sequential fns. */
	unsigned char	s1;	/* Byte S1 in CP/M */
	unsigned char	extent_high;	/* High byte of extent in sequential fns. */
	unsigned char	record_count;	/* Record count in CP/M compatible fns. */
	unsigned long	file_size;	/* File size (low byte first) */
	unsigned long	volume_id;	/* Volume id */
	unsigned short	first_dir_cluster;	/* First directory cluster */
	unsigned short	first_physical_cluster;	/* First physical cluster */
	unsigned short	last_accessed_physical_cluster;	/* Last accessed physical cluster */
	unsigned short	last_accessed_logical_cluster;	/* Last accessed logical cluster */
	unsigned char	current_record;	/* Current record (sequential fns.) */
	unsigned long	random_record;	/* Random record (random and block fns.) */
};
_Static_assert(offsetof(struct fcb, extent_high) == FCB_RECORD_SIZE, "FCB_RECORD_SIZE");
_Static_assert(offsetof(struct fcb, drive_number) == FCB_DRIVE_NUMBER, "FCB_DRIVE_NUMBER");
_Static_assert(offsetof(struct fcb, filename) == FCB_FILENAME, "FCB_FILENAME");
_Static_assert(offsetof(struct fcb, filename_extension) == FCB_FILENAME_EXTENSION, "FCB_FILENAME_EXTENSION");
_Static_assert(offsetof(struct fcb, extent_low) == FCB_EXTENT_LOW, "FCB_EXTENT_LOW");
_Static_assert(offsetof(struct fcb, s1) == FCB_S1, "FCB_S1");
_Static_assert(offsetof(struct fcb, extent_high) == FCB_EXTENT_HIGH, "FCB_EXTENT_HIGH");
_Static_assert(offsetof(struct fcb, record_count) == FCB_RECORD_COUNT, "FCB_RECORD_COUNT");
_Static_assert(offsetof(struct fcb, file_size) == FCB_FILE_SIZE, "FCB_FILE_SIZE");
_Static_assert(offsetof(struct fcb, volume_id) == FCB_VOLUME_ID, "FCB_VOLUME_ID");
_Static_assert(offsetof(struct fcb, first_dir_cluster) == FCB_FIRST_DIR_CLUSTER, "FCB_FIRST_DIR_CLUSTER");
_Static_assert(offsetof(struct fcb, first_physical_cluster) == FCB_FIRST_PHYSICAL_CLUSTER, "FCB_FIRST_PHYSICAL_CLUSTER");
_Static_assert(offsetof(struct fcb, last_accessed_physical_cluster) == FCB_LAST_ACCESSED_PHYSICAL_CLUSTER, "FCB_LAST_ACCESSED_PHYSICAL_CLUSTER");
_Static_assert(offsetof(struct fcb, last_accessed_logical_cluster) == FCB_LAST_ACCESSED_LOGICAL_CLUSTER, "FCB_LAST_ACCESSED_LOGICAL_CLUSTER");
_Static_assert(offsetof(struct fcb, current_record) == FCB_CURRENT_RECORD, "FCB_CURRENT_RECORD");
_Static_assert(offsetof(struct fcb, random_record) == FCB_RANDOM_RECORD, "FCB_RANDOM_RECORD");
_Static_assert(sizeof(struct fcb) == FCB_DESC_SIZE, "FCB_DESC_SIZE");

#endif
