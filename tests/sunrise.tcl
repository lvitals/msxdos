# SUNRISE.DRV in openMSX (make test): the test MSX2+ (tests/openmsx), the
# Sunrise IDE with an empty flash, and a FAT16 hard disk without
# partitions.  The boot floppy's CONFIG.SYS loads the driver with DEVICE=;
# then drive C: is read and written.  Paths are relative to the directory
# make runs in.
set renderer none
set throttle off
set save_settings_on_exit off
hda build/tests/sunrise-hd.dsk
reset
after time 60 { type "dir c:\r" }
after time 70 { type "md c:sub\r" }
after time 80 { type "copy c:hello.txt c:sub\r" }
after time 90 { type "copy command.com c:sub\r" }
after time 105 { type "cls\r" }
after time 110 { type "dir c:sub\r" }
after time 115 { type "type c:sub\\hello.txt\r" }
after time 125 {
	set f [open "build/tests/sunrise.scr" w]
	puts -nonewline $f [get_screen]
	close $f
	exit
}
