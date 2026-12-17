# The boot firmware of the Sunrise IDE in openMSX (make test): the disk is
# a copy of the disk image with the system; with no floppy in the drive the
# system starts from it (C:), with SUNRISE.DRV, which also gives the slave
# a drive.  Paths are relative to the directory make runs in.
set renderer none
set throttle off
set save_settings_on_exit off
source tests/openmsx/steps.tcl
hda build/tests/sunrise-boot-hd.img
reset
run_steps 300 {
	{"C:" "cls\rdrvinfo\r"}
	{">" "<dump build/tests/sunrise-boot.scr>" 2}
}
