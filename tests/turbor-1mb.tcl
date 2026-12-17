# A turbo R (Panasonic FS-A1ST, the stock openMSX machine) with a 1 MB
# external mapper (make test, when the FS-A1ST ROMs are found): two mappers,
# so the kernel keeps two mapper records.  XDIR comes back to the prompt,
# and MEMORY shows the external one with all its segments free.  Its list
# is longer than the screen: once the last part is shown, the prompt is the
# only one left.  Paths are relative to the directory make
# runs in.
set renderer none
set throttle off
set save_settings_on_exit off
source tests/openmsx/steps.tcl
run_steps 300 {
	{"A:" "cd tools\r"}
	{"TOOLS>" "xdir xdir.com\r"}
	{"TOOLS>" "cls\r" 2}
	{"TOOLS>" "memory\r"}
	{"swap memory" ""}
	{"TOOLS>" "<dump build/tests/turbor-1mb.scr>"}
}
