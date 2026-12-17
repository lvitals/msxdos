# CALL FDISK with SUNRISE.DRV in openMSX (make test): from the BASIC of the
# kernel in RAM, FDISK makes one partition of the whole FAT16 disk of
# 32 MB (FAT12 up to 32 MB) and writes it; after a reset,
# DEVICE= gives drive C: to the device, and the kernel finds the partition
# on the first access; after the reset the commands go in steps (see
# tests/openmsx/steps.tcl).  Paths are relative to the directory make runs in.
set renderer none
set throttle off
set save_settings_on_exit off
source tests/openmsx/steps.tcl
hda build/tests/sunrise-fdisk-hd.dsk
reset
after time 50 { type "basic\r" }
after time 58 { type "call fdisk\r" }
after time 64 { type "1" }
after time 68 { type "1" }
after time 72 { type "a" }
after time 75 { type "w" }
after time 78 { type "y" }
after time 92 { type " " }
after time 94 { type "\033" }
after time 96 { type "\033" }
after time 98 { type "\033" }
after time 100 {
	reset
	run_steps 200 {
		{"A:" "cls\r"}
		{"A:" "copy config.sys c:\r"}
		{"A:" "md c:sub\r" 2}
		{"A:" "copy command.com c:sub\r" 3}
		{"A:" "cls\r" 4}
		{"A:" "dir/w c:\r"}
		{"A:" "dir/w c:sub\r" 2}
		{"A:" "type c:config.sys\r" 3}
		{"A:" "<dump build/tests/sunrise-fdisk.scr>" 4}
	}
}
