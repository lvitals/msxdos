# The steps of an openMSX test, for the scripts that source this file.
#
#   run_steps limit steps
#
# Each step is {text keys ?count?}: wait until the screen shows text, count
# times at least (1 if not given), then type keys.  The MSX misses keys
# typed while a disk driver keeps the interrupts off, so a command is typed
# only when the one before has ended: the prompt shows once more.  The
# prompt itself may read the disk first (a DOS 1 disk ROM that no longer
# knows whether the disk was changed), so "cls\r" and the next command are
# two steps: the screen shows the prompt again only when it is done.  The keys "<reset>" reset the machine, and "<dump file>" writes the
# screen to file.  The screen is looked at every half second of emulated
# time, starting two seconds after the keys of the step before (so that a
# command can clear the text that it waits for, with cls).  openMSX exits
# after the last step, or after limit seconds of emulated time, with the
# step it waited for and the screen on the standard error.
proc run_steps {limit steps} {
	set ::steps $steps
	after time $limit {
		puts stderr "steps.tcl: timeout waiting for \"[lindex $::steps 0 0]\""
		catch {puts stderr [get_screen]}
		exit 1
	}
	after time 1 step_poll
}

proc step_poll {} {
	if {[llength $::steps] == 0} {
		exit
	}
	lassign [lindex $::steps 0] text keys count
	if {$count eq ""} {
		set count 1
	}
	if {[catch {get_screen} screen] || [occurrences $text $screen] < $count} {
		after time 0.5 step_poll
		return
	}
	set ::steps [lrange $::steps 1 end]
	if {$keys eq "<reset>"} {
		reset
	} elseif {$keys eq "<diska>"} {
		diska eject
	} elseif {[regexp {^<dump (.*)>$} $keys -> name]} {
		set f [open $name w]
		puts -nonewline $f $screen
		close $f
	} else {
		type $keys
	}
	after time 2 step_poll
}

# How many times text is in screen
proc occurrences {text screen} {
	set n 0
	set i [string first $text $screen]
	while {$i >= 0} {
		incr n
		set i [string first $text $screen [expr {$i + [string length $text]}]]
	}
	return $n
}
