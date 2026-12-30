# SUNRISE.DRV with a disk of 8300 MB in openMSX (make test): CALL FDISK
# makes two FAT16 partitions of 4 GB; after a reset C: is the first, and
# MAPDRV gives D: the second, which begins past 4 GB (sector 800002h); both
# get files.  Paths are relative to the directory make runs in.
set renderer none
set throttle off
set save_settings_on_exit off
source tests/openmsx/steps.tcl
hda build/tests/sunrise-big-hd.dsk
reset
run_steps 900 {
	{"A:" "basic\r"}
	{"Ok" "call fdisk\r"}
	{"device driver" "1"}
	{"Select the device" "1"}
	{"FAT32 partition" "t"}
	{"FAT12 partition" "t"}
	{"Add one 4096M" "a"}
	{"1 defined" "a"}
	{"2 defined" "w"}
	{"Are you sure" "y"}
	{"Press any key" " "}
	{"Select an option" "\033"}
	{"Select the device" "\033"}
	{"device driver" "\033"}
	{"Ok" "<reset>"}
	{"A:" "cls\r"}
	{"A:" "mapdrv d: 2 1 3-0:15\r"}
	{"A:" "cls\r" 2}
	{"A:" "copy command.com c:\r"}
	{"A:" "cls\r" 2}
	{"A:" "copy command.com d:\r"}
	{"A:" "cls\r" 2}
	{"A:" "copy config.sys d:\r"}
	{"A:" "cls\r" 2}
	{"A:" "dir/w c:\r"}
	{"A:" "dir/w d:\r" 2}
	{"A:" "type d:config.sys\r" 3}
	{"A:" "<dump build/tests/sunrise-big.scr>" 4}
}
