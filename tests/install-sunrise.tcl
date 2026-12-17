# INSTALL.COM with the Sunrise IDE in openMSX (make test): the install
# floppy loads SUNRISE.DRV (C: is the empty disk) and INSTALL C: /Y puts the
# system on it; with the floppy out, after a reset the boot firmware starts
# the system from the disk.  Paths are relative to the directory make runs
# in.
set renderer none
set throttle off
set save_settings_on_exit off
source tests/openmsx/steps.tcl
hda build/tests/install-sunrise-hd.img
diska build/tests/install-sunrise.dsk
reset
run_steps 900 {
	{"to install" "" }
	{">" "cls\rinstall c: /y\r"}
	{"starts the system" "<diska>"}
	{"starts the system" "<reset>"}
	{"Starting MSX-DOS" ""}
	{"C:" "cls\rdir/w\r"}
	{">" "type autoexec.bat\r" 2}
	{">" "<dump build/tests/install-sunrise.scr>" 3}
}
