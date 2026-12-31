# msxdos - MSX-DOS in C99 for alefc. Only make and alefc: the work with
# files is done by dostool, written in C.
#
#   make         everything: tools, floppy and the kernel modules
#   make utils   the tools in build/bin (dostool, mkdsk)
#   make sys     build/io/IO.SYS and build/sys/MSXDOS.SYS
#   make tools   the .COM tools (build/tools)
#   make dsk     the floppy build/msxdos.dsk (boot sector, IO.SYS,
#                MSXDOS.SYS, COMMAND.COM and DISKFILES)
#   make hdimg   the hard disk image of WebMSX, build/webmsx-hd.dsk (it is
#                only written: no emulator starts)
#   make img     the disk image build/msxdos.img (MBR and one FAT16
#                partition of IMGSIZE MB with the system, the drivers and
#                DISKFILES), to write to an SD card or an IDE disk
#   make firmware  the boot firmware of the interfaces (build/firmware)
#   make install   the install floppy build/install.dsk: the system,
#                the drivers (CONFIG.SYS), INSTALL.COM and DISKFILES
#   make check   compiles every kernel module
#   make run     opens the floppy in fMSX or openMSX, whichever is
#                installed (EMU=fmsx or EMU=openmsx; MSX=msx1 or msx2 in
#                fMSX, OPENMSX_MACHINE and OPENMSX_EXT in openMSX)
#   make test    the tests, in fMSX (MSX1 and MSX2): test-core, test-openmsx
#                and test-hw (docs/en/testing.md)
#   make clean   deletes build/
#
#   ALEFC        the alefc in use (default: the alefc on the PATH)
#   DISKSIZE     720 (default) or 360
#   IMGSIZE      the size of the disk images in MB (default: 128)
#   SYSFILES     the system files of the floppy
#   DISKFILES    extra files on the floppy (mkdsk arguments)
#   FMSX         the fMSX executable (default: fmsx on the PATH)
#   OPENMSX      the openMSX executable, and OPENMSX_ROMS where the ROMs of
#                the FS-A1FX and the FS-A1ST are (default: ~/.openMSX's)

ALEFC    ?= alefc
BUILD     = build
BIN       = $(BUILD)/bin

DOSTOOL   = $(BIN)/dostool
# the bootstrap dostool: built in the root, the only directory that exists
# before anything can create another; it creates build/bin, copies itself
# there and deletes itself
DOSBOOT   = ./dostool.boot

DISKSIZE ?= 720
SYSFILES ?= $(BUILD)/io/IO.SYS $(BUILD)/sys/MSXDOS.SYS $(BUILD)/command/COMMAND.COM
DISKFILES ?= -d TOOLS $(TOOLCOMS) $(CTOOLCOMS) $(BIGCOMS) -d HELP $(HELPLIB)
# The help of the HELP command: one topic per file of help/, in a single
# compressed HELP.LIB (dostool helplib), in the HELP directory of the disks
HELPSRC   = $(wildcard help/*.txt)
HELPLIB   = $(BUILD)/help/HELP.LIB
# The disks with the TOOLS directory boot with an AUTOEXEC.BAT that puts it
# on the PATH: on the floppy, A:\TOOLS (the DOS 1 mode does not expand
# variables); on the disk image, the boot drive (%_BOOT%), which may be C:
# or another one on an SD card or an IDE disk
AUTOEXEC  = dsk/AUTOEXEC.BAT
IMGAUTOEXEC = img/AUTOEXEC.BAT

KB        = $(BUILD)/kernel
KERNEL    = $(KB)/msxdos.base
FMSX     ?= fmsx
# openMSX, for the tests of the disk interfaces that fMSX lacks (see the
# openMSX tests below)
OPENMSX  ?= openmsx
OPENMSX_ROMS ?= $(HOME)/.openMSX/share/systemroms
OMSX      = $(BUILD)/openmsx
OMSXROMS  = $(wildcard $(OPENMSX_ROMS)/fs-a1fx_*.rom)
OMSXRUN   = OPENMSX_HOME=$(OMSX) $(DOSTOOL) run 300 $(OPENMSX) -machine msxdos_msx2p
OMSXTESTS = $(if $(OMSXROMS),$(TB)/sunrise.ok $(TB)/sunrise-fdisk.ok $(TB)/sunrise-big.ok $(TB)/sunrise-boot.ok $(TB)/install-sunrise.ok)
# the turbo R (stock FS-A1ST machine of openMSX), when its ROMs are found
OMSXTRROMS = $(wildcard $(OPENMSX_ROMS)/fs-a1st_*.rom)
OMSXTRTESTS = $(if $(OMSXTRROMS),$(TB)/turbor-1mb.ok)
# the SD Mapper and the Sunrise IDE of fMSX exist only in the fork
# (github.com/lvitals/fMSX: -sdmapper, -sdcard; -sunrise, -sunriserom, -hd),
# the same one the other tests already need; FMSXSD= (empty) leaves these
# tests out of make test
FMSXSD   ?= $(FMSX)
FAT32WRNAMES = files fat1 dirs full huge shell mount undel
FAT32TLNAMES = format bad tools delall
SDMTESTS  = $(if $(FMSXSD),$(TB)/sdmapper.ok $(TB)/sdmapper-big.ok $(TB)/sdmapper-boot.ok $(TB)/sdmapper-msx1-cart.ok $(TB)/sdmapper-msx1-internal.ok $(TB)/sdmapperv2-boot.ok $(TB)/sdmapperv2-msx1-cart.ok $(TB)/sdmapperv2-msx1-internal.ok $(TB)/updater-v1.ok $(TB)/updater-v2.ok $(TB)/updater-info.ok $(TB)/floppy-sdmram.ok $(TB)/install-sdmapper.ok $(TB)/install-fdisk.ok $(TB)/install-sunrise-fmsx.ok $(TB)/chkdsk-lfn.ok $(TB)/big-file.ok $(TB)/fat32-read.ok $(TB)/fat32-big.ok $(TB)/fat32-far.ok $(FAT32WRNAMES:%=$(TB)/fat32-%.ok) $(FAT32TLNAMES:%=$(TB)/fat32-%.ok) $(TB)/fat32-install.ok)

# the kernel: Z80, with no startup code and no library
KFLAGS    = --target=z80-bare -nostartfiles -Ikernel -Iinclude
BANKS     = 0 1 2 3 4 5 6
KHDRS     = kernel/kernel.h kernel/const.h kernel/data.h kernel/kvar.h \
            kernel/version.h kernel/sdk.h include/kernel_install.h \
            kernel/memmodel.h kernel/kcore.h kernel/fdisk/fdisk_mem.h
HEADS     = $(BANKS:%=$(KB)/head%.o)
RTS       = $(BANKS:%=$(KB)/rt%.o)
CHGBNKS   = $(BANKS:%=$(KB)/chgbnk%.o)

# the modules of each bank, in the order they sit in it (the same list is
# in kernel.mem); drv goes into bank 0, at 7700h
B0MODS    = init dskbasic dosboot bdos ramdrv drv
B1MODS    = jump dosinit kinit1 hooks callhelp mapinit msg
B2MODS    = kinit char dev kbios misc seg path find dir handles del rw \
            files buf fat val err
B3MODS    = fdisk2
B4MODS    = jump env cpm partit time seg misc
B5MODS    =
B6MODS    = jump ghost format dskfmt upb lnedit bootmsg idrvauto pstor download
# banks 2 and 3 have no compiler routines: what they hold starts at 4100h
# (the code that runs in RAM, and the copy of the second part of FDISK);
# banks 3 and 5 hold FDISK, linked on its own (kernel/fdisk)
NORT      = 2 3
BANKOBJ   = $(KB)/head$(1).o $(if $(filter $(1),$(NORT)),,$(KB)/rt$(1).o) \
            $(B$(1)MODS:%=$(KB)/b$(1)_%.o)
KOBJS     = $(foreach b,$(BANKS),$(call BANKOBJ,$(b))) $(CHGBNKS) \
            $(KB)/b0_commoninit.o

.SECONDARY:

.PHONY: all utils dsk sys command tools drivers img hdimg firmware updater install check test run run-fmsx run-openmsx run-none clean

all: dsk drivers img hdimg firmware updater install check

# Tools for this computer
utils: $(DOSTOOL) $(BIN)/mkdsk

$(DOSTOOL): utils/dostool.c
	$(ALEFC) -o $(DOSBOOT) utils/dostool.c
	$(DOSBOOT) mkdir $(BIN)
	$(DOSBOOT) cp $(DOSBOOT) $@
	$@ rm $(DOSBOOT)

$(BIN)/mkdsk: utils/mkdsk.c $(DOSTOOL)
	$(ALEFC) -o $@ utils/mkdsk.c

# Boot sector, linked on its own at C000h
$(BUILD)/boot/bootsect.bin: boot/bootsect.c $(DOSTOOL)
	$(DOSTOOL) mkdir $(BUILD)/boot
	$(ALEFC) --target=z80-bare -nostartfiles -c -o $(BUILD)/boot/bootsect.o boot/bootsect.c
	$(ALEFC) --target=z80-bare -nostartfiles --org=0xC000 -Wl,-Map=$(BUILD)/boot/bootsect.map \
	    -o $@ $(BUILD)/boot/bootsect.o
	$(DOSTOOL) below $(BUILD)/boot/bootsect.map bs_first_end 0 0xC100 || { rm -f $@; exit 1; }

# The one of a FAT32 partition, which only the MBR starts
BOOT32    = $(BUILD)/boot/boot32.bin
$(BOOT32): boot/boot32.c $(DOSTOOL)
	$(DOSTOOL) mkdir $(BUILD)/boot
	$(ALEFC) --target=z80-bare -nostartfiles -c -o $(BUILD)/boot/boot32.o boot/boot32.c
	$(ALEFC) --target=z80-bare -nostartfiles --org=0xC000 -o $@ $(BUILD)/boot/boot32.o
	$(DOSTOOL) max 512 $@ || { rm -f $@; exit 1; }

# The code of the MBR of the disk images (SD, IDE), linked at C200h, where
# it moves itself before loading the boot sector of the partition at C000h;
# the build checks that it fits before the disk signature (440 bytes)
MBR       = $(BUILD)/boot/mbr.bin
$(MBR): boot/mbr.c $(DOSTOOL)
	$(DOSTOOL) mkdir $(BUILD)/boot
	$(ALEFC) --target=z80-bare -nostartfiles -c -o $(BUILD)/boot/mbr.o boot/mbr.c
	$(ALEFC) --target=z80-bare -nostartfiles --org=0xC200 -o $@ $(BUILD)/boot/mbr.o
	$(DOSTOOL) max 440 $@ || { rm -f $@; exit 1; }

# The three, as C arrays, for INSTALL.COM, which writes them on the disk
BOOTCODE  = $(BUILD)/boot/bootcode.h
$(BOOTCODE): $(MBR) $(BUILD)/boot/bootsect.bin $(BOOT32) $(DOSTOOL)
	$(DOSTOOL) cbytes mbr_code $(MBR) $(BUILD)/boot/mbr.h
	$(DOSTOOL) cbytes boot_code $(BUILD)/boot/bootsect.bin $(BUILD)/boot/bootsect.h
	$(DOSTOOL) cbytes boot32_code $(BOOT32) $(BUILD)/boot/boot32.h
	$(DOSTOOL) cat -o $@ $(BUILD)/boot/mbr.h $(BUILD)/boot/bootsect.h $(BUILD)/boot/boot32.h

# IO.SYS: the loader and the hardware layer, linked twice (the bytes that
# differ are the high bytes of addresses), and the messages. Each of the
# first two is a multiple of 256, so both copies start on a page.
SFLAGS    = --target=z80-bare -nostartfiles -Ikernel -Iinclude -DNO_J_MSG
SHDRS     = sys/sys.h kernel/const.h kernel/data.h kernel/sdk.h include/kernel_install.h
IODIR     = $(BUILD)/io
SYSDIR    = $(BUILD)/sys

sys: $(IODIR)/IO.SYS $(SYSDIR)/MSXDOS.SYS

$(IODIR)/reloc.o: sys/reloc.c $(SHDRS) $(DOSTOOL)
	$(DOSTOOL) mkdir $(IODIR)
	$(ALEFC) $(SFLAGS) -c -o $@ sys/reloc.c

$(IODIR)/overlay.o: sys/overlay.c $(SHDRS) kernel/kvar.h kernel/version.h $(DOSTOOL)
	$(DOSTOOL) mkdir $(IODIR)
	$(ALEFC) $(SFLAGS) -c -o $@ sys/overlay.c

# The DOS 1 kernel, for the machines where the full one does not fit: linked
# at two pages, for IO.SYS to move it to its place, and its size a limit: the
# 1300h bytes of its first part and 540h of the second (kernel/dos1/dos1.c)
D1MAX     = 6208

$(IODIR)/dos1.rel: kernel/dos1/dos1.c $(DOSTOOL)
	$(DOSTOOL) mkdir $(IODIR)
	$(ALEFC) $(SFLAGS) --org=0x8000 -Wl,-Map=$(IODIR)/dos1.map -o $(IODIR)/dos1.bin kernel/dos1/dos1.c
	$(ALEFC) $(SFLAGS) --org=0x8100 -o $(IODIR)/dos1b.bin kernel/dos1/dos1.c
	$(DOSTOOL) max $(D1MAX) $(IODIR)/dos1.bin
	$(DOSTOOL) relocs $(IODIR)/dos1.bin $(IODIR)/dos1b.bin $@

$(IODIR)/dos1.o: sys/dos1.c $(SHDRS) $(DOSTOOL)
	$(DOSTOOL) mkdir $(IODIR)
	$(ALEFC) $(SFLAGS) -c -o $@ sys/dos1.c

$(IODIR)/ref.o: sys/sys.c $(SHDRS) $(DOSTOOL)
	$(DOSTOOL) mkdir $(IODIR)
	$(ALEFC) $(SFLAGS) -DCOPY=REF -c -o $@ sys/sys.c

$(IODIR)/real.o: sys/sys.c $(SHDRS) $(DOSTOOL)
	$(DOSTOOL) mkdir $(IODIR)
	$(ALEFC) $(SFLAGS) -DCOPY=REAL -c -o $@ sys/sys.c

$(IODIR)/messages.o: sys/messages.c $(SHDRS) $(DOSTOOL)
	$(DOSTOOL) mkdir $(IODIR)
	$(ALEFC) $(SFLAGS) -c -o $@ sys/messages.c

$(IODIR)/IO.SYS: $(IODIR)/reloc.o $(IODIR)/overlay.o $(IODIR)/dos1.o $(IODIR)/ref.o $(IODIR)/real.o $(IODIR)/messages.o
	$(ALEFC) $(SFLAGS) --org=0x100 -o $@ $(IODIR)/reloc.o $(IODIR)/overlay.o $(IODIR)/dos1.o $(IODIR)/ref.o \
	    $(IODIR)/real.o $(IODIR)/messages.o

# The one kernel image: IO.SYS loads these banks from the disk and publishes
# the kernel in RAM in place of the disk ROM's (with a mapper of 128 KiB or
# more; on 64 KiB the disk stays in the DOS 1 mode).
# After the banks, the DOS 1 kernel, which IO.SYS reads from there.
$(SYSDIR)/MSXDOS.SYS: $(KERNEL) $(IODIR)/dos1.rel $(DOSTOOL)
	$(DOSTOOL) mkdir $(SYSDIR)
	$(DOSTOOL) cat -o $@ $(KERNEL) $(IODIR)/dos1.rel

# COMMAND.COM: the interpreter, a single unit (command.c includes the
# modules in the order they sit in the file), linked at 0100h. The
# variables come after the image, and ENVDATA, ENVNAME and the start of
# XBUF1, which the shell uses with its segment in page 2 (aliases, file
# searches), must be below 8000h: XBUF1 needs 66 bytes there (a path of 63
# characters, ".*" and the null).  Past that, the shell writes into the
# control words of its segment (with SHELLRAM, the boot hangs, or MEMORY
# shows swap memory in use).  The build checks it (dostool below), and that
# gives the maximum size of the code.
CB        = $(BUILD)/command
CFLAGS_C  = --target=z80-bare -nostartfiles -Icommand -Ikernel
CSRC      = $(wildcard command/*.c) command/command.h kernel/sdk.h
# the commands of the DOS 1 mode, in C (command/c), after the interpreter
C1FLAGS   = --target=z80-bare -nostartfiles -Iinclude/libc -Iinclude -Icommand/c
C1NAMES   = sh cmd1 cmd2 fs name bdos config
C1OBJS    = $(C1NAMES:%=$(CB)/c1_%.o) $(CB)/c1_libc.o
# The DOS 1 part is linked on its own at 0100h and appended to the file:
# START moves it down there on a DOS 1 kernel, and its warm start reads
# only it again.  The full interpreter keeps CONFIG.SYS (config2), which
# its variables overwrite once read.
D1COMMON  = $(CB)/c1_util.o $(CB)/c1_cmd0.o $(CB)/c1_fs.o $(CB)/c1_name.o $(CB)/c1_bdos.o $(CB)/c1_libc.o
D1OBJS    = $(CB)/c1_sh.o $(CB)/c1_cmd1.o $(CB)/c1_redir.o $(D1COMMON)
# the commands that are only read when typed (command/c/sh2.c)
D1BOBJS   = $(CB)/c1_sh2.o $(CB)/c1_cmd2.o $(CB)/c1_cmd3.o $(CB)/c1_cmd4.o $(CB)/c1_cmd5.o $(CB)/c1_hooks.o $(D1COMMON)
C2OBJS    = $(CB)/c1_config.o $(CB)/c1_bdos.o

command: $(CB)/COMMAND.COM

$(CB)/c1_libc.o: tools/clib/libc.c $(wildcard include/libc/*.h) $(DOSTOOL)
	$(DOSTOOL) mkdir $(CB)
	$(ALEFC) $(C1FLAGS) -c -o $@ $<

$(CB)/c1_cmd2.o: C1FLAGS += -I$(BUILD)/boot
$(CB)/c1_cmd2.o: $(BOOTCODE)
$(CB)/c1_%.o: command/c/%.c command/c/sh.h command/c/cmds.h include/dos1work.h kernel/version.h $(wildcard include/libc/*.h) $(DOSTOOL)
	$(DOSTOOL) mkdir $(CB)
	$(ALEFC) $(C1FLAGS) -c -o $@ $<

$(CB)/part-dos1.bin: $(D1OBJS) $(DOSTOOL)
	$(ALEFC) $(C1FLAGS) --org=0x100 -Wl,-Map=$(CB)/part-dos1.map -o $@ $(D1OBJS)

$(CB)/part-dos1b.bin: $(D1BOBJS) $(DOSTOOL)
	$(ALEFC) $(C1FLAGS) --org=0x100 -Wl,-Map=$(CB)/part-dos1b.map -o $@ $(D1BOBJS)

$(CB)/COMMAND.COM: $(CSRC) $(C1OBJS) $(CB)/part-dos1.bin $(CB)/part-dos1b.bin $(DOSTOOL)
	$(DOSTOOL) mkdir $(CB)
	$(ALEFC) $(CFLAGS_C) -c -o $(CB)/command.o command/command.c
	$(ALEFC) $(CFLAGS_C) --org=0x100 -Wl,-Map=$(CB)/command.map -o $(CB)/part-dos2.bin \
	    $(CB)/command.o $(C2OBJS)
	$(DOSTOOL) below $(CB)/command.map XBUF1 66 0x8000 || { rm -f $(CB)/part-dos2.bin; exit 1; }
	$(DOSTOOL) cat -o $@ $(CB)/part-dos2.bin $(CB)/part-dos1.bin $(CB)/part-dos1b.bin

# .COM tools: each one is a .c of tools/, linked at 0100h with the
# routines of tools/lib it calls
XB        = $(BUILD)/tools
XFLAGS    = --target=z80-bare -nostartfiles -Itools -Ikernel -Iinclude -DCOM_FILE
XHDRS     = tools/tools.h kernel/sdk.h tools/lib/dos2on1.h include/dos1work.h include/types.h
LIB_chkdsk = dos2on1 chkdsk32
LIB_conclus = dos2on1 dos2file
LIB_delall = dos2on1 dos2fmt chklet chk_msxdos extpar
LIB_devinfo = byte2asc chk_msxdos extpar getslot prpad ext8 extnum
LIB_drivers = chk_msxdos prpad prslot byte2asc
LIB_drvinfo = byte2asc chk_msxdos prpad prslot
LIB_fastout = chkonoff chk_msxdos extpar
LIB_fixdisk = dos2on1 dos2fmt
LIB_kmode = 
LIB_lock = chklet_noterm chkonoff chk_msxdos extpar
LIB_mapdrv = chklet chk_msxdos ext8 extpar getslot extnum
LIB_sysver = chk_msxdos extpar
LIB_ralloc = chklet_noterm chkonoff chk_msxdos extpar
LIB_undel = dos2on1 dos2path undel32
LIB_z80mode = chkonoff chk_msxdos extpar getslot ext8 extnum
TOOLNAMES = chkdsk conclus delall devinfo drivers drvinfo fastout fixdisk kmode lock mapdrv sysver ralloc undel z80mode
uc        = $(subst a,A,$(subst b,B,$(subst c,C,$(subst d,D,$(subst e,E,$(subst f,F,$(subst g,G,$(subst h,H,$(subst i,I,$(subst j,J,$(subst k,K,$(subst l,L,$(subst m,M,$(subst n,N,$(subst o,O,$(subst p,P,$(subst q,Q,$(subst r,R,$(subst s,S,$(subst t,T,$(subst u,U,$(subst v,V,$(subst w,W,$(subst x,X,$(subst y,Y,$(subst z,Z,$(1)))))))))))))))))))))))))))
TOOLCOMS  = $(foreach t,$(TOOLNAMES),$(XB)/$(call uc,$(t)).COM)

tools: $(TOOLCOMS)

$(XB)/lib_dos2fmt.o: XFLAGS += -I$(BUILD)/boot
$(XB)/lib_dos2fmt.o: $(BOOTCODE)
$(XB)/lib_dos2file.o: XFLAGS += -Icommand/c -Iinclude/libc
$(XB)/lib_dos2file.o: command/c/sh.h
# the FAT code of the DOS 1 mode of COMMAND.COM, for the tools on that kernel
D1FSOBJS  = $(CB)/c1_fs.o $(CB)/c1_name.o $(CB)/c1_bdos.o
D1FILEOBJS = $(XB)/lib_dos2on1.o $(XB)/lib_dos2file.o $(D1FSOBJS)
XOBJS_conclus = $(D1FSOBJS) $(CB)/c1_libc.o
$(XB)/lib_%.o: tools/lib/%.c $(XHDRS) $(DOSTOOL)
	$(DOSTOOL) mkdir $(XB)
	$(ALEFC) $(XFLAGS) -c -o $@ $<

$(XB)/%.o: tools/%.c $(XHDRS) $(DOSTOOL)
	$(DOSTOOL) mkdir $(XB)
	$(ALEFC) $(XFLAGS) -c -o $@ $<

define TOOLRULE
$(XB)/$(call uc,$(1)).COM: $(XB)/$(1).o $$(LIB_$(1):%=$(XB)/lib_%.o) $$(XOBJS_$(1))
	$$(ALEFC) $$(XFLAGS) --org=0x100 -o $$@ $(XB)/$(1).o $$(LIB_$(1):%=$(XB)/lib_%.o) $$(XOBJS_$(1))
endef
$(foreach t,$(TOOLNAMES),$(eval $(call TOOLRULE,$(t))))

# .COM tools in C: each one is a .c of tools/c, linked at 0100h with the
# startup (crt0, the first object) and the library of tools/clib
YB        = $(BUILD)/tools/c
YFLAGS    = --target=z80-bare -nostartfiles -Iinclude/libc -Iinclude
YHDRS     = $(wildcard include/*.h include/libc/*.h)
CTOOLNAMES = help fsize mkdsk eptcft vsft drvrop drvtest install edlin
CLIB      = asmcall printf libc strcmpi

# on DOS 1, HELP and XDIR read the disk with the DOS 1 mode code of COMMAND.COM
YFLAGS_help = -Icommand/c
COBJS_help = $(D1FSOBJS)
COBJS_fsize = $(D1FILEOBJS)
COBJS_mkdsk = $(D1FILEOBJS)
COBJS_edlin = $(D1FILEOBJS)
$(YB)/help.o: command/c/sh.h
CTOOLCOMS = $(foreach t,$(CTOOLNAMES),$(XB)/$(call uc,$(t)).COM)

tools: $(CTOOLCOMS)

$(YB)/lib_%.o: tools/clib/%.c $(YHDRS) $(DOSTOOL)
	$(DOSTOOL) mkdir $(YB)
	$(ALEFC) $(YFLAGS) -c -o $@ $<

$(YB)/%.o: tools/c/%.c $(YHDRS) $(DOSTOOL)
	$(DOSTOOL) mkdir $(YB)
	$(ALEFC) $(YFLAGS) $(YFLAGS_$*) -c -o $@ $<

# INSTALL.COM writes the code of the MBR and of the boot sector
YFLAGS_install = -I$(BUILD)/boot
$(YB)/install.o: $(BOOTCODE)

define CTOOLRULE
$(XB)/$(call uc,$(1)).COM: $(YB)/lib_crt0.o $(YB)/$(1).o $$(CLIB:%=$(YB)/lib_%.o) $$(CLIB_$(1):%=$(YB)/lib_%.o) $$(COBJS_$(1))
	$$(ALEFC) $$(YFLAGS) --org=0x100 -o $$@ $(YB)/lib_crt0.o $(YB)/$(1).o \
	    $$(CLIB:%=$(YB)/lib_%.o) $$(CLIB_$(1):%=$(YB)/lib_%.o) $$(COBJS_$(1))
endef
$(foreach t,$(CTOOLNAMES),$(eval $(call CTOOLRULE,$(t))))

# the three that start with the help text (TYPE shows it): the first
# object is the jump and the text (name_head), and their messages are apart
BIGNAMES  = diskcopy xcopy xdir
YFLAGS_xdir = -Icommand/c
BIGOBJS_xdir = $(D1FSOBJS)
BIGOBJS_diskcopy = $(XB)/lib_dos2on1.o
BIGOBJS_xcopy = $(D1FILEOBJS)
$(YB)/xdir.o: command/c/sh.h
BIGCOMS   = $(foreach t,$(BIGNAMES),$(XB)/$(call uc,$(t)).COM)

tools: $(BIGCOMS)

define BIGRULE
$(XB)/$(call uc,$(1)).COM: $(YB)/$(1)_head.o $(YB)/lib_crt0.o $(YB)/$(1).o $(YB)/$(1)_msgs.o $$(CLIB:%=$(YB)/lib_%.o) $$(BIGOBJS_$(1))
	$$(ALEFC) $$(YFLAGS) --org=0x100 -o $$@ $(YB)/$(1)_head.o $(YB)/lib_crt0.o $(YB)/$(1).o \
	    $(YB)/$(1)_msgs.o $$(CLIB:%=$(YB)/lib_%.o) $$(BIGOBJS_$(1))
endef
$(foreach t,$(BIGNAMES),$(eval $(call BIGRULE,$(t))))

# Floppy
dsk: $(BUILD)/msxdos.dsk

$(HELPLIB): $(HELPSRC) $(DOSTOOL)
	$(DOSTOOL) mkdir $(BUILD)/help
	$(DOSTOOL) helplib $@ $(HELPSRC)

$(BUILD)/msxdos.dsk: $(BIN)/mkdsk $(BUILD)/boot/bootsect.bin $(SYSFILES) $(BUILD)/drivers/NEXTOR.DRV $(TOOLCOMS) $(CTOOLCOMS) $(BIGCOMS) $(HELPLIB) $(AUTOEXEC)
	$(BIN)/mkdsk -o $@ -size $(DISKSIZE) -boot $(BUILD)/boot/bootsect.bin \
	    -label MSXDOS $(SYSFILES) $(BUILD)/drivers/NEXTOR.DRV $(AUTOEXEC) $(DISKFILES)

# Kernel: the seven banks in a single link, each one with its own header
# and bank switch. Inside a bank the objects keep the order of the command
# line: the headers come before any module.
$(KB)/head%.o: kernel/head.c $(KHDRS) $(DOSTOOL)
	$(DOSTOOL) mkdir $(KB)
	$(ALEFC) $(KFLAGS) -DBANK=$* -c -o $@ kernel/head.c

$(KB)/rt%.o: kernel/rt.c $(KHDRS) $(DOSTOOL)
	$(DOSTOOL) mkdir $(KB)
	$(ALEFC) $(KFLAGS) -DBANK=$* -c -o $@ kernel/rt.c

$(KB)/chgbnk%.o: kernel/chgbnk.c $(KHDRS) $(DOSTOOL)
	$(DOSTOOL) mkdir $(KB)
	$(ALEFC) $(KFLAGS) -c -o $@ kernel/chgbnk.c

# the modules: kernel/bankN/name.c is the object bN_name.o, compiled with
# BANK=N; drv, once for each bank it goes into
define BANKRULE
$(KB)/b$(1)_%.o: kernel/bank$(1)/%.c $$(KHDRS) $$(DOSTOOL)
	$$(DOSTOOL) mkdir $$(KB)
	$$(ALEFC) $$(KFLAGS) -DBANK=$(1) -c -o $$@ $$<

$(KB)/b$(1)_drv.o: kernel/drv.c $$(KHDRS) $$(DOSTOOL)
	$$(DOSTOOL) mkdir $$(KB)
	$$(ALEFC) $$(KFLAGS) -DBANK=$(1) -c -o $$@ kernel/drv.c
endef
$(foreach b,$(BANKS),$(eval $(call BANKRULE,$(b))))

# Banks 1, 4 and 6 reach the core (bank 2) only through kernel/kcore.h and
# kernel/memmodel.h (docs/en/internals/kernel.md): no other name of a global of bank 2
# may be left in them.
XREFSRC   = $(wildcard kernel/bank1/*.c kernel/bank4/*.c kernel/bank6/*.c)

# FDISK (kernel/fdisk, kernel bank 5): a program of its own,
# in two parts (kernel/fdisk/fdisk_mem.h), which the link of the kernel puts
# after the headers of banks 5 and 3 (RAW in kernel.mem)
FB        = $(KB)/fdisk
FFLAGS    = --target=z80-bare -nostartfiles -Iinclude/libc -Iinclude -Ikernel/fdisk
FHDRS     = $(wildcard kernel/fdisk/*.h) $(YHDRS)
FOBJS     = $(FB)/entry.o $(FB)/fdisk1.o $(FB)/fdisk2.o $(FB)/printf.o $(FB)/libc.o \
            $(FB)/asmcall.o

$(FB)/fdisk%.o: kernel/fdisk/fdisk.c kernel/fdisk/drivercall.c $(FHDRS) $(DOSTOOL)
	$(DOSTOOL) mkdir $(FB)
	$(ALEFC) $(FFLAGS) -DFDISK_PART=$* -c -o $@ kernel/fdisk/fdisk.c

$(FB)/entry.o: kernel/fdisk/entry.c $(DOSTOOL)
	$(DOSTOOL) mkdir $(FB)
	$(ALEFC) $(FFLAGS) -c -o $@ kernel/fdisk/entry.c

$(FB)/printf.o: tools/clib/printf.c $(FHDRS) $(DOSTOOL)
	$(DOSTOOL) mkdir $(FB)
	$(ALEFC) $(FFLAGS) -DPUTCHAR_CHPUT -c -o $@ tools/clib/printf.c

$(FB)/%.o: tools/clib/%.c $(FHDRS) $(DOSTOOL)
	$(DOSTOOL) mkdir $(FB)
	$(ALEFC) $(FFLAGS) -c -o $@ $<

$(KB)/fdisk5.bin $(KB)/fdisk3.bin &: $(FOBJS) kernel/fdisk/fdisk.mem
	$(ALEFC) $(FFLAGS) --script=kernel/fdisk/fdisk.mem -Wl,-Map=$(FB)/fdisk.map \
	    -o $(FB)/fdisk.img $(FOBJS)
	$(DOSTOOL) cut $(FB)/fdisk.img 0 0x3E90 $(KB)/fdisk5.bin
	$(DOSTOOL) cut $(FB)/fdisk.img 0x4000 0x1600 $(KB)/fdisk3.bin

$(KERNEL): $(KOBJS) $(KB)/fdisk5.bin $(KB)/fdisk3.bin kernel/kernel.mem $(DOSTOOL)
	$(ALEFC) $(KFLAGS) --script=kernel/kernel.mem -Wl,-Map=$(KB)/msxdos.map \
	    -o $@ $(KOBJS)
	$(DOSTOOL) xref $(KB)/msxdos.map b2_ $(XREFSRC) || { rm -f $@; exit 1; }

# `make check` compiles every module, also the ones no bank uses
MODOBJ    = $(foreach b,$(BANKS),$(patsubst kernel/bank$(b)/%.c,$(KB)/b$(b)_%.o,$(wildcard kernel/bank$(b)/*.c)))

check: $(MODOBJ) $(KB)/b0_drv.o $(KB)/structs.o

$(KB)/structs.o: kernel/structs.c kernel/structs.h $(KHDRS) $(DOSTOOL)
	$(DOSTOOL) mkdir $(KB)
	$(ALEFC) $(KFLAGS) -c -o $@ kernel/structs.c

# .DRV drivers (V4b): each one is linked on its own at 4100h, where it sits
# in the mapper segment that DEVICE= (or DRVROP) reserves for it
DRVB      = $(BUILD)/drivers
DFLAGS    = --target=z80-bare -nostartfiles -Iinclude
DRVNAMES  = ramdisk sunrise sdmapper nextor
DRVS      = $(foreach d,$(DRVNAMES),$(DRVB)/$(call uc,$(d)).DRV)

drivers: $(DRVS)

# The disk image (V4/V4b): the same system as the floppy, in an active
# FAT16 partition from sector 1, as FDISK makes it, and the drivers that the
# boot firmware of each interface loads (IO.SYS attaches the boot partition
# and the other device of the interface, with no CONFIG.SYS)
IMGSIZE  ?= 128

img: $(BUILD)/msxdos.img

# The install floppy: the boot loads the drivers of the interfaces
# (install/CONFIG.SYS) and INSTALL.COM installs the system on one of their
# disks
install: $(BUILD)/install.dsk

# The hard disk of WebMSX: the whole system in a FAT16 disk with no
# partitions.  The Nextor ROM of WebMSX starts the NEXTOR.SYS of the disk,
# which is IO.SYS here
hdimg: $(BUILD)/webmsx-hd.dsk

HDFILES   = $(DRVB)/SDMAPPER.DRV $(DRVB)/SUNRISE.DRV $(DRVB)/NEXTOR.DRV
$(BUILD)/webmsx-hd.dsk: $(BIN)/mkdsk $(SYSFILES) $(HDFILES) $(TOOLCOMS) $(CTOOLCOMS) $(BIGCOMS) $(HELPLIB) $(IMGAUTOEXEC)
	$(BIN)/mkdsk -o $@ -disk $(IMGSIZE) -label MSXDOS $(SYSFILES) \
	    -n NEXTOR.SYS $(BUILD)/io/IO.SYS $(HDFILES) $(IMGAUTOEXEC) $(DISKFILES)

$(BUILD)/install.dsk: $(BIN)/mkdsk $(BUILD)/boot/bootsect.bin $(SYSFILES) $(DRVB)/SDMAPPER.DRV $(DRVB)/SUNRISE.DRV $(DRVB)/NEXTOR.DRV install/CONFIG.SYS install/AUTOEXEC.BAT $(TOOLCOMS) $(CTOOLCOMS) $(BIGCOMS) $(HELPLIB)
	$(BIN)/mkdsk -o $@ -size 720 -boot $(BUILD)/boot/bootsect.bin -label INSTALL $(SYSFILES) \
	    $(DRVB)/SDMAPPER.DRV $(DRVB)/SUNRISE.DRV $(DRVB)/NEXTOR.DRV install/CONFIG.SYS install/AUTOEXEC.BAT \
	    $(XB)/INSTALL.COM $(DISKFILES)

$(BUILD)/msxdos.img: $(BIN)/mkdsk $(BUILD)/boot/bootsect.bin $(MBR) $(SYSFILES) $(DRVB)/SDMAPPER.DRV $(DRVB)/SUNRISE.DRV $(DRVB)/NEXTOR.DRV $(TOOLCOMS) $(CTOOLCOMS) $(BIGCOMS) $(HELPLIB) $(IMGAUTOEXEC)
	$(BIN)/mkdsk -o $@ -part $(IMGSIZE) -boot $(BUILD)/boot/bootsect.bin -mbr $(MBR) -label MSXDOS $(SYSFILES) \
	    $(DRVB)/SDMAPPER.DRV $(DRVB)/SUNRISE.DRV $(DRVB)/NEXTOR.DRV $(IMGAUTOEXEC) $(DISKFILES)

# The flash writer of the SD Mapper (updater/): SDMUPD.COM writes
# SDMAPPERv1.ROM or SDMAPPERv2.ROM (or the original firmware back) to the
# flash of the V1 or the V2.  updater/flash.c, which reads and writes the
# flash with pages 1 and 2 in the slot of the interface, is linked right
# after the startup, in page 0
UB        = $(BUILD)/updater

updater: $(UB)/SDMUPD.COM

$(UB)/%.o: updater/%.c $(YHDRS) $(DOSTOOL)
	$(DOSTOOL) mkdir $(UB)
	$(ALEFC) $(YFLAGS) -c -o $@ $<

$(UB)/SDMUPD.COM: $(YB)/lib_crt0.o $(UB)/flash.o $(UB)/sdmupd.o $(CLIB:%=$(YB)/lib_%.o)
	$(ALEFC) $(YFLAGS) --org=0x100 -o $@ $(YB)/lib_crt0.o $(UB)/flash.o $(UB)/sdmupd.o \
	    $(CLIB:%=$(YB)/lib_%.o)

# The boot firmware (V4b): what goes into the flash of the interface, the
# core (firmware/core.c) and its hardware, linked at 4000h.  The SD Mapper's
# is the 128 KB that SDMUPD.COM writes (the firmware in the first 16 KB
# page, the rest FFh); the Sunrise IDE's, the 128 KB of its flash, and for
# the clone (MSX_IDE_Clon_SUNRISE, which wires the flash data with the bit
# order reversed) the same image as the writer writes it.
FWB       = $(BUILD)/firmware
FWFLAGS   = --target=z80-bare -nostartfiles -Ifirmware

firmware: $(FWB)/SDMAPPERv1.ROM $(FWB)/SDMAPPERv2.ROM $(FWB)/SUNRISE.ROM $(FWB)/SUNRISE-CLONE.ROM

$(FWB)/%.o: firmware/%.c firmware/firmware.h $(DOSTOOL)
	$(DOSTOOL) mkdir $(FWB)
	$(ALEFC) $(FWFLAGS) -c -o $@ $<

$(FWB)/SDMAPPERv1.ROM: $(FWB)/core.o $(FWB)/sdmapper.o $(DOSTOOL)
	$(ALEFC) $(FWFLAGS) --org=0x4000 -o $@ $(FWB)/core.o $(FWB)/sdmapper.o
	$(DOSTOOL) pad $@ 131072 0xFF

# The SD Mapper v2 (msxsdmapperv2): firmware/sdmapper.c with SDMV2, and the
# 16 KB of the firmware in the eight pages of the 128 KB that are a half of
# its flash (the SPI port is there with page 7 in 4000h-7FFFh)
$(FWB)/sdmapperv2.o: firmware/sdmapper.c firmware/firmware.h $(DOSTOOL)
	$(DOSTOOL) mkdir $(FWB)
	$(ALEFC) $(FWFLAGS) -DSDMV2 -c -o $@ firmware/sdmapper.c

$(FWB)/SDMAPPERv2.ROM: $(FWB)/core.o $(FWB)/sdmapperv2.o $(DOSTOOL)
	$(ALEFC) $(FWFLAGS) --org=0x4000 -o $(FWB)/sdmapperv2.bin $(FWB)/core.o $(FWB)/sdmapperv2.o
	$(DOSTOOL) pad $(FWB)/sdmapperv2.bin 16384 0xFF
	$(DOSTOOL) cat -o $@ $(FWB)/sdmapperv2.bin $(FWB)/sdmapperv2.bin $(FWB)/sdmapperv2.bin $(FWB)/sdmapperv2.bin \
	    $(FWB)/sdmapperv2.bin $(FWB)/sdmapperv2.bin $(FWB)/sdmapperv2.bin $(FWB)/sdmapperv2.bin

# (the bank of the Sunrise flash after a reset is not known: the 16 KB of
# the firmware are in all eight, and it selects bank 0 when it switches the
# IDE registers)
$(FWB)/SUNRISE.ROM: $(FWB)/core.o $(FWB)/sunrise.o $(DOSTOOL)
	$(ALEFC) $(FWFLAGS) --org=0x4000 -o $(FWB)/sunrise.bin $(FWB)/core.o $(FWB)/sunrise.o
	$(DOSTOOL) pad $(FWB)/sunrise.bin 16384 0xFF
	$(DOSTOOL) cat -o $@ $(FWB)/sunrise.bin $(FWB)/sunrise.bin $(FWB)/sunrise.bin $(FWB)/sunrise.bin \
	    $(FWB)/sunrise.bin $(FWB)/sunrise.bin $(FWB)/sunrise.bin $(FWB)/sunrise.bin

$(FWB)/SUNRISE-CLONE.ROM: $(FWB)/SUNRISE.ROM $(DOSTOOL)
	$(DOSTOOL) bitrev $(FWB)/SUNRISE.ROM $@

$(DRVB)/%.o: drivers/%.c $(DOSTOOL)
	$(DOSTOOL) mkdir $(DRVB)
	$(ALEFC) $(DFLAGS) -c -o $@ $<

define DRVRULE
$(DRVB)/$(call uc,$(1)).DRV: $(DRVB)/$(1).o
	$$(ALEFC) $$(DFLAGS) --org=0x4100 -o $$@ $$<
endef
$(foreach d,$(DRVNAMES),$(eval $(call DRVRULE,$(d))))

# Tests: each one boots fMSX from the floppy, types commands and compares
# the screen (or the printer) with the .out file of the test
TB        = $(BUILD)/tests
FMSXHEAD  = SDL_VIDEODRIVER=dummy SDL_AUDIODRIVER=dummy \
            $(DOSTOOL) run 300 $(FMSX) -nosound -nosync

# The disks of many tests.  They must be defined before the first rule that
# depends on them: make expands the prerequisites when it reads the rule.
TESTDSK   = $(TB)/system.dsk
DIRSDSK   = $(TB)/dirs.dsk

# Booting from the floppy, the prompt comes DSKOFS frames after what the
# key scripts count: none on the 64 KiB MSX1, where the floppy stays in the
# DOS 1 mode of the Disk ROM, and 1100 with the 128 KiB of the default fMSX
# MSX2, where IO.SYS installs the kernel. DSKRUN(frames,keys) is fMSX with
# both shifted (dostool keys).
, := ,
DSKOFS_msx1 = 0
DSKOFS_msx2 = 1100
DSKRUN    = $(FMSXHEAD) -frames $$(($(1)+$(DSKOFS_$*))) -keys "`$(DOSTOOL) keys $(DSKOFS_$*) '$(2)'`"

# The tests come in three tiers (docs/en/testing.md):
#   test-core     only the fMSX on the PATH (FMSX): always run
#   test-openmsx  openMSX with the FS-A1FX ROMs (OMSXTESTS), and with the
#                 FS-A1ST ROMs (OMSXTRTESTS): each when its ROMs are found
#   test-hw       the fMSX of the fork with the SD Mapper and the Sunrise IDE
#                 (SDMTESTS): when FMSXSD is found
# make test runs the three; an empty tier does nothing.
CORETESTS = $(TB)/stock.msx1.ok $(TB)/stock.msx2.ok $(TB)/prog.msx1.ok $(TB)/prog.msx2.ok \
      $(TB)/dirs.msx1.ok $(TB)/dirs.msx2.ok $(TB)/batch.msx1.ok $(TB)/fat16.ok \
      $(TB)/ram32.msx1.ok $(TB)/ram48.msx1.ok $(TB)/ram64.msx1.ok $(TB)/ram128.msx1.ok \
      $(TB)/memory.msx1.ok $(TB)/memory.msx2.ok $(TB)/free510.msx1.ok $(TB)/free510.msx2.ok \
      $(TB)/full.msx1.ok $(TB)/disk-only-boot.msx2.ok $(TB)/kernel-driver.msx2.ok \
      $(TB)/basic-roundtrip.msx1.ok $(TB)/basic-roundtrip.msx2.ok \
      $(TB)/dos1-tools.msx1.ok $(TB)/dos1-cmds.msx1.ok $(TB)/format-s.msx1.ok $(TB)/format-s.msx2.ok $(TB)/dos1-format.msx1.ok $(TB)/dos1-undel.msx1.ok $(TB)/dos1-undelfcb.msx1.ok $(TB)/dos1-for.msx1.ok $(TB)/dos1-cdback.msx1.ok $(TB)/dos1-copy.msx1.ok $(TB)/dos1-filetools.msx1.ok $(TB)/dos1-edlin.msx1.ok $(TB)/dos1-redir.msx1.ok $(TB)/dos1-alias.msx1.ok $(TB)/dos1-drives.msx1.ok $(TB)/disk-only-boot.msx1.ok $(TB)/basic-dsk.msx2.ok \
      $(TB)/basic-dsk.msx1.ok $(TB)/stage-free.msx2.ok $(TB)/fdisk.msx2.ok $(TB)/shell-call.msx2.ok $(TB)/help.msx1.ok $(TB)/help-dos1.msx1.ok $(TB)/dos1-tab.msx1.ok $(TB)/no-rtc.msx1.ok $(TB)/mkdsk.msx2.ok $(TB)/mapdrv-file.msx2.ok $(TB)/fat32-image.ok $(TB)/device.msx2.ok \
      $(TB)/dos1-fn.msx1.ok $(TB)/dos1-two.msx1.ok $(TB)/dos1-error.msx1.ok $(TB)/dos1-break-own.ok $(TB)/dos1-break-rom.ok $(TB)/dos1-basic.msx1.ok $(TB)/dos1-files.msx1.ok $(TB)/dos1-dirs.msx1.ok $(TB)/dos1-flow.msx1.ok \
      $(TB)/media-change.msx2.ok $(TB)/media-mount.msx2.ok $(TB)/shell-vars.msx2.ok $(TB)/shell-reboot.msx2.ok $(TB)/copy-many.msx2.ok $(TB)/open-file.msx2.ok

.PHONY: test-core test-openmsx test-hw
test-core: $(CORETESTS)
test-openmsx: $(OMSXTESTS) $(OMSXTRTESTS)
test-hw: $(SDMTESTS)

test: test-core test-openmsx test-hw

# FAT32 images, made by mkdsk and checked by dostool on the PC: a root
# directory of more than one cluster, files and a directory in clusters
# above FFFFh, a file of more than 2 GB and a volume of more than 8 GB
$(TB)/fat32-image.ok: $(BIN)/mkdsk $(DOSTOOL) README.md NOTICE
	$(DOSTOOL) mkdir $(TB)
	$(BIN)/mkdsk -o $(TB)/fat32-a.img -clus 1 -part32 300 -label CARD README.md NOTICE \
	    -n A.TXT NOTICE -n B.TXT NOTICE -n C.TXT NOTICE -n D.TXT NOTICE -n E.TXT NOTICE -n F.TXT NOTICE \
	    -n G.TXT NOTICE -n H.TXT NOTICE -n I.TXT NOTICE -n J.TXT NOTICE -n K.TXT NOTICE -n L.TXT NOTICE \
	    -n M.TXT NOTICE -n N.TXT NOTICE -n O.TXT NOTICE -at 131070 -n HIGH.TXT README.md -d HIGH README.md
	$(BIN)/mkdsk -o $(TB)/fat32-b.img -part32 3000 -hole BIG.BIN 2100 README.md
	$(BIN)/mkdsk -o $(TB)/fat32-c.img -part32 20000 README.md -at 1200000 -d FAR README.md
	$(DOSTOOL) fatcheck $(TB)/fat32-a.img
	$(DOSTOOL) fatcheck $(TB)/fat32-b.img
	$(DOSTOOL) fatcheck $(TB)/fat32-c.img
	$(DOSTOOL) rm $(TB)/fat32-b.img $(TB)/fat32-c.img
	$(DOSTOOL) cp NOTICE $@

# The distributable disk must boot with the disk ROM supplied by fMSX alone.
# VER shows that the complete COMMAND.COM runs on the published kernel, not
# on the bootstrap's.
DISKONLYKEYS = 1800:v,1814:e,1828:r,1842:RETURN
$(TB)/overlay-preflight.o: sys/overlay.c $(SHDRS) kernel/kvar.h kernel/version.h $(DOSTOOL)
	$(DOSTOOL) mkdir $(TB)
	$(ALEFC) $(SFLAGS) -DTEST_PREFLIGHT -c -o $@ sys/overlay.c

$(TB)/IO.SYS: $(IODIR)/reloc.o $(TB)/overlay-preflight.o $(IODIR)/dos1.o $(IODIR)/ref.o $(IODIR)/real.o $(IODIR)/messages.o
	$(ALEFC) $(SFLAGS) --org=0x100 -o $@ $(IODIR)/reloc.o $(TB)/overlay-preflight.o $(IODIR)/dos1.o \
	    $(IODIR)/ref.o $(IODIR)/real.o $(IODIR)/messages.o

$(TB)/disk-only.dsk: $(BIN)/mkdsk $(BUILD)/boot/bootsect.bin $(TB)/IO.SYS $(SYSDIR)/MSXDOS.SYS $(CB)/COMMAND.COM
	$(BIN)/mkdsk -o $@ -size $(DISKSIZE) -boot $(BUILD)/boot/bootsect.bin \
	    -label MSXDOS $(TB)/IO.SYS $(SYSDIR)/MSXDOS.SYS $(CB)/COMMAND.COM

$(TB)/disk-only-boot.msx2.ok: $(TB)/disk-only.dsk tests/disk-only-boot.msx2.out tests/kernel-preflight.out $(DOSTOOL)
	$(DOSTOOL) rm $(TB)/disk-only-boot.msx2.scr
	$(DOSTOOL) rm $(TB)/kernel-preflight.prn
	$(FMSXHEAD) -frames 2600 -ram 256k -printer $(TB)/kernel-preflight.prn -msx2 -diska $(TB)/disk-only.dsk \
	    -keys '$(DISKONLYKEYS)' -dumpscreen $(TB)/disk-only-boot.msx2.scr </dev/null >/dev/null 2>&1
	$(DOSTOOL) same $(TB)/disk-only-boot.msx2.scr tests/disk-only-boot.msx2.out
	$(DOSTOOL) same $(TB)/kernel-preflight.prn tests/kernel-preflight.out
	$(DOSTOOL) cp tests/disk-only-boot.msx2.out $@

# A 128 KiB MSX1 behind a DOS 1 disk ROM, with the kernel in RAM: XDIR calls
# EXTBIO with the stack in page 2 (the TPA ends below C000h), BASIC uses the
# kernel's own hooks (FILES); the screen ends in BASIC (CALL SYSTEM, which
# clears it, is basic-roundtrip's).
BASICDSK1KEYS = 3400:c,3414:d,3428:SPACE,3442:t,3456:o,3470:o,3484:l,3498:s,3512:RETURN,4912:x,4926:d,4940:i,4954:r,4968:SPACE,4982:x,4996:d,5010:i,5024:r,5038:.,5052:c,5066:o,5080:m,5094:RETURN,6494:c,6508:d,6522:SPACE,6536:.,6550:.,6564:RETURN,7964:b,7978:a,7992:s,8006:i,8020:c,8034:RETURN,10400:f,10414:i,10428:l,10442:e,10456:s,10470:RETURN
$(TB)/basic-dsk.msx1.ok: $(BUILD)/msxdos.dsk tests/basic-dsk.msx1.out $(DOSTOOL)
	$(DOSTOOL) mkdir $(TB)
	$(DOSTOOL) rm $(TB)/basic-dsk.msx1.scr
	$(DOSTOOL) cp $(BUILD)/msxdos.dsk $(TB)/basic-dsk1.dsk
	$(FMSXHEAD) -frames 16000 -ram 128k -msx1 -keys '$(BASICDSK1KEYS)' -diska $(TB)/basic-dsk1.dsk \
	    -dumpscreen $(TB)/basic-dsk.msx1.scr </dev/null >/dev/null 2>&1
	$(DOSTOOL) same $(TB)/basic-dsk.msx1.scr tests/basic-dsk.msx1.out
	$(DOSTOOL) cp tests/basic-dsk.msx1.out $@

# The commands of the DOS 1 mode (64 KiB MSX1) with the options of the full
# COMMAND.COM: wildcards, concatenation, the copy that keeps the date,
# /W, /H, attributes, read-only files; then MD, MOVE, a tree removed with RD /S, PATH + and -, and VOL.
# New files are only listed by /W, which shows no date: theirs is the
# host's.
DOS1KEYS_files = 1800:c,1814:o,1828:p,1842:y,1856:SPACE,1870:c,1884:o,1898:n,1912:f,1926:i,1940:g,1954:.,1968:s,1982:y,1996:s,2010:SPACE,2024:a,2038:.,2052:t,2066:x,2080:t,2094:RETURN,3094:c,3108:o,3122:p,3136:y,3150:SPACE,3164:a,3178:.,3192:t,3206:x,3220:t,3231:SHIFT*10,3234:=,3248:a,3262:u,3276:t,3290:o,3304:e,3318:x,3332:e,3346:c,3360:.,3374:b,3388:a,3402:t,3416:SPACE,3430:b,3444:.,3458:t,3472:x,3486:t,3500:RETURN,4500:r,4514:e,4528:n,4542:SPACE,4553:SHIFT*10,4556:/,4570:.,4584:t,4598:x,4612:t,4626:SPACE,4637:SHIFT*10,4640:/,4654:.,4668:b,4682:a,4696:k,4710:RETURN,5710:a,5724:t,5738:t,5752:r,5766:i,5780:b,5794:SPACE,5805:SHIFT*10,5808:=,5822:h,5836:SPACE,5847:SHIFT*10,5850:=,5864:r,5878:SPACE,5892:a,5906:.,5920:b,5934:a,5948:k,5962:RETURN,6962:d,6976:i,6990:r,7004:SPACE,7015:SHIFT*10,7018:8,7032:.,7046:b,7060:a,7074:k,7088:SPACE,7102:/,7116:w,7130:RETURN,8130:d,8144:i,8158:r,8172:SPACE,8183:SHIFT*10,8186:8,8200:.,8214:b,8228:a,8242:k,8256:SPACE,8270:/,8284:w,8298:SPACE,8312:/,8326:h,8340:RETURN,9340:d,9354:e,9368:l,9382:SPACE,9393:SHIFT*10,9396:8,9410:.,9424:b,9438:a,9452:k,9466:SPACE,9480:/,9494:h,9508:RETURN,10508:d,10522:i,10536:r,10550:SPACE,10561:SHIFT*10,10564:8,10578:.,10592:b,10606:a,10620:k,10634:SPACE,10648:/,10662:w,10676:SPACE,10690:/,10704:h,10718:RETURN,11718:c,11732:o,11746:p,11760:y,11774:SPACE,11788:a,11802:u,11816:t,11830:o,11844:e,11858:x,11872:e,11886:c,11900:.,11914:b,11928:a,11942:t,11956:SPACE,11970:c,11984:.,11998:t,12012:x,12026:t,12082:RETURN,13082:d,13096:i,13110:r,13124:SPACE,13138:c,13152:.,13166:t,13180:x,13194:t,13208:RETURN
DOS1KEYS_dirs = 1800:m,1814:d,1828:SPACE,1842:t,1856:RETURN,2856:m,2870:d,2884:SPACE,2898:t,2912:\,2926:u,2940:RETURN,3940:c,3954:o,3968:p,3982:y,3996:SPACE,4007:SHIFT*10,4010:8,4024:.,4038:s,4052:y,4066:s,4080:SPACE,4094:t,4108:\,4122:u,4136:RETURN,5136:m,5150:o,5164:v,5178:e,5192:SPACE,5206:a,5220:u,5234:t,5248:o,5262:e,5276:x,5290:e,5304:c,5318:.,5332:b,5346:a,5360:t,5374:SPACE,5388:t,5402:RETURN,6402:d,6416:i,6430:r,6444:SPACE,6458:t,6472:SPACE,6486:/,6500:w,6514:RETURN,7514:d,7528:i,7542:r,7556:SPACE,7570:t,7584:\,7598:u,7612:SPACE,7626:/,7640:w,7654:RETURN,8654:r,8668:d,8682:SPACE,8696:t,8710:SPACE,8724:/,8738:s,8752:RETURN,9752:p,9766:a,9780:t,9794:h,9808:SPACE,9819:SHIFT*10,9822:=,9836:SPACE,9850:a,9861:SHIFT*10,9864:;,9878:\,9892:t,9906:o,9920:o,9934:l,9948:s,9962:RETURN,10962:p,10976:a,10990:t,11004:h,11018:SPACE,11032:-,11046:SPACE,11060:a,11071:SHIFT*10,11074:;,11088:\,11102:b,11116:i,11130:n,11144:RETURN,12144:p,12158:a,12172:t,12186:h,12200:RETURN,13200:v,13214:o,13228:l,13242:SPACE,13256:t,13270:e,13284:s,13298:t,13312:RETURN,14312:v,14326:o,14340:l,14354:RETURN
$(TB)/dos1-%.msx1.ok: $(DIRSDSK) tests/dos1-%.msx1.out $(DOSTOOL)
	$(DOSTOOL) rm $(TB)/dos1-$*.msx1.scr
	$(DOSTOOL) cp $(DIRSDSK) $(TB)/dos1-$*.dsk
	$(FMSXHEAD) -frames 16000 -ram 64k -msx1 -keys '$(DOS1KEYS_$*)' \
	    -diska $(TB)/dos1-$*.dsk -dumpscreen $(TB)/dos1-$*.msx1.scr </dev/null >/dev/null 2>&1
	$(DOSTOOL) same $(TB)/dos1-$*.msx1.scr tests/dos1-$*.msx1.out
	$(DOSTOOL) cp tests/dos1-$*.msx1.out $@

# The flow of a batch file in the DOS 1 mode: nested IFF/ELSE/ENDIFF, IF
# with AND, OR and XOR, GOSUB/RETURN, and PUSHD/POPD (tests/files/FLOW.BAT).
FLOWDSK = $(TB)/flow.dsk
DOS1KEYS_flow = 1800:f,1814:l,1828:o,1842:w,1856:RETURN
$(FLOWDSK): $(BIN)/mkdsk $(BUILD)/boot/bootsect.bin $(SYSFILES) tests/files/CONFIG.SYS \
    tests/files/AUTOEXEC.BAT tests/files/FLOW.BAT
	$(DOSTOOL) mkdir $(TB)
	$(BIN)/mkdsk -o $@ -size 720 -boot $(BUILD)/boot/bootsect.bin -label MSXDOS $(SYSFILES) \
	    tests/files/CONFIG.SYS tests/files/AUTOEXEC.BAT tests/files/FLOW.BAT

$(TB)/dos1-flow.msx1.ok: $(FLOWDSK) tests/dos1-flow.msx1.out $(DOSTOOL)
	$(DOSTOOL) rm $(TB)/dos1-flow.msx1.scr
	$(DOSTOOL) cp $(FLOWDSK) $(TB)/dos1-flow.dsk
	$(FMSXHEAD) -frames 14000 -ram 64k -msx1 -keys '$(DOS1KEYS_flow)' \
	    -diska $(TB)/dos1-flow.dsk -dumpscreen $(TB)/dos1-flow.msx1.scr </dev/null >/dev/null 2>&1
	$(DOSTOOL) same $(TB)/dos1-flow.msx1.scr tests/dos1-flow.msx1.out
	$(DOSTOOL) cp tests/dos1-flow.msx1.out $@

# The stage the installer builds in the data segment (page-3 image, hooks and
# publication record) goes back to the free chain once published: BUFFERS 99
# reaches 19 buffers on a 128 KiB MSX2, not the 15 it got while the stage
# stayed allocated.
STAGEFREEKEYS = 3400:b,3414:u,3428:f,3442:f,3456:e,3470:r,3484:s,3498:SPACE,3512:9,3526:9,3540:RETURN,4740:b,4754:u,4768:f,4782:f,4796:e,4810:r,4824:s,4838:RETURN
$(TB)/stage-free.msx2.ok: $(BUILD)/msxdos.dsk tests/stage-free.msx2.out $(DOSTOOL)
	$(DOSTOOL) mkdir $(TB)
	$(DOSTOOL) rm $(TB)/stage-free.msx2.scr
	$(DOSTOOL) cp $(BUILD)/msxdos.dsk $(TB)/stage-free.dsk
	$(FMSXHEAD) -frames 6400 -ram 128k -msx2 -keys '$(STAGEFREEKEYS)' -diska $(TB)/stage-free.dsk \
	    -dumpscreen $(TB)/stage-free.msx2.scr </dev/null >/dev/null 2>&1
	$(DOSTOOL) same $(TB)/stage-free.msx2.scr tests/stage-free.msx2.out
	$(DOSTOOL) cp tests/stage-free.msx2.out $@

# BASIC and CALL SYSTEM with the kernel in RAM, twice, on a 128 KiB MSX2 (the
# banks take turns in a window): the Disk BASIC is the kernel's, and CALL
# SYSTEM loads IO.SYS again at the same place, which finds the published
# kernel.
BASICDSKKEYS = 3400:b,3414:a,3428:s,3442:i,3456:c,3470:RETURN,5070:c,5084:a,5098:l,5112:l,5126:SPACE,5140:s,5154:y,5168:s,5182:t,5196:e,5210:m,5224:RETURN,8000:b,8014:a,8028:s,8042:i,8056:c,8070:RETURN,9670:f,9684:i,9698:l,9712:e,9726:s,9740:RETURN
# DEVICE= in CONFIG.SYS (MSX2, 256 KiB; with 128 KiB the kernel takes every
# segment, and DEVICE= says so): RAMDISK.DRV, the example RAM driver,
# is loaded into a segment and its RAM disk gets drive C:, which a
# COPY and a DIR use; then a missing file, a file that is not a driver and
# an unknown line, with the messages of MS-DOS
DEVICEDSK = $(TB)/device.dsk
DEVICEKEYS = 4000:c,4014:o,4028:p,4042:y,4056:SPACE,4070:r,4084:a,4098:m,4112:d,4126:i,4140:s,4154:k,4168:.,4182:d,4196:r,4210:v,4224:SPACE,4238:c,4252:SHIFT*8,4254:;,4266:RETURN,5000:d,5014:i,5028:r,5042:SPACE,5056:c,5070:SHIFT*8,5072:;,5084:RETURN

$(DEVICEDSK): $(BIN)/mkdsk $(BUILD)/boot/bootsect.bin $(SYSFILES) $(DRVB)/RAMDISK.DRV tests/files/device/CONFIG.SYS
	$(DOSTOOL) mkdir $(TB)
	$(BIN)/mkdsk -o $@ -size 720 -boot $(BUILD)/boot/bootsect.bin -label MSXDOS $(SYSFILES) \
	    $(DRVB)/RAMDISK.DRV tests/files/device/CONFIG.SYS

$(TB)/device.msx2.ok: $(DEVICEDSK) tests/device.msx2.out $(DOSTOOL)
	$(DOSTOOL) rm $(TB)/device.msx2.scr
	$(FMSXHEAD) -frames 6500 -ram 256k -msx2 -keys '$(DEVICEKEYS)' -diska $(DEVICEDSK) \
	    -dumpscreen $(TB)/device.msx2.scr </dev/null >/dev/null 2>&1
	$(DOSTOOL) same $(TB)/device.msx2.scr tests/device.msx2.out
	$(DOSTOOL) cp tests/device.msx2.out $@

# A removable device with two partitions, C: and D:, whose disk is changed
# (tests/mediachg.c, GRAPH).  media-change: the drives get the active
# partitions of the new disk, whatever the drive that finds it; the ones
# left over are unmapped; an unreadable disk leaves only the drive that
# found it.  media-mount: C: is the second partition and D: the first; C:
# keeps its partition, as a file of it is mounted in E:
MEDIAKEYS_change = 4000:m,4014:a,4028:p,4042:d,4056:r,4070:v,4084:SPACE,4098:d,4112:SHIFT*8,4114:;,4126:SPACE,4140:2,4154:SPACE,4168:6,4182:4,4196:SPACE,4210:3,4224:-,4238:2,4252:SHIFT*8,4254:;,4266:1,4280:5,4294:RETURN,4800:v,4814:o,4828:l,4842:SPACE,4856:c,4870:SHIFT*8,4872:;,4884:RETURN,5100:v,5114:o,5128:l,5142:SPACE,5156:d,5170:SHIFT*8,5172:;,5184:RETURN,5400:GRAPH*20,5460:v,5474:o,5488:l,5502:SPACE,5516:d,5530:SHIFT*8,5532:;,5544:RETURN,5800:v,5814:o,5828:l,5842:SPACE,5856:c,5870:SHIFT*8,5872:;,5884:RETURN,6100:GRAPH*20,6160:v,6174:o,6188:l,6202:SPACE,6216:c,6230:SHIFT*8,6232:;,6244:RETURN,6500:v,6514:o,6528:l,6542:SPACE,6556:d,6570:SHIFT*8,6572:;,6584:RETURN,6900:m,6914:a,6928:p,6942:d,6956:r,6970:v,6984:SPACE,6998:d,7012:SHIFT*8,7014:;,7026:SPACE,7040:2,7054:SPACE,7068:6,7082:4,7096:SPACE,7110:3,7124:-,7138:2,7152:SHIFT*8,7154:;,7166:1,7180:5,7194:RETURN,7700:v,7714:o,7728:l,7742:SPACE,7756:d,7770:SHIFT*8,7772:;,7784:RETURN,8000:GRAPH*20,8060:v,8074:o,8088:l,8102:SPACE,8116:c,8130:SHIFT*8,8132:;,8144:RETURN,8500:a,8514:RETURN,8900:v,8914:o,8928:l,8942:SPACE,8956:d,8970:SHIFT*8,8972:;,8984:RETURN
MEDIAKEYS_mount = 4000:m,4014:a,4028:p,4042:d,4056:r,4070:v,4084:SPACE,4098:c,4112:SHIFT*8,4114:;,4126:SPACE,4140:u,4154:RETURN,4600:m,4614:a,4628:p,4642:d,4656:r,4670:v,4684:SPACE,4698:d,4712:SHIFT*8,4714:;,4726:SPACE,4740:1,4754:SPACE,4768:6,4782:4,4796:SPACE,4810:3,4824:-,4838:2,4852:SHIFT*8,4854:;,4866:1,4880:5,4894:RETURN,5400:m,5414:a,5428:p,5442:d,5456:r,5470:v,5484:SPACE,5498:c,5512:SHIFT*8,5514:;,5526:SPACE,5540:2,5554:SPACE,5568:6,5582:4,5596:SPACE,5610:3,5624:-,5638:2,5652:SHIFT*8,5654:;,5666:1,5680:5,5694:RETURN,6200:c,6214:o,6228:p,6242:y,6256:SPACE,6270:s,6284:m,6298:a,6312:l,6326:l,6340:.,6354:d,6368:s,6382:k,6396:SPACE,6410:c,6424:SHIFT*8,6426:;,6438:RETURN,6800:m,6814:a,6828:p,6842:d,6856:r,6870:v,6884:SPACE,6898:e,6912:SHIFT*8,6914:;,6926:SPACE,6940:c,6954:SHIFT*8,6956:;,6968:s,6982:m,6996:a,7010:l,7024:l,7038:.,7052:d,7066:s,7080:k,7094:RETURN,7600:GRAPH*20,7660:v,7674:o,7688:l,7702:SPACE,7716:c,7730:SHIFT*8,7732:;,7744:RETURN,8100:v,8114:o,8128:l,8142:SPACE,8156:d,8170:SHIFT*8,8172:;,8184:RETURN,8500:d,8514:i,8528:r,8542:/,8556:w,8570:SPACE,8584:e,8598:SHIFT*8,8600:;,8622:RETURN

$(TB)/MEDIACHG.DRV: tests/mediachg.c $(DOSTOOL)
	$(DOSTOOL) mkdir $(TB)
	$(ALEFC) $(DFLAGS) -c -o $(TB)/mediachg.o tests/mediachg.c
	$(ALEFC) $(DFLAGS) --org=0x4100 -o $@ $(TB)/mediachg.o

# a disk of 4 KB, to be mounted: the first sectors of a floppy of 360 KB
$(TB)/SMALL.DSK: $(BIN)/mkdsk $(DOSTOOL)
	$(DOSTOOL) mkdir $(TB)
	$(BIN)/mkdsk -o $(TB)/small360.dsk -size 360 -label SMALL
	$(DOSTOOL) cut $(TB)/small360.dsk 0 4096 $@

$(TB)/media-%.msx2.ok: $(BIN)/mkdsk $(BUILD)/boot/bootsect.bin $(SYSFILES) $(TB)/MEDIACHG.DRV $(TB)/SMALL.DSK $(XB)/MAPDRV.COM tests/files/mediachg/CONFIG.SYS tests/media-%.msx2.out $(DOSTOOL)
	$(DOSTOOL) rm $(TB)/media-$*.msx2.scr
	$(BIN)/mkdsk -o $(TB)/media-$*.dsk -size 720 -boot $(BUILD)/boot/bootsect.bin -label MSXDOS $(SYSFILES) \
	    $(TB)/MEDIACHG.DRV $(TB)/SMALL.DSK $(XB)/MAPDRV.COM tests/files/mediachg/CONFIG.SYS
	$(FMSXHEAD) -frames 9400 -ram 256k -msx2 -keys '$(MEDIAKEYS_$*)' -diska $(TB)/media-$*.dsk \
	    -dumpscreen $(TB)/media-$*.msx2.scr </dev/null >/dev/null 2>&1
	$(DOSTOOL) same $(TB)/media-$*.msx2.scr tests/media-$*.msx2.out
	$(DOSTOOL) cp tests/media-$*.msx2.out $@

# MAPDRV /F: a list that mounts two images, with a comment, a blank line and
# lower case; and one with an error in its second line, which is shown: the
# first line is done (E: unmapped) and the third is not (no G:)
MAPFILEKEYS = 3000:m,3014:a,3028:p,3042:d,3056:r,3070:v,3084:SPACE,3098:/,3112:f,3126:SPACE,3140:m,3154:a,3168:p,3182:s,3196:.,3210:t,3224:x,3238:t,3252:RETURN,3700:v,3714:o,3728:l,3742:SPACE,3756:e,3770:SHIFT*8,3772:;,3784:RETURN,4100:v,4114:o,4128:l,4142:SPACE,4156:f,4170:SHIFT*8,4172:;,4184:RETURN,4600:m,4614:a,4628:p,4642:d,4656:r,4670:v,4684:SPACE,4698:/,4712:f,4726:SPACE,4740:b,4754:a,4768:d,4782:.,4796:t,4810:x,4824:t,4838:RETURN,5300:d,5314:r,5328:v,5342:i,5356:n,5370:f,5384:o,5398:RETURN

$(TB)/mapdrv-file.msx2.ok: $(BIN)/mkdsk $(BUILD)/boot/bootsect.bin $(SYSFILES) $(TB)/SMALL.DSK $(wildcard tests/files/mapdrv/*) tests/mapdrv-file.msx2.out $(DOSTOOL)
	$(DOSTOOL) rm $(TB)/mapdrv-file.msx2.scr
	$(BIN)/mkdsk -o $(TB)/mapdrv-file.dsk -size 720 -boot $(BUILD)/boot/bootsect.bin -label MSXDOS $(SYSFILES) \
	    $(TB)/SMALL.DSK -n SMALL2.DSK $(TB)/SMALL.DSK tests/files/mapdrv/MAPS.TXT tests/files/mapdrv/BAD.TXT
	$(FMSXHEAD) -frames 6400 -ram 256k -msx2 -keys '$(MAPFILEKEYS)' -diska $(TB)/mapdrv-file.dsk \
	    -dumpscreen $(TB)/mapdrv-file.msx2.scr </dev/null >/dev/null 2>&1
	$(DOSTOOL) same $(TB)/mapdrv-file.msx2.scr tests/mapdrv-file.msx2.out
	$(DOSTOOL) cp tests/mapdrv-file.msx2.out $@

# The variables of the shell: SET leaves the directory of CD - alone, and a
# name with wildcards goes as typed to the alias of its extension
SHELLVARKEYS = 4000:c,4014:d,4028:SPACE,4042:s,4056:u,4070:b,4084:RETURN,4400:c,4414:d,4428:SPACE,4442:\,4456:RETURN,4800:s,4814:e,4828:t,4842:SPACE,4856:x,4870:=,4884:1,4898:RETURN,5200:c,5214:d,5228:SPACE,5242:-,5256:RETURN,5800:a,5814:l,5828:i,5842:a,5856:s,5870:SPACE,5884:.,5898:t,5912:x,5926:t,5940:=,5954:e,5968:c,5982:h,5996:o,6010:RETURN,6400:SHIFT*8,6402:8,6414:.,6428:t,6442:x,6456:t,6470:RETURN,7000:SHIFT*8,7002:8,7014:.,7028:t,7042:SHIFT*8,7044:8,7056:RETURN

$(TB)/shell-vars.msx2.ok: $(BIN)/mkdsk $(BUILD)/boot/bootsect.bin $(SYSFILES) tests/files/sunrise/HELLO.TXT tests/shell-vars.msx2.out $(DOSTOOL)
	$(DOSTOOL) mkdir $(TB)
	$(DOSTOOL) rm $(TB)/shell-vars.msx2.scr
	$(BIN)/mkdsk -o $(TB)/shell-vars.dsk -size 720 -boot $(BUILD)/boot/bootsect.bin -label MSXDOS $(SYSFILES) \
	    -d SUB -n ONE.TXT tests/files/sunrise/HELLO.TXT -n TWO.TXT tests/files/sunrise/HELLO.TXT
	$(FMSXHEAD) -frames 8000 -ram 256k -msx2 -keys '$(SHELLVARKEYS)' -diska $(TB)/shell-vars.dsk \
	    -dumpscreen $(TB)/shell-vars.msx2.scr </dev/null >/dev/null 2>&1
	$(DOSTOOL) same $(TB)/shell-vars.msx2.scr tests/shell-vars.msx2.out
	$(DOSTOOL) cp tests/shell-vars.msx2.out $@

# COPY and TYPE of three files that do not fit where the variables of the
# shell are: the search goes on to the next file
COPYMANYKEYS = 4000:c,4014:o,4028:p,4042:y,4056:SPACE,4070:SHIFT*8,4072:8,4084:.,4098:d,4112:s,4126:k,4140:SPACE,4154:SHIFT*8,4156:8,4168:.,4182:b,4196:a,4210:k,4224:RETURN,5000:d,5014:i,5028:r,5042:/,5056:w,5070:RETURN,5700:c,5714:o,5728:p,5742:y,5756:SPACE,5770:a,5784:.,5798:b,5812:a,5826:k,5840:SPACE,5854:a,5868:.,5882:t,5896:x,5910:t,5924:RETURN,6500:t,6514:y,6528:p,6542:e,6556:SPACE,6570:SHIFT*8,6572:8,6584:.,6598:t,6612:x,6626:t,6640:SPACE,6654:SHIFT*8,6656:.,6668:n,6682:u,6696:l,6710:RETURN,7100:c,7114:d,7128:SPACE,7142:s,7156:u,7170:b,7184:RETURN,7500:c,7514:d,7528:SPACE,7542:\,7556:RETURN,7900:c,7914:d,7928:SPACE,7942:-,7956:RETURN

$(TB)/copy-many.msx2.ok: $(BIN)/mkdsk $(BUILD)/boot/bootsect.bin $(SYSFILES) tests/copy-many.msx2.out $(DOSTOOL)
	$(DOSTOOL) mkdir $(TB)
	$(DOSTOOL) rm $(TB)/copy-many.msx2.scr
	$(DOSTOOL) fill 6000 $(TB)/copy-many.bin 0x41
	$(BIN)/mkdsk -o $(TB)/copy-many.dsk -size 720 -boot $(BUILD)/boot/bootsect.bin -label MSXDOS $(SYSFILES) \
	    -n A.DSK $(TB)/copy-many.bin -n B.DSK $(TB)/copy-many.bin -n C.DSK $(TB)/copy-many.bin -d SUB $(TB)/copy-many.bin
	$(FMSXHEAD) -frames 8400 -ram 256k -msx2 -keys '$(COPYMANYKEYS)' -diska $(TB)/copy-many.dsk \
	    -dumpscreen $(TB)/copy-many.msx2.scr </dev/null >/dev/null 2>&1
	$(DOSTOOL) same $(TB)/copy-many.msx2.scr tests/copy-many.msx2.out
	$(DOSTOOL) cp tests/copy-many.msx2.out $@

# A file that is open cannot be created again, deleted or renamed
# (tests/openfile.c), and so COPY does not destroy the file it reads: 100000
# bytes, more than its buffer; copies that are among the files to copy stay
# (three files of 7000 bytes: they must not fit in the buffer together)
OPENFILEKEYS = 4000:o,4014:p,4028:e,4042:n,4056:f,4070:i,4084:l,4098:e,4112:RETURN,5000:c,5014:o,5028:p,5042:y,5056:SPACE,5070:b,5084:i,5098:g,5112:.,5126:d,5140:a,5154:t,5168:SPACE,5182:b,5196:i,5210:g,5224:.,5238:d,5252:a,5266:t,5280:RETURN,6000:c,6014:o,6028:p,6042:y,6056:SPACE,6070:SHIFT*8,6072:/,6084:SHIFT*8,6086:/,6098:.,6112:d,6126:a,6140:t,6154:SPACE,6168:x,6182:SHIFT*8,6184:8,6196:.,6210:SHIFT*8,6212:8,6224:RETURN,7300:d,7314:i,7328:r,7342:/,7356:w,7370:SPACE,7384:SHIFT*8,7386:8,7398:.,7412:d,7426:a,7440:t,7454:RETURN

$(TB)/OPENFILE.COM: tests/openfile.c $(YB)/lib_crt0.o $(YB)/lib_asmcall.o $(YB)/lib_printf.o $(YB)/lib_libc.o
	$(DOSTOOL) mkdir $(TB)
	$(ALEFC) $(YFLAGS) -c -o $(TB)/openfile.o tests/openfile.c
	$(ALEFC) $(YFLAGS) --org=0x100 -o $@ $(YB)/lib_crt0.o $(YB)/lib_asmcall.o $(TB)/openfile.o $(YB)/lib_printf.o $(YB)/lib_libc.o

$(TB)/open-file.msx2.ok: $(BIN)/mkdsk $(BUILD)/boot/bootsect.bin $(SYSFILES) $(TB)/OPENFILE.COM tests/open-file.msx2.out $(DOSTOOL)
	$(DOSTOOL) rm $(TB)/open-file.msx2.scr
	$(DOSTOOL) fill 7000 $(TB)/open-file.bin 0x41
	$(DOSTOOL) fill 100000 $(TB)/open-file-big.bin 0x42
	$(BIN)/mkdsk -o $(TB)/open-file.dsk -size 720 -boot $(BUILD)/boot/bootsect.bin -label MSXDOS $(SYSFILES) $(TB)/OPENFILE.COM \
	    -n OPEN.DAT $(TB)/open-file.bin -n BIG.DAT $(TB)/open-file-big.bin \
	    -n AA.DAT $(TB)/open-file.bin -n BB.DAT $(TB)/open-file.bin -n CC.DAT $(TB)/open-file.bin
	$(FMSXHEAD) -frames 7900 -ram 256k -msx2 -keys '$(OPENFILEKEYS)' -diska $(TB)/open-file.dsk \
	    -dumpscreen $(TB)/open-file.msx2.scr </dev/null >/dev/null 2>&1
	$(DOSTOOL) same $(TB)/open-file.msx2.scr tests/open-file.msx2.out
	$(DOSTOOL) cp tests/open-file.msx2.out $@

# A program that starts the DOS again by itself (tests/reboot.c), twice: the
# shell keeps no memory for the ones that never came back
SHELLRBTKEYS = 4000:r,4014:e,4028:b,4042:o,4056:o,4070:t,4084:RETURN,7800:r,7814:e,7828:b,7842:o,7856:o,7870:t,7884:RETURN,11600:m,11614:e,11628:m,11642:o,11656:r,11670:y,11684:RETURN,12600:s,12614:e,12628:t,12642:SPACE,12656:p,12670:r,12684:o,12698:g,12712:r,12726:a,12740:m,12754:RETURN

$(TB)/REBOOT.COM: tests/reboot.c $(YB)/lib_crt0.o $(YB)/lib_asmcall.o $(YB)/lib_libc.o
	$(DOSTOOL) mkdir $(TB)
	$(ALEFC) $(YFLAGS) -c -o $(TB)/reboot.o tests/reboot.c
	$(ALEFC) $(YFLAGS) --org=0x100 -o $@ $(YB)/lib_crt0.o $(YB)/lib_asmcall.o $(TB)/reboot.o $(YB)/lib_libc.o

$(TB)/shell-reboot.msx2.ok: $(BIN)/mkdsk $(BUILD)/boot/bootsect.bin $(SYSFILES) $(TB)/REBOOT.COM tests/shell-reboot.msx2.out $(DOSTOOL)
	$(DOSTOOL) rm $(TB)/shell-reboot.msx2.scr
	$(BIN)/mkdsk -o $(TB)/shell-reboot.dsk -size 720 -boot $(BUILD)/boot/bootsect.bin -label MSXDOS $(SYSFILES) $(TB)/REBOOT.COM
	$(FMSXHEAD) -frames 13400 -ram 256k -msx2 -keys '$(SHELLRBTKEYS)' -diska $(TB)/shell-reboot.dsk \
	    -dumpscreen $(TB)/shell-reboot.msx2.scr </dev/null >/dev/null 2>&1
	$(DOSTOOL) same $(TB)/shell-reboot.msx2.scr tests/shell-reboot.msx2.out
	$(DOSTOOL) cp tests/shell-reboot.msx2.out $@

# openMSX (V4b): the interfaces of disk that fMSX does not have.  The
# test machine (tests/openmsx: the Panasonic FS-A1FX with 256 KiB of
# mapper) needs the ROMs of the FS-A1FX, taken from the openMSX of the user;
# without them these tests are left out of make test.  Everything else of
# openMSX lives in build/openmsx (OPENMSX_HOME).

$(OMSX)/ready: tests/openmsx/msxdos_msx2p.xml tests/openmsx/msxdos_sunrise.xml $(OMSXROMS) $(DOSTOOL)
	$(DOSTOOL) mkdir $(OMSX)/share/machines $(OMSX)/share/extensions $(OMSX)/share/systemroms
	$(DOSTOOL) cp tests/openmsx/msxdos_msx2p.xml $(OMSX)/share/machines/msxdos_msx2p.xml
	$(DOSTOOL) cp tests/openmsx/msxdos_sunrise.xml $(OMSX)/share/extensions/msxdos_sunrise.xml
	$(DOSTOOL) fill 65536 $(OMSX)/share/extensions/blank64k.rom 0xFF
	$(foreach r,$(OMSXROMS),$(DOSTOOL) cp $(r) $(OMSX)/share/systemroms/$(notdir $(r));)
	$(DOSTOOL) cp tests/openmsx/msxdos_msx2p.xml $@

# The turbo R with a 1 MB external mapper: two mappers, both kept by the
# kernel; XDIR comes back to the prompt and MEMORY shows the external one
$(TB)/turbor-1mb.ok: $(OMSXTRROMS) $(BUILD)/msxdos.dsk tests/turbor-1mb.tcl tests/openmsx/steps.tcl tests/turbor-1mb.out $(DOSTOOL)
	$(DOSTOOL) mkdir $(TB) $(OMSX)/share/systemroms
	$(foreach r,$(OMSXTRROMS),$(DOSTOOL) cp $(r) $(OMSX)/share/systemroms/$(notdir $(r));)
	$(DOSTOOL) rm $(TB)/turbor-1mb.scr
	$(DOSTOOL) cp $(BUILD)/msxdos.dsk $(TB)/turbor-1mb.dsk
	OPENMSX_HOME=$(OMSX) $(DOSTOOL) run 300 $(OPENMSX) -machine Panasonic_FS-A1ST -ext ram1mb \
	    -diska $(TB)/turbor-1mb.dsk -script tests/turbor-1mb.tcl </dev/null >/dev/null 2>&1
	$(DOSTOOL) same $(TB)/turbor-1mb.scr tests/turbor-1mb.out
	$(DOSTOOL) cp tests/turbor-1mb.out $@

# SUNRISE.DRV: loaded by DEVICE=, the FAT16 disk of 32 MB gets drive C:,
# which is listed, gets a directory and two files, and is read back
$(TB)/sunrise-boot.dsk: $(BIN)/mkdsk $(BUILD)/boot/bootsect.bin $(SYSFILES) $(DRVB)/SUNRISE.DRV tests/files/sunrise/CONFIG.SYS
	$(DOSTOOL) mkdir $(TB)
	$(BIN)/mkdsk -o $@ -size 720 -boot $(BUILD)/boot/bootsect.bin -label MSXDOS $(SYSFILES) \
	    $(DRVB)/SUNRISE.DRV tests/files/sunrise/CONFIG.SYS

$(TB)/sunrise-hd0.dsk: $(BIN)/mkdsk tests/files/sunrise/HELLO.TXT
	$(DOSTOOL) mkdir $(TB)
	$(BIN)/mkdsk -o $@ -size 32768 -label IDEDISK tests/files/sunrise/HELLO.TXT

$(TB)/sunrise.ok: $(OMSX)/ready $(TB)/sunrise-boot.dsk $(TB)/sunrise-hd0.dsk tests/sunrise.tcl tests/sunrise.out $(DOSTOOL)
	$(DOSTOOL) rm $(TB)/sunrise.scr
	$(DOSTOOL) cp $(TB)/sunrise-hd0.dsk $(TB)/sunrise-hd.dsk
	$(OMSXRUN) -ext msxdos_sunrise -diska $(TB)/sunrise-boot.dsk -script tests/sunrise.tcl \
	    </dev/null >/dev/null 2>&1
	$(DOSTOOL) same $(TB)/sunrise.scr tests/sunrise.out
	$(DOSTOOL) fatcheck $(TB)/sunrise-hd.dsk
	$(DOSTOOL) cp tests/sunrise.out $@

# SUNRISE.DRV with a disk of 8300 MB: CALL FDISK makes two FAT16 partitions
# of 4 GB, which are C: and, by MAPDRV, D: after a reset (the script waits
# for the screen with tests/openmsx/steps.tcl)
$(TB)/sunrise-big-boot.dsk: $(BIN)/mkdsk $(BUILD)/boot/bootsect.bin $(SYSFILES) $(DRVB)/SUNRISE.DRV tests/files/sunrise/CONFIG.SYS $(XB)/MAPDRV.COM
	$(DOSTOOL) mkdir $(TB)
	$(BIN)/mkdsk -o $@ -size 720 -boot $(BUILD)/boot/bootsect.bin -label MSXDOS $(SYSFILES) \
	    $(DRVB)/SUNRISE.DRV tests/files/sunrise/CONFIG.SYS $(XB)/MAPDRV.COM

$(TB)/sunrise-big.ok: $(OMSX)/ready $(TB)/sunrise-big-boot.dsk tests/sunrise-big.tcl tests/openmsx/steps.tcl tests/sunrise-big.out $(DOSTOOL)
	$(DOSTOOL) rm $(TB)/sunrise-big.scr
	$(DOSTOOL) sparse 8300 $(TB)/sunrise-big-hd.dsk
	$(OMSXRUN) -ext msxdos_sunrise -diska $(TB)/sunrise-big-boot.dsk -script tests/sunrise-big.tcl \
	    </dev/null >/dev/null 2>&1
	$(DOSTOOL) same $(TB)/sunrise-big.scr tests/sunrise-big.out
	$(DOSTOOL) fatcheck $(TB)/sunrise-big-hd.dsk 1
	$(DOSTOOL) fatcheck $(TB)/sunrise-big-hd.dsk 2
	$(DOSTOOL) rm $(TB)/sunrise-big-hd.dsk
	$(DOSTOOL) cp tests/sunrise-big.out $@

# The boot firmware of the Sunrise IDE in its flash: the disk is the disk
# image, from which the system starts with no floppy in the drive
$(OMSX)/sunrise-fw: $(OMSX)/ready tests/openmsx/msxdos_sunrise_fw.xml $(FWB)/SUNRISE.ROM $(DOSTOOL)
	$(DOSTOOL) cp tests/openmsx/msxdos_sunrise_fw.xml $(OMSX)/share/extensions/msxdos_sunrise_fw.xml
	$(DOSTOOL) cp $(FWB)/SUNRISE.ROM $(OMSX)/share/extensions/msxdos_sunrise_fw.rom
	$(DOSTOOL) cp $(FWB)/SUNRISE.ROM $@

$(TB)/sunrise-boot.ok: $(OMSX)/sunrise-fw $(BIN)/mkdsk $(BUILD)/boot/bootsect.bin $(MBR) $(SYSFILES) $(DRVB)/SDMAPPER.DRV $(DRVB)/SUNRISE.DRV $(XB)/DRVINFO.COM tests/sunrise-boot.tcl tests/openmsx/steps.tcl tests/sunrise-boot.out $(DOSTOOL)
	$(DOSTOOL) mkdir $(TB)
	$(DOSTOOL) rm $(TB)/sunrise-boot.scr
	$(BIN)/mkdsk -o $(TB)/sunrise-boot-hd.img -part 64 -boot $(BUILD)/boot/bootsect.bin -mbr $(MBR) -label MSXDOS \
	    $(SYSFILES) $(DRVB)/SDMAPPER.DRV $(DRVB)/SUNRISE.DRV $(XB)/DRVINFO.COM
	$(OMSXRUN) -ext msxdos_sunrise_fw -script tests/sunrise-boot.tcl </dev/null >/dev/null 2>&1
	$(DOSTOOL) same $(TB)/sunrise-boot.scr tests/sunrise-boot.out
	$(DOSTOOL) fatcheck $(TB)/sunrise-boot-hd.img
	$(DOSTOOL) cp tests/sunrise-boot.out $@

# SDMAPPER.DRV (V4b) in the fMSX of the local fork, with the SD Mapper in
# slot 1: the MSX2 with 256 KiB, the boot floppy loads the driver with
# DEVICE=, and the cards are image files.
FMSXSDRUN = SDL_VIDEODRIVER=dummy SDL_AUDIODRIVER=dummy $(DOSTOOL) run 300 $(FMSXSD) \
            -nosound -nosync -msx2 -ram 256k -sdmapper 1

$(TB)/sdmapper-boot.dsk: $(BIN)/mkdsk $(BUILD)/boot/bootsect.bin $(SYSFILES) $(DRVB)/SDMAPPER.DRV tests/files/sdmapper/CONFIG.SYS $(XB)/MAPDRV.COM
	$(DOSTOOL) mkdir $(TB)
	$(BIN)/mkdsk -o $@ -size 720 -boot $(BUILD)/boot/bootsect.bin -label MSXDOS $(SYSFILES) \
	    $(DRVB)/SDMAPPER.DRV tests/files/sdmapper/CONFIG.SYS $(XB)/MAPDRV.COM

# card 1: FAT16 of 32 MB without partitions, card 2 missing; drive C: is
# written and read back
SDMKEYS = 3000:c,3014:o,3028:p,3042:y,3056:SPACE,3070:c,3084:o,3098:m,3112:m,3126:a,3140:n,3154:d,3168:.,3182:c,3196:o,3210:m,3224:SPACE,3238:c,3252:SHIFT*8,3254:;,3266:RETURN,3700:m,3714:d,3728:SPACE,3742:c,3756:SHIFT*8,3758:;,3770:s,3784:u,3798:b,3812:RETURN,4000:c,4014:o,4028:p,4042:y,4056:SPACE,4070:c,4084:o,4098:n,4112:f,4126:i,4140:g,4154:.,4168:s,4182:y,4196:s,4210:SPACE,4224:c,4238:SHIFT*8,4240:;,4252:s,4266:u,4280:b,4294:RETURN,4400:c,4414:l,4428:s,4442:RETURN,4500:d,4514:i,4528:r,4542:/,4556:w,4570:SPACE,4584:c,4598:SHIFT*8,4600:;,4612:RETURN,4900:t,4914:y,4928:p,4942:e,4956:SPACE,4970:c,4984:SHIFT*8,4986:;,4998:s,5012:u,5026:b,5040:\,5054:c,5068:o,5082:n,5096:f,5110:i,5124:g,5138:.,5152:s,5166:y,5180:s,5194:RETURN,5200:t,5214:y,5228:p,5242:e,5256:SPACE,5270:c,5284:SHIFT*8,5286:;,5298:h,5312:e,5326:l,5340:l,5354:o,5368:.,5382:t,5396:x,5410:t,5424:RETURN

$(TB)/sdmapper.ok: $(TB)/sdmapper-boot.dsk $(BIN)/mkdsk tests/files/sunrise/HELLO.TXT tests/sdmapper.out $(DOSTOOL)
	$(DOSTOOL) rm $(TB)/sdmapper.scr
	$(BIN)/mkdsk -o $(TB)/sdmapper-card1.img -size 32768 -label SDCARD1 tests/files/sunrise/HELLO.TXT
	$(FMSXSDRUN) -frames 5600 -keys '$(SDMKEYS)' -diska $(TB)/sdmapper-boot.dsk \
	    -sdcard $(TB)/sdmapper-card1.img -dumpscreen $(TB)/sdmapper.scr </dev/null >/dev/null 2>&1
	$(DOSTOOL) same $(TB)/sdmapper.scr tests/sdmapper.out
	$(DOSTOOL) fatcheck $(TB)/sdmapper-card1.img
	$(DOSTOOL) cp tests/sdmapper.out $@

# card 2 of 8300 MB, empty: CALL FDISK makes two FAT16 partitions of 4 GB;
# in the next boot D: is the first, and MAPDRV gives E: the second, which
# begins past 4 GB (sector 800002h); both get files
SDMBIGKEYS1 = 3000:b,3014:a,3028:s,3042:i,3056:c,3070:RETURN,3400:c,3414:a,3428:l,3442:l,3456:SPACE,3470:f,3484:d,3498:i,3512:s,3526:k,3540:RETURN,4200:1,4800:2,5200:t,5400:t,5600:a,6000:a,6400:w,6800:y
SDMBIGKEYS2 = 3000:m,3014:a,3028:p,3042:d,3056:r,3070:v,3084:SPACE,3098:e,3112:SHIFT*8,3114:;,3126:SPACE,3140:2,3154:SPACE,3168:2,3182:SPACE,3196:3,3210:-,3224:2,3238:SHIFT*8,3240:;,3252:1,3266:5,3280:RETURN,3400:c,3414:o,3428:p,3442:y,3456:SPACE,3470:c,3484:o,3498:m,3512:m,3526:a,3540:n,3554:d,3568:.,3582:c,3596:o,3610:m,3624:SPACE,3638:d,3652:SHIFT*8,3654:;,3666:RETURN,4300:c,4314:o,4328:p,4342:y,4356:SPACE,4370:c,4384:o,4398:m,4412:m,4426:a,4440:n,4454:d,4468:.,4482:c,4496:o,4510:m,4524:SPACE,4538:e,4552:SHIFT*8,4554:;,4566:RETURN,5200:c,5214:o,5228:p,5242:y,5256:SPACE,5270:c,5284:o,5298:n,5312:f,5326:i,5340:g,5354:.,5368:s,5382:y,5396:s,5410:SPACE,5424:e,5438:SHIFT*8,5440:;,5452:RETURN,5700:c,5714:l,5728:s,5742:RETURN,5800:d,5814:i,5828:r,5842:/,5856:w,5870:SPACE,5884:d,5898:SHIFT*8,5900:;,5912:RETURN,6300:d,6314:i,6328:r,6342:/,6356:w,6370:SPACE,6384:e,6398:SHIFT*8,6400:;,6412:RETURN,6800:t,6814:y,6828:p,6842:e,6856:SPACE,6870:e,6884:SHIFT*8,6886:;,6898:c,6912:o,6926:n,6940:f,6954:i,6968:g,6982:.,6996:s,7010:y,7024:s,7038:RETURN

$(TB)/sdmapper-big.ok: $(TB)/sdmapper-boot.dsk $(BIN)/mkdsk tests/files/sunrise/HELLO.TXT tests/sdmapper-big.out $(DOSTOOL)
	$(DOSTOOL) rm $(TB)/sdmapper-big.scr
	$(BIN)/mkdsk -o $(TB)/sdmapper-big1.img -size 32768 -label SDCARD1 tests/files/sunrise/HELLO.TXT
	$(DOSTOOL) sparse 8300 $(TB)/sdmapper-big2.img
	$(FMSXSDRUN) -frames 10500 -keys '$(SDMBIGKEYS1)' -diska $(TB)/sdmapper-boot.dsk \
	    -sdcard $(TB)/sdmapper-big1.img -sdcard $(TB)/sdmapper-big2.img </dev/null >/dev/null 2>&1
	$(FMSXSDRUN) -frames 7300 -keys '$(SDMBIGKEYS2)' -diska $(TB)/sdmapper-boot.dsk \
	    -sdcard $(TB)/sdmapper-big1.img -sdcard $(TB)/sdmapper-big2.img \
	    -dumpscreen $(TB)/sdmapper-big.scr </dev/null >/dev/null 2>&1
	$(DOSTOOL) same $(TB)/sdmapper-big.scr tests/sdmapper-big.out
	$(DOSTOOL) fatcheck $(TB)/sdmapper-big2.img 1
	$(DOSTOOL) fatcheck $(TB)/sdmapper-big2.img 2
	$(DOSTOOL) rm $(TB)/sdmapper-big2.img
	$(DOSTOOL) cp tests/sdmapper-big.out $@

# CHKDSK /F on a card written by a PC, with VFAT long names in the root and
# in a directory: they are not volume names, and the card stays as it was
CHKLFNKEYS = 3000:c,3014:h,3028:k,3042:d,3056:s,3070:k,3084:SPACE,3098:c,3112:SHIFT*8,3114:;,3126:SPACE,3140:/,3154:f,3168:RETURN

$(TB)/chkdsk-lfn.ok: $(BIN)/mkdsk $(BUILD)/boot/bootsect.bin $(SYSFILES) $(DRVB)/SDMAPPER.DRV $(XB)/CHKDSK.COM tests/files/sdmapper/CONFIG.SYS tests/files/sunrise/HELLO.TXT tests/chkdsk-lfn.out $(DOSTOOL)
	$(DOSTOOL) mkdir $(TB)
	$(DOSTOOL) rm $(TB)/chkdsk-lfn.scr
	$(BIN)/mkdsk -o $(TB)/chkdsk-lfn.dsk -size 720 -boot $(BUILD)/boot/bootsect.bin -label MSXDOS $(SYSFILES) \
	    $(DRVB)/SDMAPPER.DRV $(XB)/CHKDSK.COM tests/files/sdmapper/CONFIG.SYS
	$(BIN)/mkdsk -o $(TB)/chkdsk-lfn-pc.img -size 32768 -label PCDISK \
	    -lfn "A long name from a PC.txt" -n ALONGN~1.TXT tests/files/sunrise/HELLO.TXT \
	    -d SUB -lfn "Another long name.txt" -n ANOTHE~1.TXT tests/files/sunrise/HELLO.TXT
	$(DOSTOOL) cp $(TB)/chkdsk-lfn-pc.img $(TB)/chkdsk-lfn-card.img
	$(FMSXSDRUN) -frames 5500 -keys '$(CHKLFNKEYS)' -diska $(TB)/chkdsk-lfn.dsk \
	    -sdcard $(TB)/chkdsk-lfn-card.img -dumpscreen $(TB)/chkdsk-lfn.scr </dev/null >/dev/null 2>&1
	$(DOSTOOL) same $(TB)/chkdsk-lfn.scr tests/chkdsk-lfn.out
	$(DOSTOOL) same $(TB)/chkdsk-lfn-card.img $(TB)/chkdsk-lfn-pc.img
	$(DOSTOOL) cp tests/chkdsk-lfn.out $@

# A file of 2600 MB on a card of 4 GB: it goes past 2 GB and past 32768
# clusters (tests/bigfile.c), and _GETCLUS takes the clusters of the upper
# half of the card
BIGFILEKEYS = 3000:b,3014:i,3028:g,3042:f,3056:i,3070:l,3084:e,3098:RETURN

$(TB)/BIGFILE.COM: tests/bigfile.c $(YB)/lib_crt0.o $(YB)/lib_asmcall.o $(YB)/lib_printf.o $(YB)/lib_libc.o
	$(DOSTOOL) mkdir $(TB)
	$(ALEFC) $(YFLAGS) -c -o $(TB)/bigfile.o tests/bigfile.c
	$(ALEFC) $(YFLAGS) --org=0x100 -o $@ $(YB)/lib_crt0.o $(YB)/lib_asmcall.o $(TB)/bigfile.o $(YB)/lib_printf.o $(YB)/lib_libc.o

$(TB)/big-file.ok: $(BIN)/mkdsk $(BUILD)/boot/bootsect.bin $(SYSFILES) $(DRVB)/SDMAPPER.DRV $(TB)/BIGFILE.COM tests/files/sdmapper/CONFIG.SYS tests/big-file.out $(DOSTOOL)
	$(DOSTOOL) rm $(TB)/big-file.scr
	$(BIN)/mkdsk -o $(TB)/big-file.dsk -size 720 -boot $(BUILD)/boot/bootsect.bin -label MSXDOS $(SYSFILES) \
	    $(DRVB)/SDMAPPER.DRV $(TB)/BIGFILE.COM tests/files/sdmapper/CONFIG.SYS
	$(BIN)/mkdsk -o $(TB)/big-file.img -part 4095 -hole BIG.DAT 2600
	$(FMSXSDRUN) -frames 20000 -keys '$(BIGFILEKEYS)' -diska $(TB)/big-file.dsk \
	    -sdcard $(TB)/big-file.img -dumpscreen $(TB)/big-file.scr </dev/null >/dev/null 2>&1
	$(DOSTOOL) same $(TB)/big-file.scr tests/big-file.out
	$(DOSTOOL) fatcheck $(TB)/big-file.img
	$(DOSTOOL) rm $(TB)/big-file.img
	$(DOSTOOL) cp tests/big-file.out $@

# Reading FAT32 on a card: tests/fat32rd.c reads files,
# directories and FCBs with clusters above FFFFh and a root directory of more
# than one cluster (fat32-read), and a file of more than 2 GB and of more than
# 65536 clusters (fat32-big); fat32-far is a volume of more than 8 GB, where
# a sector is also written back as it was. At the end the card must be the
# same, byte by byte.
FAT32KEYS_read = 3000:f,3014:a,3028:t,3042:3,3056:2,3070:r,3084:d,3098:RETURN
FAT32KEYS_big = 3000:f,3014:a,3028:t,3042:3,3056:2,3070:r,3084:d,3098:SPACE,3112:b,3126:i,3140:g,3154:RETURN
FAT32KEYS_far = 3000:f,3014:r,3028:e,3042:e,3056:SPACE,3070:c,3084:SHIFT*8,3086:;,3098:RETURN,3398:f,3412:a,3426:t,3440:3,3454:2,3468:r,3482:d,3496:SPACE,3510:f,3524:a,3538:r,3552:RETURN
FAT32FRAMES_read = 9000
FAT32FRAMES_big = 16000
FAT32FRAMES_far = 5400
FAT32IMG_read = -clus 1 -part32 300 -label CARD -n NEAR.MD README.md \
         $(foreach n,A B C D E F G H I J K L M N O,-n $(n).TXT NOTICE) \
         -at 131064 -d HIGH README.md $(BUILD)/command/COMMAND.COM
FAT32IMG_big = -clus 64 -part32 3000 -hole BIG.BIN 2100 README.md
FAT32IMG_far = -part32 20000 README.md -at 1200000 -d FAR README.md NOTICE

# Writing: tests/fat32wr.c, and fatcheck finds no error in the card at the
# end. fat32-files has chains across cluster FFFFh, fat32-fat1 is the same
# with only the second FAT active and a wrong FSInfo, fat32-dirs has a root
# directory that grows, fat32-full fills the disk, and fat32-huge has a file
# of 4 GB - 1.  In fat32-shell the shell copies, moves and deletes beyond
# 8 GB, fat32-mount has there a disk image that is the drive E:, and
# fat32-undel recovers files, one of them with a name that is in use.
FAT32WRKEYS_huge = 3000:f,3014:a,3028:t,3042:3,3056:2,3070:w,3084:r,3098:SPACE,3112:h,3126:u,3140:g,3154:e,3168:RETURN
FAT32WRKEYS_shell = 3000:c,3014:SHIFT*8,3016:;,3028:RETURN,3328:c,3342:o,3356:p,3370:y,3384:SPACE,3398:a,3412:SHIFT*8,3414:;,3426:c,3440:o,3454:m,3468:m,3482:a,3496:n,3510:d,3524:.,3538:c,3552:o,3566:m,3580:SPACE,3594:f,3608:a,3622:r,3636:RETURN,4600:m,4614:d,4628:SPACE,4642:n,4656:e,4670:w,4684:RETURN,4900:m,4914:o,4928:v,4942:e,4956:SPACE,4970:f,4984:a,4998:r,5012:\,5026:c,5040:o,5054:m,5068:m,5082:a,5096:n,5110:d,5124:.,5138:c,5152:o,5166:m,5180:SPACE,5194:n,5208:e,5222:w,5236:RETURN,5500:r,5514:e,5528:n,5542:SPACE,5556:r,5570:e,5584:a,5598:d,5612:m,5626:e,5640:.,5654:m,5668:d,5682:SPACE,5696:x,5710:.,5724:t,5738:x,5752:t,5766:RETURN,6000:d,6014:e,6028:l,6042:SPACE,6056:f,6070:a,6084:r,6098:\,6112:n,6126:o,6140:t,6154:i,6168:c,6182:e,6196:RETURN,6500:r,6514:d,6528:SPACE,6542:f,6556:a,6570:r,6584:RETURN,6900:a,6914:t,6928:t,6942:r,6956:i,6970:b,6984:SPACE,6998:SHIFT*8,7000:=,7012:r,7026:SPACE,7040:x,7054:.,7068:t,7082:x,7096:t,7110:RETURN,7600:d,7614:i,7628:r,7642:/,7656:w,7670:RETURN,8000:d,8014:i,8028:r,8042:/,8056:w,8070:SPACE,8084:n,8098:e,8112:w,8126:RETURN
FAT32WRKEYS_mount = 3000:m,3014:a,3028:p,3042:d,3056:r,3070:v,3084:SPACE,3098:e,3112:SHIFT*8,3114:;,3126:SPACE,3140:c,3154:SHIFT*8,3156:;,3168:\,3182:f,3196:a,3210:r,3224:\,3238:f,3252:a,3266:t,3280:3,3294:2,3308:m,3322:.,3336:d,3350:s,3364:k,3378:RETURN,3700:c,3714:o,3728:p,3742:y,3756:SPACE,3770:a,3784:SHIFT*8,3786:;,3798:c,3812:o,3826:m,3840:m,3854:a,3868:n,3882:d,3896:.,3910:c,3924:o,3938:m,3952:SPACE,3966:e,3980:SHIFT*8,3982:;,3994:RETURN,5000:d,5014:e,5028:l,5042:SPACE,5056:c,5070:SHIFT*8,5072:;,5084:\,5098:f,5112:a,5126:r,5140:\,5154:f,5168:a,5182:t,5196:3,5210:2,5224:m,5238:.,5252:d,5266:s,5280:k,5294:RETURN,5600:d,5614:e,5628:l,5642:SPACE,5656:e,5670:SHIFT*8,5672:;,5684:n,5698:o,5712:t,5726:i,5740:c,5754:e,5768:RETURN,6100:d,6114:i,6128:r,6142:SPACE,6156:e,6170:SHIFT*8,6172:;,6184:RETURN
FAT32WRKEYS_undel = 3000:c,3014:SHIFT*8,3016:;,3028:RETURN,3328:d,3342:e,3356:l,3370:SPACE,3384:n,3398:o,3412:t,3426:i,3440:c,3454:e,3468:RETURN,3600:d,3614:e,3628:l,3642:SPACE,3656:s,3670:m,3684:a,3698:l,3712:l,3726:.,3740:t,3754:x,3768:t,3782:RETURN,4100:d,4114:e,4128:l,4142:SPACE,4156:s,4170:u,4184:b,4198:\,4212:r,4226:e,4240:a,4254:d,4268:m,4282:e,4296:.,4310:m,4324:d,4338:RETURN,4700:r,4714:d,4728:SPACE,4742:s,4756:u,4770:b,4784:RETURN,5100:c,5114:o,5128:p,5142:y,5156:SPACE,5170:a,5184:SHIFT*8,5186:;,5198:c,5212:o,5226:n,5240:f,5254:i,5268:g,5282:.,5296:s,5310:y,5324:s,5338:SPACE,5352:s,5366:m,5380:a,5394:l,5408:l,5422:.,5436:t,5450:x,5464:t,5478:RETURN,6000:a,6014:SHIFT*8,6016:;,6028:u,6042:n,6056:d,6070:e,6084:l,6098:SPACE,6112:c,6126:SHIFT*8,6128:;,6140:SHIFT*8,6142:8,6154:.,6168:SHIFT*8,6170:8,6182:RETURN,8000:a,8014:SHIFT*8,8016:;,8028:u,8042:n,8056:d,8070:e,8084:l,8098:SPACE,8112:s,8126:u,8140:b,8154:RETURN,10000:d,10014:i,10028:r,10042:SPACE,10056:s,10070:u,10084:b,10098:RETURN,10500:t,10514:y,10528:p,10542:e,10556:SPACE,10570:f,10584:i,10598:l,10612:e,10626:0,10640:0,10654:0,10668:1,10682:.,10696:u,10710:d,10724:l,10738:RETURN
FAT32WRKEYS_files = 3000:f,3014:a,3028:t,3042:3,3056:2,3070:w,3084:r,3098:SPACE,3112:f,3126:i,3140:l,3154:e,3168:s,3182:RETURN
FAT32WRKEYS_dirs = 3000:f,3014:a,3028:t,3042:3,3056:2,3070:w,3084:r,3098:SPACE,3112:d,3126:i,3140:r,3154:s,3168:RETURN
FAT32WRKEYS_full = 3000:f,3014:a,3028:t,3042:3,3056:2,3070:w,3084:r,3098:SPACE,3112:f,3126:u,3140:l,3154:l,3168:RETURN
FAT32WRKEYS_fat1 = $(FAT32WRKEYS_files)
FAT32WRFRAMES_files = 14000
FAT32WRFRAMES_fat1 = 14000
FAT32WRFRAMES_dirs = 12000
FAT32WRFRAMES_full = 20000
FAT32WRFRAMES_huge = 60000
FAT32WRFRAMES_shell = 8800
FAT32WRFRAMES_mount = 7200
FAT32WRFRAMES_undel = 12000
FAT32WRIMG_files = -clus 1 -part32 300 -at 65500 README.md
FAT32WRIMG_fat1 = -badinfo -fat1 $(FAT32WRIMG_files)
FAT32WRIMG_dirs = -clus 1 -part32 300 README.md
FAT32WRIMG_full = -clus 1 -part32 40 -hole BIG.BIN 39 README.md
FAT32WRIMG_huge = -clus 64 -part32 5000 -hole BIG.DAT 4095
FAT32WRIMG_mount = -part32 20000 -at 1200000 -d FAR $(TB)/FAT32M.DSK
FAT32WRIMG_undel = -clus 1 -part32 300 -at 65500 NOTICE -n SMALL.TXT tests/files/fat32/SMALL.TXT -d SUB README.md
FAT32WRIMG_shell = -part32 20000 -label CARD README.md -at 1200000 -d FAR NOTICE

$(TB)/FAT32WR.COM: tests/fat32wr.c $(YB)/lib_crt0.o $(YB)/lib_asmcall.o $(YB)/lib_printf.o $(YB)/lib_libc.o
	$(DOSTOOL) mkdir $(TB)
	$(ALEFC) $(YFLAGS) -c -o $(TB)/fat32wr.o tests/fat32wr.c
	$(ALEFC) $(YFLAGS) --org=0x100 -o $@ $(YB)/lib_crt0.o $(YB)/lib_asmcall.o $(TB)/fat32wr.o $(YB)/lib_printf.o $(YB)/lib_libc.o

FAT32WRTESTS = $(foreach t,$(FAT32WRNAMES),$(TB)/fat32-$(t).ok)
$(FAT32WRTESTS): $(TB)/fat32-%.ok: tests/fat32-%.out $(TB)/fat32wr.dsk $(TB)/FAT32M.DSK $(DOSTOOL) tests/files/fat32/SMALL.TXT NOTICE README.md
	$(DOSTOOL) rm $(TB)/fat32-$*.scr
	$(DOSTOOL) cp $(TB)/fat32wr.dsk $(TB)/fat32-$*.dsk
	$(BIN)/mkdsk -o $(TB)/fat32-$*.img $(FAT32WRIMG_$*)
	$(FMSXSDRUN) -frames $(FAT32WRFRAMES_$*) -keys '$(FAT32WRKEYS_$*)' -diska $(TB)/fat32-$*.dsk \
	    -sdcard $(TB)/fat32-$*.img -dumpscreen $(TB)/fat32-$*.scr </dev/null >/dev/null 2>&1
	$(DOSTOOL) same $(TB)/fat32-$*.scr tests/fat32-$*.out
	$(DOSTOOL) fatcheck $(TB)/fat32-$*.img
	$(DOSTOOL) rm $(TB)/fat32-$*.img
	$(DOSTOOL) cp tests/fat32-$*.out $@

# The disk tools on a FAT32 card, from the install floppy: FORMAT /Q and
# DELALL, with a CHKDSK of the result; CHKDSK /F of a volume that has all it
# can correct (dostool fatbreak), where the two files that share clusters are
# deleted then, and again; and those that look at the clusters or at the free
# space of a volume of 20 GB (CONCLUS, VSFT, XCOPY, XDIR, @DISKFREE...).  The
# card has no errors at the end.
FAT32TLKEYS_format = 3000:f,3014:o,3028:r,3042:m,3056:a,3070:t,3084:SPACE,3098:c,3112:SHIFT*8,3114:;,3126:SPACE,3140:/,3154:q,3168:/,3182:x,3196:RETURN,3400:y,4300:c,4314:o,4328:p,4342:y,4356:SPACE,4370:SHIFT*8,4372:8,4384:.,4398:c,4412:o,4426:m,4440:SPACE,4454:c,4468:SHIFT*8,4470:;,4482:RETURN,5700:c,5714:h,5728:k,5742:d,5756:s,5770:k,5784:SPACE,5798:c,5812:SHIFT*8,5814:;,5826:RETURN
FAT32TLFRAMES_format = 8000
FAT32TLIMG_format = -clus 1 -part32 64 NOTICE README.md -d SUB README.md NOTICE
FAT32TLKEYS_bad = 3000:c,3014:h,3028:k,3042:d,3056:s,3070:k,3084:SPACE,3098:c,3112:SHIFT*8,3114:;,3126:SPACE,3140:/,3154:f,3168:RETURN,4900:y,5900:d,5914:e,5928:l,5942:SPACE,5956:c,5970:SHIFT*8,5972:;,5984:f,5998:4,6012:.,6026:t,6040:x,6054:t,6068:RETURN,6200:d,6214:e,6228:l,6242:SPACE,6256:c,6270:SHIFT*8,6272:;,6284:f,6298:5,6312:.,6326:t,6340:x,6354:t,6368:RETURN,6600:c,6614:h,6628:k,6642:d,6656:s,6670:k,6684:SPACE,6698:c,6712:SHIFT*8,6714:;,6726:SPACE,6740:/,6754:f,6768:RETURN
FAT32TLFRAMES_bad = 8900
FAT32TLIMG_bad = -clus 1 -part32 64 $(foreach n,1 2 3 4 5 6,-n F$(n).TXT NOTICE) -d SUB README.md -d BADDIR NOTICE
FAT32TLKEYS_delall = 3000:d,3014:e,3028:l,3042:a,3056:l,3070:l,3084:SPACE,3098:c,3112:SHIFT*8,3114:;,3126:RETURN,3500:y,4400:c,4414:o,4428:p,4442:y,4456:SPACE,4470:SHIFT*8,4472:8,4484:.,4498:c,4512:o,4526:m,4540:SPACE,4554:c,4568:SHIFT*8,4570:;,4582:RETURN,5800:c,5814:h,5828:k,5842:d,5856:s,5870:k,5884:SPACE,5898:c,5912:SHIFT*8,5914:;,5926:RETURN
FAT32TLFRAMES_delall = 8000
FAT32TLIMG_delall = $(FAT32TLIMG_format)
FAT32TLKEYS_tools = 3000:e,3014:c,3028:h,3042:o,3056:SPACE,3070:SHIFT*8,3072:5,3084:SHIFT*8,3086:2,3098:d,3112:i,3126:s,3140:k,3154:t,3168:o,3182:t,3196:a,3210:l,3224:[,3238:c,3252:SHIFT*8,3254:;,3266:b,3280:],3294:SHIFT*8,3296:5,3308:SPACE,3322:SHIFT*8,3324:5,3336:SHIFT*8,3338:2,3350:d,3364:i,3378:s,3392:k,3406:f,3420:r,3434:e,3448:e,3462:[,3476:c,3490:SHIFT*8,3492:;,3504:k,3518:],3532:SHIFT*8,3534:5,3546:RETURN,4100:e,4114:c,4128:h,4142:o,4156:SPACE,4170:SHIFT*8,4172:5,4184:SHIFT*8,4186:2,4198:d,4212:i,4226:s,4240:k,4254:u,4268:s,4282:e,4296:d,4310:[,4324:c,4338:SHIFT*8,4340:;,4352:b,4366:],4380:SHIFT*8,4382:5,4394:SPACE,4408:SHIFT*8,4410:5,4422:SHIFT*8,4424:2,4436:d,4450:i,4464:s,4478:k,4492:f,4506:r,4520:e,4534:e,4548:[,4562:a,4576:SHIFT*8,4578:;,4590:b,4604:],4618:SHIFT*8,4620:5,4632:RETURN,5200:c,5214:o,5228:n,5242:c,5256:l,5270:u,5284:s,5298:SPACE,5312:c,5326:SHIFT*8,5328:;,5340:\,5354:f,5368:a,5382:r,5396:\,5410:n,5424:o,5438:t,5452:i,5466:c,5480:e,5494:RETURN,6100:v,6114:s,6128:f,6142:t,6156:SPACE,6170:c,6184:SHIFT*8,6186:;,6198:RETURN,6650:x,6664:c,6678:o,6692:p,6706:y,6720:SPACE,6734:c,6748:SHIFT*8,6750:;,6762:f,6776:a,6790:r,6804:SPACE,6818:a,6832:SHIFT*8,6834:;,6846:RETURN,7800:x,7814:d,7828:i,7842:r,7856:SPACE,7870:c,7884:SHIFT*8,7886:;,7898:f,7912:a,7926:r,7940:RETURN
FAT32TLFRAMES_tools = 8700
FAT32TLIMG_tools = -part32 20000 README.md -at 1200000 -d FAR README.md NOTICE

FAT32TLTESTS = $(foreach t,$(FAT32TLNAMES),$(TB)/fat32-$(t).ok)
$(FAT32TLTESTS): $(TB)/fat32-%.ok: tests/fat32-%.out $(BUILD)/install.dsk $(BIN)/mkdsk $(DOSTOOL) NOTICE README.md
	$(DOSTOOL) mkdir $(TB)
	$(DOSTOOL) rm $(TB)/fat32-$*.scr
	$(DOSTOOL) cp $(BUILD)/install.dsk $(TB)/fat32-$*.dsk
	$(BIN)/mkdsk -o $(TB)/fat32-$*.img $(FAT32TLIMG_$*)
	$(if $(filter bad,$*),$(DOSTOOL) fatbreak $(TB)/fat32-$*.img)
	$(FMSXSDRUN) -frames $(FAT32TLFRAMES_$*) -keys '$(FAT32TLKEYS_$*)' -diska $(TB)/fat32-$*.dsk \
	    -sdcard $(TB)/fat32-$*.img -dumpscreen $(TB)/fat32-$*.scr </dev/null >/dev/null 2>&1
	$(DOSTOOL) same $(TB)/fat32-$*.scr tests/fat32-$*.out
	$(DOSTOOL) fatcheck $(TB)/fat32-$*.img
	$(DOSTOOL) rm $(TB)/fat32-$*.img
	$(DOSTOOL) cp tests/fat32-$*.out $@

$(TB)/fat32wr.dsk: $(BIN)/mkdsk $(BUILD)/boot/bootsect.bin $(SYSFILES) $(DRVB)/SDMAPPER.DRV $(TB)/FAT32WR.COM $(XB)/UNDEL.COM tests/files/sdmapper/CONFIG.SYS
	$(BIN)/mkdsk -o $@ -size 720 -boot $(BUILD)/boot/bootsect.bin -label MSXDOS $(SYSFILES) \
	    $(DRVB)/SDMAPPER.DRV $(TB)/FAT32WR.COM $(XB)/UNDEL.COM tests/files/sdmapper/CONFIG.SYS

$(TB)/FAT32M.DSK: $(BIN)/mkdsk NOTICE
	$(DOSTOOL) mkdir $(TB)
	$(BIN)/mkdsk -o $@ -size 720 -label DISK NOTICE

$(TB)/FAT32RD.COM: tests/fat32rd.c $(YB)/lib_crt0.o $(YB)/lib_asmcall.o $(YB)/lib_printf.o $(YB)/lib_libc.o
	$(DOSTOOL) mkdir $(TB)
	$(ALEFC) $(YFLAGS) -c -o $(TB)/fat32rd.o tests/fat32rd.c
	$(ALEFC) $(YFLAGS) --org=0x100 -o $@ $(YB)/lib_crt0.o $(YB)/lib_asmcall.o $(TB)/fat32rd.o $(YB)/lib_printf.o $(YB)/lib_libc.o

$(TB)/fat32rd.dsk: $(BIN)/mkdsk $(BUILD)/boot/bootsect.bin $(SYSFILES) $(DRVB)/SDMAPPER.DRV $(TB)/FAT32RD.COM tests/files/sdmapper/CONFIG.SYS README.md
	$(BIN)/mkdsk -o $@ -size 720 -boot $(BUILD)/boot/bootsect.bin -label MSXDOS $(SYSFILES) \
	    $(DRVB)/SDMAPPER.DRV $(TB)/FAT32RD.COM tests/files/sdmapper/CONFIG.SYS README.md

$(TB)/fat32-%.ok: tests/fat32-%.out $(TB)/fat32rd.dsk $(DOSTOOL) NOTICE README.md
	$(DOSTOOL) rm $(TB)/fat32-$*.scr
	$(BIN)/mkdsk -o $(TB)/fat32-$*.img $(FAT32IMG_$*)
	$(BIN)/mkdsk -o $(TB)/fat32-$*.pc $(FAT32IMG_$*)
	$(FMSXSDRUN) -frames $(FAT32FRAMES_$*) -keys '$(FAT32KEYS_$*)' -diska $(TB)/fat32rd.dsk \
	    -sdcard $(TB)/fat32-$*.img -dumpscreen $(TB)/fat32-$*.scr </dev/null >/dev/null 2>&1
	$(DOSTOOL) same $(TB)/fat32-$*.scr tests/fat32-$*.out
	$(DOSTOOL) same $(TB)/fat32-$*.img $(TB)/fat32-$*.pc
	$(DOSTOOL) rm $(TB)/fat32-$*.img $(TB)/fat32-$*.pc
	$(DOSTOOL) cp tests/fat32-$*.out $@

# The boot firmware of the SD Mapper (SDMAPPERv1.ROM in slot 1): card 1 is a
# copy of the disk image, card 2 a FAT16 disk of 32 MB; with no floppy in
# the drive the system starts from card 1, which is C:, and card 2 is D:
SDMBOOTKEYS = 3000:c,3014:l,3028:s,3042:RETURN,3100:d,3114:r,3128:v,3142:i,3156:n,3170:f,3184:o,3198:RETURN,3700:c,3714:o,3728:p,3742:y,3756:SPACE,3770:c,3784:o,3798:m,3812:m,3826:a,3840:n,3854:d,3868:.,3882:c,3896:o,3910:m,3924:SPACE,3938:d,3952:SHIFT*8,3954:;,3966:RETURN,4500:d,4514:i,4528:r,4542:/,4556:w,4570:SPACE,4584:d,4598:SHIFT*8,4600:;,4612:RETURN,4900:t,4914:y,4928:p,4942:e,4956:SPACE,4970:d,4984:SHIFT*8,4986:;,4998:h,5012:e,5026:l,5040:l,5054:o,5068:.,5082:t,5096:x,5110:t,5124:RETURN

$(TB)/sdmapper-boot.ok: $(FWB)/SDMAPPERv1.ROM $(BIN)/mkdsk $(BUILD)/boot/bootsect.bin $(MBR) $(SYSFILES) $(DRVB)/SDMAPPER.DRV $(DRVB)/SUNRISE.DRV $(XB)/DRVINFO.COM tests/files/sunrise/HELLO.TXT tests/sdmapper-boot.out $(DOSTOOL)
	$(DOSTOOL) rm $(TB)/sdmapper-boot.scr
	$(BIN)/mkdsk -o $(TB)/sdmapper-boot1.img -part 64 -boot $(BUILD)/boot/bootsect.bin -mbr $(MBR) -label MSXDOS \
	    $(SYSFILES) $(DRVB)/SDMAPPER.DRV $(DRVB)/SUNRISE.DRV $(XB)/DRVINFO.COM
	$(BIN)/mkdsk -o $(TB)/sdmapper-boot2.img -size 32768 -label CARD2 tests/files/sunrise/HELLO.TXT
	$(FMSXSDRUN) -frames 5300 -keys '$(SDMBOOTKEYS)' -rom 5 $(FWB)/SDMAPPERv1.ROM \
	    -sdcard $(TB)/sdmapper-boot1.img -sdcard $(TB)/sdmapper-boot2.img \
	    -dumpscreen $(TB)/sdmapper-boot.scr </dev/null >/dev/null 2>&1
	$(DOSTOOL) same $(TB)/sdmapper-boot.scr tests/sdmapper-boot.out
	$(DOSTOOL) fatcheck $(TB)/sdmapper-boot1.img
	$(DOSTOOL) fatcheck $(TB)/sdmapper-boot2.img
	$(DOSTOOL) cp tests/sdmapper-boot.out $@

# The SD Mapper with its RAM switch on (Mapper mode: an expander, its mapper
# of 512 KiB in subslot 3) in an MSX1 of 64 KiB with no disk ROM: the
# firmware starts the complete system from the card, A:, in that mapper.
# cart: the BIOS took the mapper of the cartridge for pages 2 and 3;
# internal (-sdmlate): it kept its own RAM, which the firmware leaves for
# the mapper at the boot
SDMMSX1RUN = SDL_VIDEODRIVER=dummy SDL_AUDIODRIVER=dummy $(DOSTOOL) run 300 $(FMSXSD) \
             -nosound -nosync -msx1 -ram 64k -nodiskrom -sdmapper 1 -sdmram
SDMMSX1FLAGS_cart =
SDMMSX1FLAGS_internal = -sdmlate
SDMMSX1KEYS = 2800:m,2814:e,2828:m,2842:RETURN,3100:d,3114:i,3128:r,3142:/,3156:w,3170:RETURN

$(TB)/sdmapper-msx1-%.ok: $(FWB)/SDMAPPERv1.ROM $(BIN)/mkdsk $(BUILD)/boot/bootsect.bin $(MBR) $(SYSFILES) $(DRVB)/SDMAPPER.DRV tests/sdmapper-msx1-%.out $(DOSTOOL)
	$(DOSTOOL) rm $(TB)/sdmapper-msx1-$*.scr
	$(BIN)/mkdsk -o $(TB)/sdmapper-msx1-$*.img -part 64 -boot $(BUILD)/boot/bootsect.bin -mbr $(MBR) -label MSXDOS \
	    $(SYSFILES) $(DRVB)/SDMAPPER.DRV
	$(SDMMSX1RUN) $(SDMMSX1FLAGS_$*) -frames 4000 -keys '$(SDMMSX1KEYS)' -rom 5 $(FWB)/SDMAPPERv1.ROM \
	    -sdcard $(TB)/sdmapper-msx1-$*.img -dumpscreen $(TB)/sdmapper-msx1-$*.scr </dev/null >/dev/null 2>&1
	$(DOSTOOL) same $(TB)/sdmapper-msx1-$*.scr tests/sdmapper-msx1-$*.out
	$(DOSTOOL) fatcheck $(TB)/sdmapper-msx1-$*.img
	$(DOSTOOL) cp tests/sdmapper-msx1-$*.out $@

# The same with the SD Mapper v2 (-sdmv2, SDMAPPERv2.ROM): SDMAPPER.DRV
# finds it is a v2; in the MSX1 its mapper is in subslot 1
$(TB)/sdmapperv2-boot.ok: $(FWB)/SDMAPPERv2.ROM $(BIN)/mkdsk $(BUILD)/boot/bootsect.bin $(MBR) $(SYSFILES) $(DRVB)/SDMAPPER.DRV $(DRVB)/SUNRISE.DRV $(XB)/DRVINFO.COM tests/files/sunrise/HELLO.TXT tests/sdmapperv2-boot.out $(DOSTOOL)
	$(DOSTOOL) rm $(TB)/sdmapperv2-boot.scr
	$(BIN)/mkdsk -o $(TB)/sdmapperv2-boot1.img -part 64 -boot $(BUILD)/boot/bootsect.bin -mbr $(MBR) -label MSXDOS \
	    $(SYSFILES) $(DRVB)/SDMAPPER.DRV $(DRVB)/SUNRISE.DRV $(XB)/DRVINFO.COM
	$(BIN)/mkdsk -o $(TB)/sdmapperv2-boot2.img -size 32768 -label CARD2 tests/files/sunrise/HELLO.TXT
	$(FMSXSDRUN) -sdmv2 -frames 5300 -keys '$(SDMBOOTKEYS)' -rom 5 $(FWB)/SDMAPPERv2.ROM \
	    -sdcard1 $(TB)/sdmapperv2-boot1.img -sdcard2 $(TB)/sdmapperv2-boot2.img \
	    -dumpscreen $(TB)/sdmapperv2-boot.scr </dev/null >/dev/null 2>&1
	$(DOSTOOL) same $(TB)/sdmapperv2-boot.scr tests/sdmapperv2-boot.out
	$(DOSTOOL) fatcheck $(TB)/sdmapperv2-boot1.img
	$(DOSTOOL) fatcheck $(TB)/sdmapperv2-boot2.img
	$(DOSTOOL) cp tests/sdmapperv2-boot.out $@

$(TB)/sdmapperv2-msx1-%.ok: $(FWB)/SDMAPPERv2.ROM $(BIN)/mkdsk $(BUILD)/boot/bootsect.bin $(MBR) $(SYSFILES) $(DRVB)/SDMAPPER.DRV tests/sdmapperv2-msx1-%.out $(DOSTOOL)
	$(DOSTOOL) rm $(TB)/sdmapperv2-msx1-$*.scr
	$(BIN)/mkdsk -o $(TB)/sdmapperv2-msx1-$*.img -part 64 -boot $(BUILD)/boot/bootsect.bin -mbr $(MBR) -label MSXDOS \
	    $(SYSFILES) $(DRVB)/SDMAPPER.DRV
	$(SDMMSX1RUN) -sdmv2 $(SDMMSX1FLAGS_$*) -frames 4000 -keys '$(SDMMSX1KEYS)' -rom 5 $(FWB)/SDMAPPERv2.ROM \
	    -sdcard1 $(TB)/sdmapperv2-msx1-$*.img -dumpscreen $(TB)/sdmapperv2-msx1-$*.scr </dev/null >/dev/null 2>&1
	$(DOSTOOL) same $(TB)/sdmapperv2-msx1-$*.scr tests/sdmapperv2-msx1-$*.out
	$(DOSTOOL) fatcheck $(TB)/sdmapperv2-msx1-$*.img
	$(DOSTOOL) cp tests/sdmapperv2-msx1-$*.out $@

# SDMUPD.COM (updater/) in the fMSX of the fork, whose SD Mapper takes the
# commands of a flash and writes it back to its file: the system starts
# from the card with the image of the version in the flash; SDMUPD saves
# the flash to OLD.ROM and writes NEW.ROM (the image with 2000h-2FFFh,
# past the code, changed), and the flash is NEW.ROM; then, again, it refuses the image of
# the other version and writes OLD.ROM back, and the flash is the image.
# v1: an MSX2; v2: an MSX1 of 64 KiB whose RAM is the mapper of the
# cartridge (-sdmram -sdmlate), the flash in subslot 0
UPDKEYS1 = 3000:s,3014:d,3028:m,3042:u,3056:p,3070:d,3084:SPACE,3098:/,3112:b,3126:SHIFT*8,3128:;,3140:o,3154:l,3168:d,3182:.,3196:r,3210:o,3224:m,3238:SPACE,3252:n,3266:e,3280:w,3294:.,3308:r,3322:o,3336:m,3350:RETURN
UPDKEYS2 = 3000:s,3014:d,3028:m,3042:u,3056:p,3070:d,3084:SPACE,3098:o,3112:t,3126:h,3140:e,3154:r,3168:.,3182:r,3196:o,3210:m,3224:RETURN,3924:s,3938:d,3952:m,3966:u,3980:p,3994:d,4008:SPACE,4022:o,4036:l,4050:d,4064:.,4078:r,4092:o,4106:m,4120:RETURN
UPDRUN_v1 = $(FMSXSDRUN)
UPDRUN_v2 = $(SDMMSX1RUN) -sdmv2 -sdmlate
UPDOTHER_v1 = v2
UPDOTHER_v2 = v1

$(TB)/updater-%.ok: $(UB)/SDMUPD.COM $(FWB)/SDMAPPERv1.ROM $(FWB)/SDMAPPERv2.ROM $(BIN)/mkdsk $(BUILD)/boot/bootsect.bin $(MBR) $(SYSFILES) $(DRVB)/SDMAPPER.DRV tests/updater-%.out $(DOSTOOL)
	$(DOSTOOL) mkdir $(TB)/updater-$*
	$(DOSTOOL) rm $(TB)/updater-$*.scr $(TB)/updater-$*-2.scr
	$(DOSTOOL) cut $(FWB)/SDMAPPER$*.ROM 0 8192 $(TB)/updater-$*/head.bin
	$(DOSTOOL) fill 4096 $(TB)/updater-$*/mid.bin
	$(DOSTOOL) cut $(FWB)/SDMAPPER$*.ROM 12288 118784 $(TB)/updater-$*/tail.bin
	$(DOSTOOL) cat -o $(TB)/updater-$*/NEW.ROM $(TB)/updater-$*/head.bin $(TB)/updater-$*/mid.bin \
	    $(TB)/updater-$*/tail.bin
	$(DOSTOOL) cp $(FWB)/SDMAPPER$(UPDOTHER_$*).ROM $(TB)/updater-$*/OTHER.ROM
	$(DOSTOOL) cp $(FWB)/SDMAPPER$*.ROM $(TB)/updater-$*/flash.rom
	$(BIN)/mkdsk -o $(TB)/updater-$*/card.img -part 64 -boot $(BUILD)/boot/bootsect.bin -mbr $(MBR) -label MSXDOS \
	    $(SYSFILES) $(DRVB)/SDMAPPER.DRV $(UB)/SDMUPD.COM $(TB)/updater-$*/NEW.ROM $(TB)/updater-$*/OTHER.ROM
	$(UPDRUN_$*) -frames 9000 -keys '$(UPDKEYS1)' -rom 5 $(TB)/updater-$*/flash.rom \
	    -sdcard1 $(TB)/updater-$*/card.img -dumpscreen $(TB)/updater-$*.scr </dev/null >/dev/null 2>&1
	$(DOSTOOL) same $(TB)/updater-$*/flash.rom $(TB)/updater-$*/NEW.ROM
	$(UPDRUN_$*) -frames 9000 -keys '$(UPDKEYS2)' -rom 5 $(TB)/updater-$*/flash.rom \
	    -sdcard1 $(TB)/updater-$*/card.img -dumpscreen $(TB)/updater-$*-2.scr </dev/null >/dev/null 2>&1
	$(DOSTOOL) same $(TB)/updater-$*/flash.rom $(FWB)/SDMAPPER$*.ROM
	$(DOSTOOL) cat -o $(TB)/updater-$*.both $(TB)/updater-$*.scr $(TB)/updater-$*-2.scr
	$(DOSTOOL) same $(TB)/updater-$*.both tests/updater-$*.out
	$(DOSTOOL) fatcheck $(TB)/updater-$*/card.img
	$(DOSTOOL) cp tests/updater-$*.out $@

# SDMUPD /I, what the cartridge has, in an MSX1 of 64 KiB whose RAM is the
# mapper of the cartridge: a v1 as the clones sold as "1 MB" (-sdmmega: a
# MegaRAM of 512 KB in subslot 2 too), and a v2
UPDIKEYS = 3000:s,3014:d,3028:m,3042:u,3056:p,3070:d,3084:SPACE,3098:/,3112:i,3126:RETURN
UPDIRUN_v1 = $(SDMMSX1RUN) -sdmlate -sdmmega
UPDIRUN_v2 = $(SDMMSX1RUN) -sdmv2

$(TB)/updater-info.ok: $(UB)/SDMUPD.COM $(FWB)/SDMAPPERv1.ROM $(FWB)/SDMAPPERv2.ROM $(BIN)/mkdsk $(BUILD)/boot/bootsect.bin $(MBR) $(SYSFILES) $(DRVB)/SDMAPPER.DRV tests/updater-info.out $(DOSTOOL)
	$(DOSTOOL) mkdir $(TB)/updater-info
	$(DOSTOOL) rm $(TB)/updater-info-v1.scr $(TB)/updater-info-v2.scr
	$(BIN)/mkdsk -o $(TB)/updater-info/card.img -part 64 -boot $(BUILD)/boot/bootsect.bin -mbr $(MBR) -label MSXDOS \
	    $(SYSFILES) $(DRVB)/SDMAPPER.DRV $(UB)/SDMUPD.COM
	$(UPDIRUN_v1) -frames 4000 -keys '$(UPDIKEYS)' -rom 5 $(FWB)/SDMAPPERv1.ROM \
	    -sdcard1 $(TB)/updater-info/card.img -dumpscreen $(TB)/updater-info-v1.scr </dev/null >/dev/null 2>&1
	$(UPDIRUN_v2) -frames 4000 -keys '$(UPDIKEYS)' -rom 5 $(FWB)/SDMAPPERv2.ROM \
	    -sdcard1 $(TB)/updater-info/card.img -dumpscreen $(TB)/updater-info-v2.scr </dev/null >/dev/null 2>&1
	$(DOSTOOL) cat -o $(TB)/updater-info.both $(TB)/updater-info-v1.scr $(TB)/updater-info-v2.scr
	$(DOSTOOL) same $(TB)/updater-info.both tests/updater-info.out
	$(DOSTOOL) fatcheck $(TB)/updater-info/card.img
	$(DOSTOOL) cp tests/updater-info.out $@

# The system floppy in an MSX1 of 64 KiB with its disk ROM and the SD Mapper
# (no firmware in its flash) with its RAM switch on, the BIOS keeping its
# own RAM (-sdmlate): IO.SYS moves the four pages to the mapper of the
# cartridge and installs the complete kernel there

# The DOS 1 kernel, function by function (tests/dos1fn.c), on a disk of its
# own in B:.  The program writes on the printer, a file here.  The Disk ROM's
# kernel must give the same (compiled with -DROM, the few differences that
# are on purpose are left out).
DOS1FNKEYS = 1800:d,1814:o,1828:s,1842:1,1856:f,1870:n,1884:RETURN
DOS1ERRKEYS = 1800:d,1814:o,1828:s,1842:1,1856:e,1870:r,1884:r,1898:RETURN,3500:r,3900:a,5000:v,5014:o,5028:l,5042:RETURN

$(TB)/DOS1FN.COM: tests/dos1fn.c $(YB)/lib_crt0.o $(YB)/lib_asmcall.o $(YB)/lib_libc.o
	$(DOSTOOL) mkdir $(TB)
	$(ALEFC) $(YFLAGS) -c -o $(TB)/dos1fn.o tests/dos1fn.c
	$(ALEFC) $(YFLAGS) --org=0x100 -o $@ $(YB)/lib_crt0.o $(YB)/lib_asmcall.o $(TB)/dos1fn.o $(YB)/lib_libc.o

$(TB)/DOS1ERR.COM: tests/dos1err.c $(YB)/lib_crt0.o $(YB)/lib_asmcall.o $(YB)/lib_libc.o
	$(DOSTOOL) mkdir $(TB)
	$(ALEFC) $(YFLAGS) -c -o $(TB)/dos1err.o tests/dos1err.c
	$(ALEFC) $(YFLAGS) --org=0x100 -o $@ $(YB)/lib_crt0.o $(YB)/lib_asmcall.o $(TB)/dos1err.o $(YB)/lib_libc.o

$(TB)/dos1-fn.msx1.ok: $(BIN)/mkdsk $(BUILD)/boot/bootsect.bin $(SYSFILES) $(TB)/DOS1FN.COM tests/dos1-fn.msx1.out $(DOSTOOL)
	$(DOSTOOL) rm $(TB)/dos1-fn.txt
	$(DOSTOOL) fill 72505 $(TB)/dos1-fn.bin 0x41
	$(BIN)/mkdsk -o $(TB)/dos1-fn.dsk -size 720 -boot $(BUILD)/boot/bootsect.bin -label MSXDOS $(SYSFILES) $(TB)/DOS1FN.COM
	$(BIN)/mkdsk -o $(TB)/dos1-fn-b.dsk -size 720 -label DISKB -n SMALL.TXT tests/files/sunrise/HELLO.TXT \
	    -n BIGFILE.COM $(TB)/dos1-fn.bin -d SUB tests/files/sunrise/HELLO.TXT
	$(FMSXHEAD) -frames 16000 -ram 64k -msx1 -keys '$(DOS1FNKEYS)' -printer $(TB)/dos1-fn.txt \
	    -diska $(TB)/dos1-fn.dsk -diskb $(TB)/dos1-fn-b.dsk </dev/null >/dev/null 2>&1
	$(DOSTOOL) same $(TB)/dos1-fn.txt tests/dos1-fn.msx1.out
	$(DOSTOOL) cp tests/dos1-fn.msx1.out $@

# CTRL+C in the DOS 1 mode, on our DOS 1 kernel and on the one of the Disk ROM
# (a MSXDOS.SYS without ours: only its first 1C000h bytes).
DOS1BREAKKEYS = 1800:t,1814:y,1828:p,1842:e,1856:SPACE,1870:l,1884:o,1898:o,1912:p,1926:.,1940:t,1954:x,1968:t,1982:RETURN,2700:CTRL*20,2705:C,3500:c,3514:l,3528:s,3542:RETURN,3900:v,3914:o,3928:l,3942:RETURN
$(TB)/LOOP.TXT: $(DOSTOOL)
	$(DOSTOOL) mkdir $(TB)
	$(DOSTOOL) fill 21000 $@ 0x2E

$(TB)/romdos1/MSXDOS.SYS: $(KB)/msxdos.base $(DOSTOOL)
	$(DOSTOOL) mkdir $(TB)/romdos1
	$(DOSTOOL) cp $(KB)/msxdos.base $@

DOS1BREAK_own = $(SYSDIR)/MSXDOS.SYS
DOS1BREAK_rom = $(TB)/romdos1/MSXDOS.SYS
$(TB)/dos1-break-%.ok: $(BIN)/mkdsk $(BUILD)/boot/bootsect.bin $(SYSFILES) $(TB)/romdos1/MSXDOS.SYS $(TB)/LOOP.TXT tests/dos1-break-%.out $(DOSTOOL)
	$(DOSTOOL) rm $(TB)/dos1-break-$*.scr
	$(BIN)/mkdsk -o $(TB)/dos1-break-$*.dsk -size 720 -boot $(BUILD)/boot/bootsect.bin -label MSXDOS \
	    $(IODIR)/IO.SYS $(DOS1BREAK_$*) $(CB)/COMMAND.COM $(TB)/LOOP.TXT
	$(FMSXHEAD) -frames 4500 -ram 64k -msx1 -keys '$(DOS1BREAKKEYS)' -diska $(TB)/dos1-break-$*.dsk \
	    -dumpscreen $(TB)/dos1-break-$*.scr </dev/null >/dev/null 2>&1
	$(DOSTOOL) same $(TB)/dos1-break-$*.scr tests/dos1-break-$*.out
	$(DOSTOOL) cp tests/dos1-break-$*.out $@

# Writes of our DOS 1 kernel and of BASIC on the same disk: DOS -> BASIC -> DOS
DOS1BASICKEYS = 1800:c,1814:o,1828:p,1842:y,1856:SPACE,1870:h,1884:e,1898:l,1912:l,1926:o,1940:.,1954:t,1968:x,1982:t,1996:SPACE,2010:c,2024:.,2038:t,2052:x,2066:t,2080:RETURN,2700:b,2714:a,2728:s,2742:i,2756:c,2770:RETURN,3700:1,3714:0,3728:SPACE,3742:p,3756:r,3770:i,3784:n,3798:t,3812:SPACE,3826:7,3840:RETURN,4100:s,4114:a,4128:v,4142:e,4156:SHIFT*8,4158:'\'',4172:d,4186:.,4200:b,4214:RETURN,4700:c,4714:a,4728:l,4742:l,4756:SPACE,4770:s,4784:y,4798:s,4812:t,4826:e,4840:m,4854:RETURN,6800:d,6814:i,6828:r,6842:SPACE,6856:c,6870:.,6884:t,6898:x,6912:t,6926:RETURN,7500:t,7514:y,7528:p,7542:e,7556:SPACE,7570:c,7584:.,7598:t,7612:x,7626:t,7640:RETURN
$(TB)/dos1-basic.msx1.ok: $(BIN)/mkdsk $(BUILD)/boot/bootsect.bin $(SYSFILES) tests/dos1-basic.msx1.out $(DOSTOOL)
	$(DOSTOOL) rm $(TB)/dos1-basic.msx1.scr
	$(BIN)/mkdsk -o $(TB)/dos1-basic.dsk -size 720 -boot $(BUILD)/boot/bootsect.bin -label MSXDOS $(SYSFILES) \
	    tests/files/sunrise/HELLO.TXT
	$(FMSXHEAD) -frames 8300 -ram 64k -msx1 -keys '$(DOS1BASICKEYS)' -diska $(TB)/dos1-basic.dsk \
	    -dumpscreen $(TB)/dos1-basic.msx1.scr </dev/null >/dev/null 2>&1
	$(DOSTOOL) same $(TB)/dos1-basic.msx1.scr tests/dos1-basic.msx1.out
	$(DOSTOOL) cp tests/dos1-basic.msx1.out $@

# Two files that grow in turns, one in each drive (tests/dos1two.c): the drives
# share the buffer of the FAT
DOS1TWOKEYS = 1800:d,1814:o,1828:s,1842:1,1856:t,1870:w,1884:o,1898:RETURN
$(TB)/DOS1TWO.COM: tests/dos1two.c $(YB)/lib_crt0.o $(YB)/lib_asmcall.o $(YB)/lib_libc.o
	$(DOSTOOL) mkdir $(TB)
	$(ALEFC) $(YFLAGS) -c -o $(TB)/dos1two.o tests/dos1two.c
	$(ALEFC) $(YFLAGS) --org=0x100 -o $@ $(YB)/lib_crt0.o $(YB)/lib_asmcall.o $(TB)/dos1two.o $(YB)/lib_libc.o

$(TB)/dos1-two.msx1.ok: $(BIN)/mkdsk $(BUILD)/boot/bootsect.bin $(SYSFILES) $(TB)/DOS1TWO.COM tests/dos1-two.msx1.out $(DOSTOOL)
	$(DOSTOOL) rm $(TB)/dos1-two.msx1.scr
	$(BIN)/mkdsk -o $(TB)/dos1-two.dsk -size 720 -boot $(BUILD)/boot/bootsect.bin -label MSXDOS $(SYSFILES) $(TB)/DOS1TWO.COM
	$(BIN)/mkdsk -o $(TB)/dos1-two-b.dsk -size 720 -label DISKB tests/files/sunrise/HELLO.TXT
	$(FMSXHEAD) -frames 7000 -ram 64k -msx1 -keys '$(DOS1TWOKEYS)' -diska $(TB)/dos1-two.dsk \
	    -diskb $(TB)/dos1-two-b.dsk -dumpscreen $(TB)/dos1-two.msx1.scr </dev/null >/dev/null 2>&1
	$(DOSTOOL) same $(TB)/dos1-two.msx1.scr tests/dos1-two.msx1.out
	$(DOSTOOL) cp tests/dos1-two.msx1.out $@

# Its disk errors (tests/dos1err.c): there is no disk in B:
$(TB)/dos1-error.msx1.ok: $(BIN)/mkdsk $(BUILD)/boot/bootsect.bin $(SYSFILES) $(TB)/DOS1ERR.COM tests/dos1-error.msx1.out $(DOSTOOL)
	$(DOSTOOL) rm $(TB)/dos1-error.msx1.scr $(TB)/no-disk.dsk
	$(BIN)/mkdsk -o $(TB)/dos1-error.dsk -size 720 -boot $(BUILD)/boot/bootsect.bin -label MSXDOS $(SYSFILES) $(TB)/DOS1ERR.COM
	$(FMSXHEAD) -frames 6000 -ram 64k -msx1 -keys '$(DOS1ERRKEYS)' -diska $(TB)/dos1-error.dsk \
	    -diskb $(TB)/no-disk.dsk -dumpscreen $(TB)/dos1-error.msx1.scr </dev/null >/dev/null 2>&1
	$(DOSTOOL) same $(TB)/dos1-error.msx1.scr tests/dos1-error.msx1.out
	$(DOSTOOL) cp tests/dos1-error.msx1.out $@

FLOPPYSDMKEYS = 3200:m,3214:e,3228:m,3242:RETURN

$(TB)/floppy-sdmram.ok: $(BUILD)/msxdos.dsk tests/floppy-sdmram.out $(DOSTOOL)
	$(DOSTOOL) rm $(TB)/floppy-sdmram.scr
	$(DOSTOOL) cp $(BUILD)/msxdos.dsk $(TB)/floppy-sdmram.dsk
	SDL_VIDEODRIVER=dummy SDL_AUDIODRIVER=dummy $(DOSTOOL) run 300 $(FMSXSD) -nosound -nosync \
	    -msx1 -ram 64k -sdmapper 1 -sdmram -sdmlate -frames 4000 -keys '$(FLOPPYSDMKEYS)' \
	    -diska $(TB)/floppy-sdmram.dsk -dumpscreen $(TB)/floppy-sdmram.scr </dev/null >/dev/null 2>&1
	$(DOSTOOL) same $(TB)/floppy-sdmram.scr tests/floppy-sdmram.out
	$(DOSTOOL) cp tests/floppy-sdmram.out $@

# INSTALL.COM with the SD Mapper: the install floppy loads SDMAPPER.DRV and
# installs the system on the empty card of 1 GB; then, with no floppy, the
# boot firmware starts it from the card
INSTSDMKEYS1 = 3200:i,3214:n,3228:s,3242:t,3256:a,3270:l,3284:l,3298:SPACE,3312:c,3326:SHIFT*8,3328:;,3340:SPACE,3354:/,3368:y,3382:RETURN
INSTSDMKEYS2 = 3000:c,3014:l,3028:s,3042:RETURN,3100:d,3114:i,3128:r,3142:/,3156:w,3170:RETURN,3500:t,3514:y,3528:p,3542:e,3556:SPACE,3570:a,3584:u,3598:t,3612:o,3626:e,3640:x,3654:e,3668:c,3682:.,3696:b,3710:a,3724:t,3738:RETURN

$(TB)/install-sdmapper.ok: $(FWB)/SDMAPPERv1.ROM $(BUILD)/install.dsk tests/install-sdmapper.out $(DOSTOOL)
	$(DOSTOOL) rm $(TB)/install-sdmapper.scr
	$(DOSTOOL) cp $(BUILD)/install.dsk $(TB)/install-sdmapper.dsk
	$(DOSTOOL) sparse 1024 $(TB)/install-sdmapper.img
	$(FMSXSDRUN) -frames 9000 -keys '$(INSTSDMKEYS1)' -diska $(TB)/install-sdmapper.dsk -rom 5 $(FWB)/SDMAPPERv1.ROM \
	    -sdcard $(TB)/install-sdmapper.img </dev/null >/dev/null 2>&1
	$(FMSXSDRUN) -frames 4000 -keys '$(INSTSDMKEYS2)' -rom 5 $(FWB)/SDMAPPERv1.ROM \
	    -sdcard $(TB)/install-sdmapper.img -dumpscreen $(TB)/install-sdmapper.scr </dev/null >/dev/null 2>&1
	$(DOSTOOL) same $(TB)/install-sdmapper.scr tests/install-sdmapper.out
	$(DOSTOOL) fatcheck $(TB)/install-sdmapper.img
	$(DOSTOOL) rm $(TB)/install-sdmapper.img
	$(DOSTOOL) cp tests/install-sdmapper.out $@

# INSTALL.COM in its menus, with the SD Mapper and the empty card of 1 GB:
# unit 3 (C:) has no partitions, so FDISK (2, RETURN), which opens on the
# card; in it, a FAT12 partition of 32 MB (T, A) and the rest FAT16 (T,
# A), written (W, Y); ESC leaves FDISK back at the card in INSTALL, and
# the system goes on the FAT12 one (RETURN, Y); then, with no floppy, the
# boot firmware starts it
INSTFDKEYS = 3200:i,3214:n,3228:s,3242:t,3256:a,3270:l,3284:l,3298:RETURN,4300:3,4500:2,4700:RETURN,5500:t,5600:t,5700:a,5800:t,5900:a,6000:w,6100:y,8500:SPACE,8700:ESC,9900:RETURN,10100:y

$(TB)/install-fdisk.ok: $(FWB)/SDMAPPERv1.ROM $(BUILD)/install.dsk tests/install-fdisk.out $(DOSTOOL)
	$(DOSTOOL) mkdir $(TB)
	$(DOSTOOL) rm $(TB)/install-fdisk.scr
	$(DOSTOOL) cp $(BUILD)/install.dsk $(TB)/install-fdisk.dsk
	$(DOSTOOL) sparse 1024 $(TB)/install-fdisk.img
	$(FMSXSDRUN) -frames 18000 -keys '$(INSTFDKEYS)' -diska $(TB)/install-fdisk.dsk -rom 5 $(FWB)/SDMAPPERv1.ROM \
	    -sdcard $(TB)/install-fdisk.img </dev/null >/dev/null 2>&1
	$(FMSXSDRUN) -frames 4000 -keys '$(INSTSDMKEYS2)' -rom 5 $(FWB)/SDMAPPERv1.ROM \
	    -sdcard $(TB)/install-fdisk.img -dumpscreen $(TB)/install-fdisk.scr </dev/null >/dev/null 2>&1
	$(DOSTOOL) same $(TB)/install-fdisk.scr tests/install-fdisk.out
	$(DOSTOOL) fatcheck $(TB)/install-fdisk.img
	$(DOSTOOL) rm $(TB)/install-fdisk.img
	$(DOSTOOL) cp tests/install-fdisk.out $@

# The same with a card of 8 GB: FDISK proposes one FAT32 partition of all of
# it (A, W, Y), and the boot is from it; CHKDSK finds no errors
INSTF32KEYS1 = 3200:i,3214:n,3228:s,3242:t,3256:a,3270:l,3284:l,3298:RETURN,4300:3,4500:2,4700:RETURN,5600:a,6000:w,6100:y,9500:SPACE,9700:ESC,10900:RETURN,11100:y
INSTF32KEYS2 = 3000:d,3014:i,3028:r,3042:/,3056:w,3070:RETURN,3500:t,3514:o,3528:o,3542:l,3556:s,3570:\,3584:c,3598:h,3612:k,3626:d,3640:s,3654:k,3668:SPACE,3682:c,3696:SHIFT*8,3698:;,3710:RETURN

$(TB)/fat32-install.ok: $(FWB)/SDMAPPERv1.ROM $(BUILD)/install.dsk tests/fat32-install.out $(DOSTOOL)
	$(DOSTOOL) mkdir $(TB)
	$(DOSTOOL) rm $(TB)/fat32-install.scr
	$(DOSTOOL) cp $(BUILD)/install.dsk $(TB)/fat32-install.dsk
	$(DOSTOOL) sparse 8192 $(TB)/fat32-install.img
	$(FMSXSDRUN) -frames 17000 -keys '$(INSTF32KEYS1)' -diska $(TB)/fat32-install.dsk -rom 5 $(FWB)/SDMAPPERv1.ROM \
	    -sdcard $(TB)/fat32-install.img </dev/null >/dev/null 2>&1
	$(FMSXSDRUN) -frames 9500 -keys '$(INSTF32KEYS2)' -rom 5 $(FWB)/SDMAPPERv1.ROM \
	    -sdcard $(TB)/fat32-install.img -dumpscreen $(TB)/fat32-install.scr </dev/null >/dev/null 2>&1
	$(DOSTOOL) same $(TB)/fat32-install.scr tests/fat32-install.out
	$(DOSTOOL) fatcheck $(TB)/fat32-install.img
	$(DOSTOOL) rm $(TB)/fat32-install.img
	$(DOSTOOL) cp tests/fat32-install.out $@

# INSTALL.COM with the Sunrise IDE of the fMSX of the fork (slot 2, the
# boot firmware in its flash): the system goes on the slave, D:; the master
# stays empty, so the next boot is from the slave, which is then C:
INSTSRKEYS1 = 3200:i,3214:n,3228:s,3242:t,3256:a,3270:l,3284:l,3298:SPACE,3312:d,3326:SHIFT*8,3328:;,3340:SPACE,3354:/,3368:y,3382:RETURN
INSTSRKEYS2 = 3000:c,3014:l,3028:s,3042:RETURN,3100:t,3114:o,3128:o,3142:l,3156:s,3170:\,3184:d,3198:r,3212:v,3226:i,3240:n,3254:f,3268:o,3282:RETURN,3800:d,3814:i,3828:r,3842:/,3856:w,3870:RETURN
FMSXSRRUN = SDL_VIDEODRIVER=dummy SDL_AUDIODRIVER=dummy $(DOSTOOL) run 300 $(FMSXSD) \
            -nosound -nosync -msx2 -ram 256k -sunrise 2 -sunriserom $(FWB)/SUNRISE.ROM

$(TB)/install-sunrise-fmsx.ok: $(FWB)/SUNRISE.ROM $(BUILD)/install.dsk tests/install-sunrise-fmsx.out $(DOSTOOL)
	$(DOSTOOL) rm $(TB)/install-sunrise-fmsx.scr
	$(DOSTOOL) cp $(BUILD)/install.dsk $(TB)/install-sunrise-fmsx.dsk
	$(DOSTOOL) sparse 512 $(TB)/install-sunrise-fmsx1.img
	$(DOSTOOL) sparse 256 $(TB)/install-sunrise-fmsx2.img
	$(FMSXSRRUN) -frames 9000 -keys '$(INSTSRKEYS1)' -diska $(TB)/install-sunrise-fmsx.dsk \
	    -hd $(TB)/install-sunrise-fmsx1.img -hd $(TB)/install-sunrise-fmsx2.img </dev/null >/dev/null 2>&1
	$(FMSXSRRUN) -frames 4400 -keys '$(INSTSRKEYS2)' -hd $(TB)/install-sunrise-fmsx1.img \
	    -hd $(TB)/install-sunrise-fmsx2.img -dumpscreen $(TB)/install-sunrise-fmsx.scr </dev/null >/dev/null 2>&1
	$(DOSTOOL) same $(TB)/install-sunrise-fmsx.scr tests/install-sunrise-fmsx.out
	$(DOSTOOL) fatcheck $(TB)/install-sunrise-fmsx2.img
	$(DOSTOOL) rm $(TB)/install-sunrise-fmsx1.img $(TB)/install-sunrise-fmsx2.img
	$(DOSTOOL) cp tests/install-sunrise-fmsx.out $@

# INSTALL.COM with the Sunrise IDE (tests/install-sunrise.tcl)
$(TB)/install-sunrise.ok: $(OMSX)/sunrise-fw $(BUILD)/install.dsk tests/install-sunrise.tcl tests/openmsx/steps.tcl tests/install-sunrise.out $(DOSTOOL)
	$(DOSTOOL) mkdir $(TB)
	$(DOSTOOL) rm $(TB)/install-sunrise.scr
	$(DOSTOOL) cp $(BUILD)/install.dsk $(TB)/install-sunrise.dsk
	$(DOSTOOL) sparse 512 $(TB)/install-sunrise-hd.img
	$(OMSXRUN) -ext msxdos_sunrise_fw -script tests/install-sunrise.tcl </dev/null >/dev/null 2>&1
	$(DOSTOOL) same $(TB)/install-sunrise.scr tests/install-sunrise.out
	$(DOSTOOL) fatcheck $(TB)/install-sunrise-hd.img
	$(DOSTOOL) rm $(TB)/install-sunrise-hd.img
	$(DOSTOOL) cp tests/install-sunrise.out $@

# CALL FDISK with SUNRISE.DRV: the disk gets one partition, which is drive
# C: after a reset
$(TB)/sunrise-fdisk.ok: $(OMSX)/ready $(TB)/sunrise-boot.dsk $(TB)/sunrise-hd0.dsk tests/sunrise-fdisk.tcl tests/openmsx/steps.tcl tests/sunrise-fdisk.out $(DOSTOOL)
	$(DOSTOOL) rm $(TB)/sunrise-fdisk.scr
	$(DOSTOOL) cp $(TB)/sunrise-hd0.dsk $(TB)/sunrise-fdisk-hd.dsk
	$(OMSXRUN) -ext msxdos_sunrise -diska $(TB)/sunrise-boot.dsk -script tests/sunrise-fdisk.tcl \
	    </dev/null >/dev/null 2>&1
	$(DOSTOOL) same $(TB)/sunrise-fdisk.scr tests/sunrise-fdisk.out
	$(DOSTOOL) fatcheck $(TB)/sunrise-fdisk-hd.dsk
	$(DOSTOOL) cp tests/sunrise-fdisk.out $@

# CALL FDISK from the BASIC of the kernel in RAM (MSX2, 128 KiB): its two
# parts, in banks 5 and 3, run; with only the disk ROM (no driver of the
# kernel's kind) it finds no driver
FDISKKEYS = 3400:b,3414:a,3428:s,3442:i,3456:c,3470:RETURN,5070:c,5084:a,5098:l,5112:l,5126:SPACE,5140:f,5154:d,5168:i,5182:s,5196:k,5210:RETURN

# The CALL statements of the kernel as commands of the shell: CURDRV runs
# in Disk BASIC, which comes back to DOS with no title and the screen as it
# was; CALL and _<name> are no commands of the shell; LOCKDRV Z: fails in
# BASIC and comes back all the same, the error on its line; LOCKDRV(1),
# in parentheses, as typed
SHELLCALLKEYS = 3400:c,3414:l,3428:s,3442:RETURN,3700:c,3714:u,3728:r,3742:d,3756:r,3770:v,3784:RETURN,5400:c,5414:a,5428:l,5442:l,5456:SPACE,5470:c,5484:u,5498:r,5512:d,5526:r,5540:v,5554:RETURN,5900:l,5914:o,5928:c,5942:k,5956:d,5970:r,5984:v,5998:SPACE,6012:z,6026:SHIFT*8,6028:;,6040:RETURN,7600:l,7614:o,7628:c,7642:k,7656:d,7670:r,7684:v,7698:SHIFT*8,7700:9,7712:1,7726:SHIFT*8,7728:0,7740:RETURN,9300:SHIFT*8,9302:-,9314:c,9328:u,9342:r,9356:d,9370:r,9384:v,9398:RETURN

$(TB)/shell-call.msx2.ok: $(BUILD)/msxdos.dsk tests/shell-call.msx2.out $(DOSTOOL)
	$(DOSTOOL) mkdir $(TB)
	$(DOSTOOL) rm $(TB)/shell-call.msx2.scr
	$(DOSTOOL) cp $(BUILD)/msxdos.dsk $(TB)/shell-call.dsk
	$(FMSXHEAD) -frames 11900 -ram 128k -msx2 -keys '$(SHELLCALLKEYS)' -diska $(TB)/shell-call.dsk \
	    -dumpscreen $(TB)/shell-call.msx2.scr </dev/null >/dev/null 2>&1
	$(DOSTOOL) same $(TB)/shell-call.msx2.scr tests/shell-call.msx2.out
	$(DOSTOOL) cp tests/shell-call.msx2.out $@

# HELP on an MSX1: the screen of 37 columns becomes one of 40, and the
# topic comes from HELP.LIB (unpacked after its dictionary)
HELPKEYS = 3400:h,3414:e,3428:l,3442:p,3456:SPACE,3470:v,3484:e,3498:r,3512:RETURN

$(TB)/help.msx1.ok: $(BUILD)/msxdos.dsk tests/help.msx1.out $(DOSTOOL)
	$(DOSTOOL) mkdir $(TB)
	$(DOSTOOL) rm $(TB)/help.msx1.scr
	$(DOSTOOL) cp $(BUILD)/msxdos.dsk $(TB)/help.dsk
	$(FMSXHEAD) -frames 4400 -ram 128k -msx1 -keys '$(HELPKEYS)' -diska $(TB)/help.dsk \
	    -dumpscreen $(TB)/help.msx1.scr </dev/null >/dev/null 2>&1
	$(DOSTOOL) same $(TB)/help.msx1.scr tests/help.msx1.out
	$(DOSTOOL) cp tests/help.msx1.out $@

# TAB on the DOS 1 kernel: the names of a directory in turn and round again, a
# path, no match, and the keys that edit the line
DOS1TABKEYS = 1800:e,1814:c,1828:h,1842:o,1856:SPACE,1870:c,1884:TAB,1958:RETURN,2072:e,2086:c,2100:h,2114:o,2128:SPACE,2142:TAB,2216:TAB,2290:TAB,2364:TAB,2438:TAB,2512:TAB,2586:TAB,2660:TAB,2734:RETURN,2848:e,2862:c,2876:h,2890:o,2904:SPACE,2918:a,2932:SHIFT*8,2934:;,2946:h,2960:e,2974:l,2988:p,3002:\,3016:TAB,3110:RETURN,3224:e,3238:c,3252:h,3266:o,3280:SPACE,3294:z,3308:z,3322:TAB,3416:BS,3430:y,3444:LEFT,3458:INS,3472:x,3486:RETURN,3600:UP,3614:HOME,3628:DEL,3642:DEL,3656:DEL,3670:DEL,3684:DEL,3698:v,3712:o,3726:l,3740:SPACE,3754:INS,3768:RETURN

$(TB)/dos1-tab.msx1.ok: $(BUILD)/msxdos.dsk tests/dos1-tab.msx1.out $(DOSTOOL)
	$(DOSTOOL) mkdir $(TB)
	$(DOSTOOL) rm $(TB)/dos1-tab.msx1.scr
	$(DOSTOOL) cp $(BUILD)/msxdos.dsk $(TB)/dos1-tab.msx1.dsk
	$(FMSXHEAD) -frames 4100 -ram 64k -msx1 -keys '$(DOS1TABKEYS)' -diska $(TB)/dos1-tab.msx1.dsk \
	    -dumpscreen $(TB)/dos1-tab.msx1.scr </dev/null >/dev/null 2>&1
	$(DOSTOOL) same $(TB)/dos1-tab.msx1.scr tests/dos1-tab.msx1.out
	$(DOSTOOL) cp tests/dos1-tab.msx1.out $@

# HELP on the DOS 1 kernel, which knows only the root directory: a topic of
# A:\HELP\HELP.LIB, and one that is not there
HELPDOS1KEYS = 1800:h,1814:e,1828:l,1842:p,1856:SPACE,1870:v,1884:o,1898:l,1912:RETURN,2900:h,2914:e,2928:l,2942:p,2956:SPACE,2970:n,2984:a,2998:d,3012:a,3026:RETURN

$(TB)/help-dos1.msx1.ok: $(BUILD)/msxdos.dsk tests/help-dos1.msx1.out $(DOSTOOL)
	$(DOSTOOL) mkdir $(TB)
	$(DOSTOOL) rm $(TB)/help-dos1.msx1.scr
	$(DOSTOOL) cp $(BUILD)/msxdos.dsk $(TB)/help-dos1.msx1.dsk
	$(FMSXHEAD) -frames 4100 -ram 64k -msx1 -keys '$(HELPDOS1KEYS)' -diska $(TB)/help-dos1.msx1.dsk \
	    -dumpscreen $(TB)/help-dos1.msx1.scr </dev/null >/dev/null 2>&1
	$(DOSTOOL) same $(TB)/help-dos1.msx1.scr tests/help-dos1.msx1.out
	$(DOSTOOL) cp tests/help-dos1.msx1.out $@

# MKDSK makes an image, does not write over it, and MAPDRV mounts it: a file
# is copied to it and CHKDSK finds nothing wrong
MKDSKKEYS = 3000:m,3014:k,3028:d,3042:s,3056:k,3070:SPACE,3084:w,3098:.,3112:d,3126:s,3140:k,3154:SPACE,3168:1,3182:0,3196:0,3210:k,3224:SPACE,3238:t,3252:e,3266:s,3280:t,3294:e,3308:RETURN,4400:m,4414:k,4428:d,4442:s,4456:k,4470:SPACE,4484:w,4498:.,4512:d,4526:s,4540:k,4554:RETURN,5200:m,5214:a,5228:p,5242:d,5256:r,5270:v,5284:SPACE,5298:e,5312:SHIFT*8,5314:;,5326:SPACE,5340:w,5354:.,5368:d,5382:s,5396:k,5410:RETURN,5800:c,5814:o,5828:p,5842:y,5856:SPACE,5870:a,5884:u,5898:t,5912:o,5926:e,5940:x,5954:e,5968:c,5982:.,5996:b,6010:a,6024:t,6038:SPACE,6052:e,6066:SHIFT*8,6068:;,6080:RETURN,6600:d,6614:i,6628:r,6642:SPACE,6656:e,6670:SHIFT*8,6672:;,6684:RETURN,7300:c,7314:h,7328:k,7342:d,7356:s,7370:k,7384:SPACE,7398:e,7412:SHIFT*8,7414:;,7426:RETURN

$(TB)/mkdsk.msx2.ok: $(BUILD)/msxdos.dsk tests/mkdsk.msx2.out $(DOSTOOL)
	$(DOSTOOL) mkdir $(TB)
	$(DOSTOOL) rm $(TB)/mkdsk.msx2.scr
	$(DOSTOOL) cp $(BUILD)/msxdos.dsk $(TB)/mkdsk.msx2.dsk
	$(FMSXHEAD) -frames 9500 -ram 256k -msx2 -keys '$(MKDSKKEYS)' -diska $(TB)/mkdsk.msx2.dsk \
	    -dumpscreen $(TB)/mkdsk.msx2.scr </dev/null >/dev/null 2>&1
	$(DOSTOOL) same $(TB)/mkdsk.msx2.scr tests/mkdsk.msx2.out
	$(DOSTOOL) cp tests/mkdsk.msx2.out $@

$(TB)/fdisk.msx2.ok: $(BUILD)/msxdos.dsk tests/fdisk.msx2.out $(DOSTOOL)
	$(DOSTOOL) mkdir $(TB)
	$(DOSTOOL) rm $(TB)/fdisk.msx2.scr
	$(DOSTOOL) cp $(BUILD)/msxdos.dsk $(TB)/fdisk.dsk
	$(FMSXHEAD) -frames 7500 -ram 128k -msx2 -keys '$(FDISKKEYS)' -diska $(TB)/fdisk.dsk \
	    -dumpscreen $(TB)/fdisk.msx2.scr </dev/null >/dev/null 2>&1
	$(DOSTOOL) same $(TB)/fdisk.msx2.scr tests/fdisk.msx2.out
	$(DOSTOOL) cp tests/fdisk.msx2.out $@

$(TB)/basic-dsk.msx2.ok: $(BUILD)/msxdos.dsk tests/basic-dsk.msx2.out $(DOSTOOL)
	$(DOSTOOL) mkdir $(TB)
	$(DOSTOOL) rm $(TB)/basic-dsk.msx2.scr
	$(DOSTOOL) cp $(BUILD)/msxdos.dsk $(TB)/basic-dsk.dsk
	$(FMSXHEAD) -frames 16000 -ram 128k -msx2 -keys '$(BASICDSKKEYS)' -diska $(TB)/basic-dsk.dsk \
	    -dumpscreen $(TB)/basic-dsk.msx2.scr </dev/null >/dev/null 2>&1
	$(DOSTOOL) same $(TB)/basic-dsk.msx2.scr tests/basic-dsk.msx2.out
	$(DOSTOOL) cp tests/basic-dsk.msx2.out $@

# A 128 KiB MSX1 behind a DOS 1 disk ROM: IO.SYS brings its own mapper
# support and installs the same kernel, which loads the complete COMMAND.COM.
DISKONLY1KEYS = 3400:v,3414:e,3428:r,3442:RETURN
$(TB)/disk-only-boot.msx1.ok: $(TB)/disk-only.dsk tests/disk-only-boot.msx1.out $(DOSTOOL)
	$(DOSTOOL) rm $(TB)/disk-only-boot.msx1.scr
	$(DOSTOOL) cp $(TB)/disk-only.dsk $(TB)/disk-only1.dsk
	$(FMSXHEAD) -frames 4000 -ram 128k -msx1 -diska $(TB)/disk-only1.dsk \
	    -keys '$(DISKONLY1KEYS)' -dumpscreen $(TB)/disk-only-boot.msx1.scr </dev/null >/dev/null 2>&1
	$(DOSTOOL) same $(TB)/disk-only-boot.msx1.scr tests/disk-only-boot.msx1.out
	$(DOSTOOL) cp tests/disk-only-boot.msx1.out $@

$(TB)/driver-overlay.o: sys/overlay.c $(SHDRS) kernel/kvar.h kernel/version.h $(DOSTOOL)
	$(DOSTOOL) mkdir $(TB)
	$(ALEFC) $(SFLAGS) -DTEST_DRIVER -c -o $@ sys/overlay.c

$(TB)/driver/IO.SYS: $(IODIR)/reloc.o $(TB)/driver-overlay.o $(IODIR)/dos1.o $(IODIR)/ref.o $(IODIR)/real.o $(IODIR)/messages.o
	$(DOSTOOL) mkdir $(TB)/driver
	$(ALEFC) $(SFLAGS) --org=0x100 -o $@ $(IODIR)/reloc.o $(TB)/driver-overlay.o $(IODIR)/dos1.o \
	    $(IODIR)/ref.o $(IODIR)/real.o $(IODIR)/messages.o

$(TB)/driver.dsk: $(BIN)/mkdsk $(BUILD)/boot/bootsect.bin $(TB)/driver/IO.SYS $(SYSDIR)/MSXDOS.SYS $(CB)/COMMAND.COM
	$(BIN)/mkdsk -o $@ -size $(DISKSIZE) -boot $(BUILD)/boot/bootsect.bin \
	    -label MSXDOS $(TB)/driver/IO.SYS $(SYSDIR)/MSXDOS.SYS $(CB)/COMMAND.COM

$(TB)/kernel-driver.msx2.ok: $(TB)/driver.dsk tests/kernel-driver.out $(DOSTOOL)
	$(DOSTOOL) rm $(TB)/kernel-driver.prn
	$(FMSXHEAD) -frames 1000 -ram 256k -printer $(TB)/kernel-driver.prn -msx2 \
	    -diska $(TB)/driver.dsk </dev/null >/dev/null 2>&1
	$(DOSTOOL) same $(TB)/kernel-driver.prn tests/kernel-driver.out
	$(DOSTOOL) cp tests/kernel-driver.out $@

# BASIC must replace the DOS page-1 RAM with the Disk ROM, and CALL SYSTEM
# must boot the same COMMAND.COM again: the DOS 1 mode (64 KB, no mapper,
# the disk ROM's BASIC) and the full kernel (MSX2, 128 KB).
BASICKEYS = 1500:b,1520:a,1540:s,1560:i,1580:c,1600:RETURN,3000:c,3020:a,3040:l,3060:l,3080:SPACE,3100:s,3120:y,3140:s,3160:t,3180:e,3200:m,3220:RETURN
BASICRAM_msx1 = 64k
BASICRAM_msx2 = 128k

$(TB)/basic-roundtrip.%.ok: $(TESTDSK) tests/basic-roundtrip.%.out $(DOSTOOL)
	$(DOSTOOL) rm $(TB)/basic-roundtrip.$*.scr
	$(call DSKRUN,6000,$(BASICKEYS)) -ram $(BASICRAM_$*) -$* \
	    -diska $(TESTDSK) -dumpscreen $(TB)/basic-roundtrip.$*.scr </dev/null >/dev/null 2>&1
	$(DOSTOOL) same $(TB)/basic-roundtrip.$*.scr tests/basic-roundtrip.$*.out
	$(DOSTOOL) cp tests/basic-roundtrip.$*.out $@

# The source takes 460 clusters; with those of the system files, it leaves
# a few free (with room for them to grow). The copy must fail without publishing a partial entry or
# losing clusters.
$(TB)/FULLSRC.BIN: $(DOSTOOL)
	$(DOSTOOL) mkdir $(TB)
	$(DOSTOOL) fill 471040 $@

$(TB)/full.dsk: $(BIN)/mkdsk $(BUILD)/boot/bootsect.bin $(SYSFILES) $(TB)/FULLSRC.BIN
	$(BIN)/mkdsk -o $@ -size 720 -boot $(BUILD)/boot/bootsect.bin -label MSXDOS \
	    $(SYSFILES) $(TB)/FULLSRC.BIN

FULLKEYS = 1500:c,1520:o,1540:p,1560:y,1580:SPACE,1600:f,1620:u,1640:l,1660:l,1680:s,1700:r,1720:c,1740:.,1760:b,1780:i,1800:n,1820:SPACE,1840:s,1860:e,1880:c,1900:o,1920:n,1940:d,1960:.,1980:b,2000:i,2020:n,2040:RETURN,13000:d,13020:i,13040:r,13060:RETURN

$(TB)/full.msx1.ok: $(TB)/full.dsk tests/full.msx1.out $(DOSTOOL)
	$(DOSTOOL) rm $(TB)/full.msx1.scr
	$(DOSTOOL) cp $(TB)/full.dsk $(TB)/full1.dsk
	$(FMSXHEAD) -frames 16000 -keys '$(FULLKEYS)' -diska $(TB)/full1.dsk -msx1 \
	    -dumpscreen $(TB)/full.msx1.scr </dev/null >/dev/null 2>&1
	$(DOSTOOL) same $(TB)/full.msx1.scr tests/full.msx1.out
	$(DOSTOOL) fatcheck $(TB)/full1.dsk
	$(DOSTOOL) cp tests/full.msx1.out $@

# 38 clusters of 1 KB beyond the system files: the free space of the
# 720 KB FAT12 floppy, counted by DIR, matches the FAT.
$(TB)/FATTEST.BIN: $(DOSTOOL)
	$(DOSTOOL) mkdir $(TB)
	$(DOSTOOL) fill 38912 $@

$(TB)/free510.dsk: $(BIN)/mkdsk $(BUILD)/boot/bootsect.bin $(SYSFILES) $(TB)/FATTEST.BIN
	$(BIN)/mkdsk -o $@ -size 720 -boot $(BUILD)/boot/bootsect.bin -label MSXDOS \
	    $(SYSFILES) $(TB)/FATTEST.BIN

$(TB)/free510.%.ok: $(TB)/free510.dsk tests/free510.%.out $(DOSTOOL)
	$(DOSTOOL) rm $(TB)/free510.$*.scr
	$(DOSTOOL) cp $(TB)/free510.dsk $(TB)/free510.$*.dsk
	$(call DSKRUN,3000,1500:d$(,)1520:i$(,)1540:r$(,)1560:RETURN) \
	    -diska $(TB)/free510.$*.dsk -$* -dumpscreen $(TB)/free510.$*.scr </dev/null >/dev/null 2>&1
	$(DOSTOOL) same $(TB)/free510.$*.scr tests/free510.$*.out
	$(DOSTOOL) fatcheck $(TB)/free510.$*.dsk
	$(DOSTOOL) cp tests/free510.$*.out $@

MEMKEYS = 1500:m,1520:e,1540:m,1560:o,1580:r,1600:y,1620:RETURN

$(TB)/memory.%.ok: $(TESTDSK) tests/memory.%.out $(DOSTOOL)
	$(DOSTOOL) rm $(TB)/memory.$*.scr
	$(FMSXHEAD) -frames 4300 -ram 128k -$* -keys "`$(DOSTOOL) keys 1100 '$(MEMKEYS)'`" -diska $(TESTDSK) \
	    -dumpscreen $(TB)/memory.$*.scr </dev/null >/dev/null 2>&1
	$(DOSTOOL) same $(TB)/memory.$*.scr tests/memory.$*.out
	$(DOSTOOL) cp tests/memory.$*.out $@

# Real RAM on the MSX1, from the floppy. 32/48 KB cannot hold the system;
# 64 KB stays in the DOS 1 mode of the Disk ROM; 128 KB installs the kernel
# of the port.
$(TB)/ram32.msx1.ok: $(TESTDSK) tests/ramlow.msx1.out $(DOSTOOL)
	$(DOSTOOL) rm $(TB)/ram32.msx1.scr
	$(FMSXHEAD) -frames 2400 -ram 32k -msx1 -diska $(TESTDSK) \
	    -dumpscreen $(TB)/ram32.msx1.scr </dev/null >/dev/null 2>&1
	$(DOSTOOL) same $(TB)/ram32.msx1.scr tests/ramlow.msx1.out
	$(DOSTOOL) cp tests/ramlow.msx1.out $@

$(TB)/ram48.msx1.ok: $(TESTDSK) tests/ramlow.msx1.out $(DOSTOOL)
	$(DOSTOOL) rm $(TB)/ram48.msx1.scr
	$(FMSXHEAD) -frames 2400 -ram 48k -msx1 -diska $(TESTDSK) \
	    -dumpscreen $(TB)/ram48.msx1.scr </dev/null >/dev/null 2>&1
	$(DOSTOOL) same $(TB)/ram48.msx1.scr tests/ramlow.msx1.out
	$(DOSTOOL) cp tests/ramlow.msx1.out $@

$(TB)/ram64.msx1.ok: $(TESTDSK) tests/ram64.msx1.out $(DOSTOOL)
	$(DOSTOOL) rm $(TB)/ram64.msx1.scr
	$(FMSXHEAD) -frames 2400 -ram 64k -msx1 -diska $(TESTDSK) \
	    -dumpscreen $(TB)/ram64.msx1.scr </dev/null >/dev/null 2>&1
	$(DOSTOOL) same $(TB)/ram64.msx1.scr tests/ram64.msx1.out
	$(DOSTOOL) cp tests/ram64.msx1.out $@

$(TB)/ram128.msx1.ok: $(TESTDSK) tests/ram128.msx1.out $(DOSTOOL)
	$(DOSTOOL) rm $(TB)/ram128.msx1.scr
	$(FMSXHEAD) -frames 3500 -ram 128k -msx1 -diska $(TESTDSK) \
	    -dumpscreen $(TB)/ram128.msx1.scr </dev/null >/dev/null 2>&1
	$(DOSTOOL) same $(TB)/ram128.msx1.scr tests/ram128.msx1.out
	$(DOSTOOL) cp tests/ram128.msx1.out $@

# A machine with no clock chip (-nortc): the kernel must see it, start at
# 1-1-1984, keep the date that DATE gives it and show the time 0:00:00
NORTCKEYS = 3000:d,3014:a,3028:t,3042:e,3056:RETURN,3370:RETURN,3584:d,3598:a,3612:t,3626:e,3640:SPACE,3654:1,3668:2,3682:-,3696:2,3710:5,3724:-,3738:9,3752:9,3766:RETURN,3980:d,3994:a,4008:t,4022:e,4036:RETURN,4350:RETURN,4564:t,4578:i,4592:m,4606:e,4620:RETURN,4934:RETURN
$(TB)/no-rtc.msx1.ok: $(BUILD)/msxdos.dsk tests/no-rtc.msx1.out $(DOSTOOL)
	$(DOSTOOL) mkdir $(TB)
	$(DOSTOOL) rm $(TB)/no-rtc.msx1.scr
	$(DOSTOOL) cp $(BUILD)/msxdos.dsk $(TB)/no-rtc.dsk
	$(FMSXHEAD) -frames 5400 -ram 128k -msx1 -nortc -keys '$(NORTCKEYS)' -diska $(TB)/no-rtc.dsk \
	    -dumpscreen $(TB)/no-rtc.msx1.scr </dev/null >/dev/null 2>&1
	$(DOSTOOL) same $(TB)/no-rtc.msx1.scr tests/no-rtc.msx1.out
	$(DOSTOOL) cp tests/no-rtc.msx1.out $@

# Structural FAT16 image: checks both FATs, files, directory, chains and
# free space without depending on the floppy geometry of the BIOS.
$(TB)/fat16.dsk: $(BIN)/mkdsk $(SYSFILES) tests/files/CONFIG.SYS
	$(DOSTOOL) mkdir $(TB)
	$(BIN)/mkdsk -o $@ -size 32768 -label MSXDOS $(SYSFILES) \
	    -d ETC tests/files/CONFIG.SYS

$(TB)/fat16.ok: $(TB)/fat16.dsk $(DOSTOOL)
	$(DOSTOOL) fatcheck $<
	$(DOSTOOL) cp tests/files/CONFIG.SYS $@

# VER and DIR typed at the prompt (stock.*)
DOSKEYS   = 1500:v,1520:e,1540:r,1560:RETURN,1900:d,1920:i,1940:r,1960:SPACE,1980:m,2000:s,2020:x,2040:d,2060:o,2080:s,2100:.,2120:s,2140:y,2160:s,2180:RETURN
# the floppy of these tests has only the two system files: DIR does not
# change when the floppy of the port gets files
DOSRUN    = $(FMSXHEAD) -frames 3500 -keys '$(DOSKEYS)' -diska $(TESTDSK)

$(TESTDSK): $(BIN)/mkdsk $(BUILD)/boot/bootsect.bin $(SYSFILES)
	$(DOSTOOL) mkdir $(TB)
	$(BIN)/mkdsk -o $@ -size $(DISKSIZE) -boot $(BUILD)/boot/bootsect.bin -label MSXDOS $(SYSFILES)

# A C program (tests/args.c, with the library of tools/clib) run from the
# prompt: on the 64 KiB MSX1 through the FCB commands of the DOS 1 mode, on
# the MSX2 through the complete interpreter on the kernel of the port
PROGDSK   = $(TB)/prog.dsk
PROGKEYS  = 1500:a,1514:r,1528:g,1542:s,1556:SPACE,1570:x,1584:SPACE,1598:y,1612:z,1626:RETURN,2400:v,2414:e,2428:r,2442:RETURN

$(TB)/ARGS.COM: tests/args.c $(YB)/lib_crt0.o $(YB)/lib_asmcall.o $(YB)/lib_printf.o $(YB)/lib_libc.o
	$(DOSTOOL) mkdir $(TB)
	$(ALEFC) $(YFLAGS) -c -o $(TB)/args.o tests/args.c
	$(ALEFC) $(YFLAGS) --org=0x100 -o $@ $(YB)/lib_crt0.o $(YB)/lib_asmcall.o $(TB)/args.o $(YB)/lib_printf.o $(YB)/lib_libc.o

$(PROGDSK): $(BIN)/mkdsk $(BUILD)/boot/bootsect.bin $(SYSFILES) $(TB)/ARGS.COM
	$(BIN)/mkdsk -o $@ -size $(DISKSIZE) -boot $(BUILD)/boot/bootsect.bin -label MSXDOS $(SYSFILES) $(TB)/ARGS.COM

$(TB)/prog.%.ok: $(PROGDSK) tests/prog.%.out $(DOSTOOL)
	$(DOSTOOL) rm $(TB)/prog.$*.scr
	$(call DSKRUN,3000,$(PROGKEYS)) -diska $(PROGDSK) -$* \
	    -dumpscreen $(TB)/prog.$*.scr </dev/null >/dev/null 2>&1
	$(DOSTOOL) same $(TB)/prog.$*.scr tests/prog.$*.out
	$(DOSTOOL) cp tests/prog.$*.out $@

# CONFIG.SYS and AUTOEXEC.BAT (tests/files) at boot, and the directory
# commands (MD, RNDIR, CD, RD with a path): on the 64 KiB MSX1 through the
# commands of the DOS 1 mode, on the MSX2 through the complete interpreter
DIRSKEYS  = 2600:s,2614:e,2628:t,2642:RETURN,3142:m,3156:d,3170:SPACE,3184:o,3198:l,3212:d,3226:RETURN,3726:r,3740:n,3754:d,3768:i,3782:r,3796:SPACE,3810:o,3824:l,3838:d,3852:SPACE,3866:n,3880:e,3894:w,3908:RETURN,4408:m,4422:d,4436:SPACE,4450:n,4464:e,4478:w,4492:\,4506:s,4520:u,4534:b,4548:RETURN,5048:c,5062:d,5076:SPACE,5090:n,5104:e,5118:w,5132:\,5146:s,5160:u,5174:b,5188:RETURN,5688:c,5702:d,5716:SPACE,5730:\,5744:RETURN,6244:r,6258:d,6272:SPACE,6286:n,6300:e,6314:w,6328:\,6342:s,6356:u,6370:b,6384:RETURN,6884:r,6898:d,6912:SPACE,6926:n,6940:e,6954:w,6968:RETURN,7468:c,7482:d,7496:SPACE,7510:n,7524:e,7538:w,7552:RETURN,8052:d,8066:i,8080:r,8094:SPACE,8108:c,8122:o,8136:n,8150:f,8164:i,8178:g,8192:.,8206:s,8220:y,8234:s,8248:RETURN

$(DIRSDSK): $(BIN)/mkdsk $(BUILD)/boot/bootsect.bin $(SYSFILES) tests/files/CONFIG.SYS tests/files/AUTOEXEC.BAT
	$(DOSTOOL) mkdir $(TB)
	$(BIN)/mkdsk -o $@ -size $(DISKSIZE) -boot $(BUILD)/boot/bootsect.bin -label MSXDOS $(SYSFILES) \
	    tests/files/CONFIG.SYS tests/files/AUTOEXEC.BAT

# A batch file with IF, FOR and GOTO (tests/files/TEST.BAT), in the DOS 1 mode
BATCHDSK  = $(TB)/batch.dsk
BATCHKEYS = 2400:t,2414:e,2428:s,2442:t,2456:SPACE,2470:a,2484:RETURN

$(BATCHDSK): $(BIN)/mkdsk $(BUILD)/boot/bootsect.bin $(SYSFILES) tests/files/CONFIG.SYS tests/files/TEST.BAT
	$(DOSTOOL) mkdir $(TB)
	$(BIN)/mkdsk -o $@ -size $(DISKSIZE) -boot $(BUILD)/boot/bootsect.bin -label MSXDOS $(SYSFILES) \
	    tests/files/CONFIG.SYS tests/files/TEST.BAT

$(TB)/batch.%.ok: $(BATCHDSK) tests/batch.%.out $(DOSTOOL)
	$(DOSTOOL) rm $(TB)/batch.$*.scr
	$(call DSKRUN,5200,$(BATCHKEYS)) -diska $(BATCHDSK) -$* \
	    -dumpscreen $(TB)/batch.$*.scr </dev/null >/dev/null 2>&1
	$(DOSTOOL) same $(TB)/batch.$*.scr tests/batch.$*.out
	$(DOSTOOL) cp tests/batch.$*.out $@

$(TB)/dirs.%.ok: $(DIRSDSK) tests/dirs.%.out $(DOSTOOL)
	$(DOSTOOL) cp $(DIRSDSK) $(TB)/dirs.$*.dsk
	$(DOSTOOL) rm $(TB)/dirs.$*.scr
	$(call DSKRUN,8600,$(DIRSKEYS)) -diska $(TB)/dirs.$*.dsk -$* \
	    -dumpscreen $(TB)/dirs.$*.scr </dev/null >/dev/null 2>&1
	$(DOSTOOL) same $(TB)/dirs.$*.scr tests/dirs.$*.out
	$(DOSTOOL) fatcheck $(TB)/dirs.$*.dsk
	$(DOSTOOL) cp tests/dirs.$*.out $@

# The disk tools on the DOS 1 kernel (tools/lib/dos2on1.c), with a disk in
# B: FORMAT by the disk ROM; a volume id by FIXDISK, and UNDEL after a DEL of
# the shell; a whole copy, and DELALL refused
# and the commands on the machine, and a program of another drive
DOS1CMDSKEYS = 1800:v,1814:e,1828:r,1842:i,1856:f,1870:y,1884:SPACE,1898:o,1912:n,1926:RETURN,2700:v,2714:e,2728:r,2742:i,2756:f,2770:y,2784:RETURN,3500:m,3514:o,3528:d,3542:e,3556:SPACE,3570:8,3584:0,3598:RETURN,4000:h,4014:e,4028:r,4042:t,4056:z,4070:SPACE,4084:5,4098:0,4112:RETURN,4900:m,4914:e,4928:m,4942:RETURN,5900:b,5914:SHIFT*8,5916:;,5928:RETURN,6200:a,6214:SHIFT*8,6216:;,6228:\,6242:t,6256:o,6270:o,6284:l,6298:s,6312:\,6326:c,6340:h,6354:k,6368:d,6382:s,6396:k,6410:SPACE,6424:b,6438:SHIFT*8,6440:;,6452:RETURN,7500:v,7514:e,7528:r,7542:i,7556:f,7570:y,7584:SPACE,7598:o,7612:f,7626:f,7640:RETURN,8300:d,8314:i,8328:r,8342:RETURN
DOS1FORMATKEYS = 1800:f,1814:o,1828:r,1842:m,1856:a,1870:t,1884:SPACE,1898:b,1912:SHIFT*8,1914:;,1926:RETURN,2400:2,2700:y,3700:d,3714:i,3728:r,3742:SPACE,3756:b,3770:SHIFT*8,3772:;,3784:RETURN,4100:c,4114:h,4128:k,4142:d,4156:s,4170:k,4184:SPACE,4198:b,4212:SHIFT*8,4214:;,4226:RETURN
DOS1UNDELKEYS = 1800:f,1814:i,1828:x,1842:d,1856:i,1870:s,1884:k,1898:SPACE,1912:b,1926:SHIFT*8,1928:;,1940:SPACE,1954:/,1968:s,1982:RETURN,2700:SPACE,3300:d,3314:e,3328:l,3342:SPACE,3356:b,3370:SHIFT*8,3372:;,3384:SHIFT*8,3386:8,3398:.,3412:SHIFT*8,3414:8,3426:RETURN,3650:y,3900:u,3914:n,3928:d,3942:e,3956:l,3970:SPACE,3984:b,3998:SHIFT*8,4000:;,4012:RETURN,5400:d,5414:i,5428:r,5442:SPACE,5456:b,5470:SHIFT*8,5472:;,5484:RETURN,5900:c,5914:h,5928:k,5942:d,5956:s,5970:k,5984:SPACE,5998:b,6012:SHIFT*8,6014:;,6026:RETURN
DOS1UNDELFCBKEYS = 1800:f,1814:i,1828:x,1842:d,1856:i,1870:s,1884:k,1898:SPACE,1912:b,1926:SHIFT*8,1928:;,1940:SPACE,1954:/,1968:s,1982:RETURN,2796:SPACE,3410:b,3424:SHIFT*8,3426:;,3438:f,3452:c,3466:b,3480:d,3494:e,3508:l,3522:RETURN,4436:d,4450:i,4464:r,4478:SPACE,4492:b,4506:SHIFT*8,4508:;,4520:RETURN,4934:u,4948:n,4962:d,4976:e,4990:l,5004:SPACE,5018:b,5032:SHIFT*8,5034:;,5046:RETURN,6560:d,6574:i,6588:r,6602:SPACE,6616:b,6630:SHIFT*8,6632:;,6644:RETURN,7158:c,7172:h,7186:k,7200:d,7214:s,7228:k,7242:SPACE,7256:b,7270:SHIFT*8,7272:;,7284:RETURN
# FOR with a command of the second part of the shell, a program, ^ and >
DOS1FORKEYS = 1800:m,1814:d,1828:SPACE,1842:x,1856:a,1870:SPACE,1884:x,1898:b,1912:SPACE,1926:x,1940:c,1954:RETURN,2768:f,2782:o,2796:r,2810:SPACE,2824:SHIFT*8,2826:5,2838:a,2852:SPACE,2866:i,2880:n,2894:SPACE,2908:SHIFT*8,2910:9,2922:x,2936:a,2950:SPACE,2964:x,2978:b,2992:SPACE,3006:x,3020:c,3034:SHIFT*8,3036:0,3048:SPACE,3062:d,3076:o,3090:SPACE,3104:r,3118:d,3132:SPACE,3146:SHIFT*8,3148:5,3160:a,3174:RETURN,6188:f,6202:o,6216:r,6230:SPACE,6244:SHIFT*8,6246:5,6258:a,6272:SPACE,6286:i,6300:n,6314:SPACE,6328:SHIFT*8,6330:9,6342:h,6356:e,6370:l,6384:p,6398:SPACE,6412:x,6426:a,6440:SHIFT*8,6442:0,6454:SPACE,6468:d,6482:o,6496:SPACE,6510:x,6524:d,6538:i,6552:r,6566:SPACE,6580:SHIFT*8,6582:5,6594:a,6608:SPACE,6622:SHIFT*8,6624:6,6636:e,6650:c,6664:h,6678:o,6692:SPACE,6706:e,6720:n,6734:d,6748:RETURN,10362:f,10376:o,10390:r,10404:SPACE,10418:SHIFT*8,10420:5,10432:a,10446:SPACE,10460:i,10474:n,10488:SPACE,10502:SHIFT*8,10504:9,10516:1,10530:SPACE,10544:2,10558:SHIFT*8,10560:0,10572:SPACE,10586:d,10600:o,10614:SPACE,10628:e,10642:c,10656:h,10670:o,10684:SPACE,10698:n,10712:SHIFT*8,10714:5,10726:a,10740:SHIFT*8,10742:.,10754:r,10768:.,10782:t,10796:x,10810:t,10824:RETURN,11738:t,11752:y,11766:p,11780:e,11794:SPACE,11808:r,11822:.,11836:t,11850:x,11864:t,11878:RETURN
# CD - after PUSHD, POPD and a program, and to the drive before
DOS1CDBACKKEYS = 1800:c,1814:d,1828:SPACE,1842:h,1856:e,1870:l,1884:p,1898:RETURN,2212:p,2226:u,2240:s,2254:h,2268:d,2282:SPACE,2296:b,2310:SHIFT*8,2312:;,2324:\,2338:t,2352:o,2366:o,2380:l,2394:s,2408:RETURN,3722:c,3736:d,3750:SPACE,3764:-,3778:RETURN,4292:c,4306:d,4320:SPACE,4334:-,4348:RETURN,4862:p,4876:o,4890:p,4904:d,4918:RETURN,6032:c,6046:d,6060:SPACE,6074:-,6088:RETURN,6602:x,6616:d,6630:i,6644:r,6658:SPACE,6672:a,6686:SHIFT*8,6688:;,6700:\,6714:h,6728:e,6742:l,6756:p,6770:RETURN,8484:c,8498:d,8512:SPACE,8526:-,8540:RETURN,9054:c,9068:d,9082:d,9096:SPACE,9110:b,9124:SHIFT*8,9126:;,9138:RETURN,9752:c,9766:d,9780:SPACE,9794:-,9808:RETURN
DOS1COPYKEYS = 1800:d,1814:i,1828:s,1842:k,1856:c,1870:o,1884:p,1898:y,1912:SPACE,1926:a,1940:SHIFT*8,1942:;,1954:SPACE,1968:b,1982:SHIFT*8,1984:;,1996:SPACE,2010:/,2024:x,2038:RETURN,5600:d,5614:e,5628:l,5642:a,5656:l,5670:l,5684:SPACE,5698:b,5712:SHIFT*8,5714:;,5726:RETURN,6300:n,6700:c,6714:h,6728:k,6742:d,6756:s,6770:k,6784:SPACE,6798:b,6812:SHIFT*8,6814:;,6826:RETURN
$(TB)/dos1-b.dsk: tests/files/FLOW.BAT $(BIN)/mkdsk $(DOSTOOL)
	$(DOSTOOL) mkdir $(TB)
	$(BIN)/mkdsk -o $@ -size 720 -label OLD tests/files/FLOW.BAT >/dev/null
# and the tools of the files, the lines of the shell (aliases, variables, < > |)
# and the commands of the drives, with another disk in B:
DOS1FILETOOLSKEYS = 1800:c,1814:d,1828:SPACE,1842:t,1856:o,1870:o,1884:l,1898:s,1912:RETURN,2500:f,2514:s,2528:i,2542:z,2556:e,2570:SPACE,2584:b,2598:SHIFT*8,2600:;,2612:f,2626:SPACE,2640:3,2654:k,2668:RETURN,3700:c,3714:o,3728:n,3742:c,3756:l,3770:u,3784:s,3798:SPACE,3812:b,3826:SHIFT*8,3828:;,3840:f,3854:RETURN,4900:m,4914:k,4928:d,4942:s,4956:k,4970:SPACE,4984:b,4998:SHIFT*8,5000:;,5012:i,5026:.,5040:d,5054:s,5068:k,5082:SPACE,5096:1,5110:0,5124:0,5138:k,5152:RETURN,6500:x,6514:c,6528:o,6542:p,6556:y,6570:SPACE,6584:b,6598:SHIFT*8,6600:;,6612:f,6626:SPACE,6640:b,6654:SHIFT*8,6656:;,6668:g,6682:RETURN,8300:x,8314:d,8328:i,8342:r,8356:SPACE,8370:b,8384:SHIFT*8,8386:;,8398:RETURN
DOS1EDLINKEYS = 1800:t,1814:o,1828:o,1842:l,1856:s,1870:\,1884:e,1898:d,1912:l,1926:i,1940:n,1954:SPACE,1968:b,1982:SHIFT*8,1984:;,1996:l,2010:i,2024:n,2038:e,2052:s,2066:.,2080:t,2094:x,2108:t,2122:RETURN,3800:1,3814:RETURN,4300:n,4314:e,4328:w,4342:RETURN,4800:e,4814:RETURN,6100:t,6114:y,6128:p,6142:e,6156:SPACE,6170:b,6184:SHIFT*8,6186:;,6198:l,6212:i,6226:n,6240:e,6254:s,6268:.,6282:t,6296:x,6310:t,6324:RETURN
DOS1REDIRKEYS = 1800:b,1814:SHIFT*8,1816:;,1828:RETURN,2200:i,2214:o,2228:RETURN,4700:e,4714:c,4728:h,4742:o,4756:SPACE,4770:a,4784:SPACE,4798:b,4812:SHIFT*8,4814:\,4826:i,4840:n,4854:p,4868:u,4882:t,4896:SPACE,4910:SHIFT*8,4912:5,4924:SHIFT*8,4926:5,4938:v,4952:RETURN,5900:e,5914:c,5928:h,5942:o,5956:SPACE,5970:SHIFT*8,5972:[,5984:SHIFT*8,5986:5,5998:v,6012:SHIFT*8,6014:5,6026:SHIFT*8,6028:],6040:RETURN,6500:a,6514:SHIFT*8,6516:;,6528:\,6542:t,6556:o,6570:o,6584:l,6598:s,6612:\,6626:x,6640:d,6654:i,6668:r,6682:SPACE,6696:b,6710:SHIFT*8,6712:;,6724:SPACE,6738:SHIFT*8,6740:.,6752:b,6766:SHIFT*8,6768:;,6780:x,6794:RETURN,7800:t,7814:y,7828:p,7842:e,7856:SPACE,7870:x,7884:RETURN
DOS1ALIASKEYS = 1800:b,1814:SHIFT*8,1816:;,1828:a,1842:l,1856:RETURN,2500:t,2514:w,2528:o,2542:SPACE,2556:x,2570:SPACE,2584:y,2598:RETURN,3900:a,3914:l,3928:i,3942:a,3956:s,3970:SPACE,3984:.,3998:t,4012:x,4026:t,4040:=,4054:t,4068:y,4082:p,4096:e,4110:RETURN,4700:b,4714:SHIFT*8,4716:;,4728:l,4742:i,4756:n,4770:e,4784:s,4798:.,4812:t,4826:x,4840:t,4854:RETURN,5300:h,5314:i,5328:s,5342:t,5356:o,5370:r,5384:y,5398:RETURN,6100:a,6114:l,6128:i,6142:a,6156:s,6170:SPACE,6184:t,6198:w,6212:o,6226:RETURN
DOS1DRIVESKEYS = 1800:l,1814:o,1828:c,1842:k,1856:SPACE,1870:b,1884:SHIFT*8,1886:;,1898:SPACE,1912:o,1926:n,1940:RETURN,2600:l,2614:o,2628:c,2642:k,2656:RETURN,3300:d,3314:s,3328:k,3342:c,3356:h,3370:k,3384:SPACE,3398:o,3412:f,3426:f,3440:RETURN,4100:b,4114:o,4128:o,4142:t,4156:RETURN,4800:b,4814:u,4828:f,4842:f,4856:e,4870:r,4884:s,4898:SPACE,4912:2,4926:RETURN,5600:a,5614:s,5628:s,5642:i,5656:g,5670:n,5684:SPACE,5698:b,5712:SHIFT*8,5714:;,5726:SPACE,5740:a,5754:SHIFT*8,5756:;,5768:RETURN,6400:v,6414:o,6428:l,6442:SPACE,6456:b,6470:SHIFT*8,6472:;,6484:RETURN,7300:d,7314:r,7328:v,7342:i,7356:n,7370:f,7384:o,7398:RETURN,8200:b,8214:u,8228:f,8242:f,8256:e,8270:r,8284:s,8298:RETURN
$(TB)/dos1-io.dsk: tests/files/IO.BAT tests/files/AL.BAT tests/files/LINES.TXT $(BIN)/mkdsk $(DOSTOOL)
	$(DOSTOOL) mkdir $(TB)
	$(BIN)/mkdsk -o $@ -size 720 -label IO tests/files/IO.BAT tests/files/AL.BAT tests/files/LINES.TXT >/dev/null
# files deleted with an FCB, by a program that is one of them, and recovered
$(TB)/FCBDEL.COM: tests/fcbdel.c $(YB)/lib_crt0.o $(YB)/lib_asmcall.o $(YB)/lib_libc.o
	$(DOSTOOL) mkdir $(TB)
	$(ALEFC) $(YFLAGS) -c -o $(TB)/fcbdel.o tests/fcbdel.c
	$(ALEFC) $(YFLAGS) --org=0x100 -o $@ $(YB)/lib_crt0.o $(YB)/lib_asmcall.o $(TB)/fcbdel.o $(YB)/lib_libc.o
$(TB)/dos1-fcbdel.dsk: tests/files/FLOW.BAT NOTICE $(TB)/FCBDEL.COM $(BIN)/mkdsk
	$(BIN)/mkdsk -o $@ -size 720 -label OLD tests/files/FLOW.BAT NOTICE $(TB)/FCBDEL.COM >/dev/null
# name, frames, keys and the disk of B:
define DOS1DISKRULE
$(TB)/dos1-$(1).msx1.ok: $(BUILD)/msxdos.dsk $(or $(4),$(TB)/dos1-b.dsk) tests/dos1-$(1).msx1.out $(DOSTOOL)
	$(DOSTOOL) rm $(TB)/dos1-$(1).msx1.scr
	$(DOSTOOL) cp $(BUILD)/msxdos.dsk $(TB)/dos1-$(1).dsk
	$(DOSTOOL) cp $(or $(4),$(TB)/dos1-b.dsk) $(TB)/dos1-$(1)-b.dsk
	$(FMSXHEAD) -frames $(2) -ram 64k -msx1 -keys '$(3)' -diska $(TB)/dos1-$(1).dsk \
	    -diskb $(TB)/dos1-$(1)-b.dsk -dumpscreen $(TB)/dos1-$(1).msx1.scr </dev/null >/dev/null 2>&1
	$(DOSTOOL) same $(TB)/dos1-$(1).msx1.scr tests/dos1-$(1).msx1.out
	$(DOSTOOL) cp tests/dos1-$(1).msx1.out $$@
endef
$(eval $(call DOS1DISKRULE,cmds,8900,$(DOS1CMDSKEYS)))
$(eval $(call DOS1DISKRULE,format,5600,$(DOS1FORMATKEYS)))
$(eval $(call DOS1DISKRULE,undel,7400,$(DOS1UNDELKEYS)))
$(eval $(call DOS1DISKRULE,undelfcb,8598,$(DOS1UNDELFCBKEYS),$(TB)/dos1-fcbdel.dsk))
$(eval $(call DOS1DISKRULE,for,12492,$(DOS1FORKEYS)))
$(eval $(call DOS1DISKRULE,cdback,10422,$(DOS1CDBACKKEYS),$(BUILD)/msxdos.dsk))
$(eval $(call DOS1DISKRULE,copy,8200,$(DOS1COPYKEYS)))
$(eval $(call DOS1DISKRULE,filetools,9200,$(DOS1FILETOOLSKEYS),$(TB)/dos1-io.dsk))
$(eval $(call DOS1DISKRULE,edlin,7000,$(DOS1EDLINKEYS),$(TB)/dos1-io.dsk))
$(eval $(call DOS1DISKRULE,redir,8200,$(DOS1REDIRKEYS),$(TB)/dos1-io.dsk))
$(eval $(call DOS1DISKRULE,alias,6400,$(DOS1ALIASKEYS),$(TB)/dos1-io.dsk))
$(eval $(call DOS1DISKRULE,drives,9000,$(DOS1DRIVESKEYS),$(TB)/dos1-io.dsk))

# FORMAT /S on both kernels: the new disk of B: is copied over the one of A:,
# with its boot sector (which asks for a volume id there), and the machine
# starts from it
FORMATSKEYS_msx1 = 1800:f,1814:o,1828:r,1842:m,1856:a,1870:t,1884:SPACE,1898:b,1912:SHIFT*8,1914:;,1926:SPACE,1940:2,1954:SPACE,1968:/,1982:s,1996:SPACE,2010:/,2024:x,2038:RETURN,9000:f,9014:i,9028:x,9042:d,9056:i,9070:s,9084:k,9098:SPACE,9112:a,9126:SHIFT*8,9128:;,9140:SPACE,9154:/,9168:s,9182:RETURN,10600:SPACE,11400:d,11414:i,11428:s,11442:k,11456:c,11470:o,11484:p,11498:y,11512:SPACE,11526:b,11540:SHIFT*8,11542:;,11554:SPACE,11568:a,11582:SHIFT*8,11584:;,11596:SPACE,11610:/,11624:x,11638:SPACE,11652:/,11666:s,11680:RETURN,17400:r,17414:e,17428:s,17442:e,17456:t,17470:RETURN,20400:d,20414:i,20428:r,20442:RETURN
FORMATSKEYS_msx2 = 3000:f,3014:o,3028:r,3042:m,3056:a,3070:t,3084:SPACE,3098:b,3112:SHIFT*8,3114:;,3126:SPACE,3140:2,3154:SPACE,3168:/,3182:x,3196:SPACE,3210:/,3224:s,3238:RETURN,6500:f,6514:i,6528:x,6542:d,6556:i,6570:s,6584:k,6598:SPACE,6612:a,6626:SHIFT*8,6628:;,6640:SPACE,6654:/,6668:s,6682:RETURN,7300:SPACE,8000:d,8014:i,8028:s,8042:k,8056:c,8070:o,8084:p,8098:y,8112:SPACE,8126:b,8140:SHIFT*8,8142:;,8154:SPACE,8168:a,8182:SHIFT*8,8184:;,8196:SPACE,8210:/,8224:x,8238:SPACE,8252:/,8266:s,8280:RETURN,14000:r,14014:e,14028:s,14042:e,14056:t,14070:RETURN,17800:d,17814:i,17828:r,17842:RETURN
FORMATSOPTS_msx1 = -frames 21800 -ram 64k
FORMATSOPTS_msx2 = -frames 18600 -ram 256k
$(TB)/format-s.dsk: $(BUILD)/boot/bootsect.bin $(SYSFILES) $(XB)/FIXDISK.COM $(XB)/DISKCOPY.COM $(BIN)/mkdsk
	$(DOSTOOL) mkdir $(TB)
	$(BIN)/mkdsk -o $@ -size 720 -boot $(BUILD)/boot/bootsect.bin -label MSXDOS $(SYSFILES) \
	    $(XB)/FIXDISK.COM $(XB)/DISKCOPY.COM >/dev/null
$(TB)/format-s.%.ok: $(TB)/format-s.dsk $(TB)/dos1-b.dsk tests/format-s.%.out $(DOSTOOL)
	$(DOSTOOL) rm $(TB)/format-s.$*.scr
	$(DOSTOOL) cp $(TB)/format-s.dsk $(TB)/format-s.$*.dsk
	$(DOSTOOL) cp $(TB)/dos1-b.dsk $(TB)/format-s.$*-b.dsk
	$(FMSXHEAD) $(FORMATSOPTS_$*) -$* -keys '$(FORMATSKEYS_$*)' -diska $(TB)/format-s.$*.dsk \
	    -diskb $(TB)/format-s.$*-b.dsk -dumpscreen $(TB)/format-s.$*.scr </dev/null >/dev/null 2>&1
	$(DOSTOOL) same $(TB)/format-s.$*.scr tests/format-s.$*.out
	$(DOSTOOL) cp tests/format-s.$*.out $@

# In the DOS 1 mode programs return to COMMAND.COM, which is loaded again
# without losing the work area: the current directory stays, an MSX-DOS 2
# tool with the stack in page 0 warns about the version without bringing the
# system down, and XDIR lists through the shell's own directory code.
DOS1TOOLSKEYS = 1800:c,1814:d,1828:SPACE,1842:t,1856:o,1870:o,1884:l,1898:s,1912:RETURN,2812:k,2826:m,2840:o,2854:d,2868:e,2882:RETURN,3782:x,3796:d,3810:i,3824:r,3838:SPACE,3852:x,3866:d,3880:i,3894:r,3908:.,3922:c,3936:o,3950:m,3964:RETURN,4864:c,4878:d,4892:SPACE,4906:.,4920:.,4934:RETURN
$(TB)/dos1-tools.msx1.ok: $(BUILD)/msxdos.dsk tests/dos1-tools.msx1.out $(DOSTOOL)
	$(DOSTOOL) mkdir $(TB)
	$(DOSTOOL) rm $(TB)/dos1-tools.msx1.scr
	$(DOSTOOL) cp $(BUILD)/msxdos.dsk $(TB)/dos1-tools.dsk
	$(FMSXHEAD) -frames 6400 -ram 64k -msx1 -keys '$(DOS1TOOLSKEYS)' -diska $(TB)/dos1-tools.dsk \
	    -dumpscreen $(TB)/dos1-tools.msx1.scr </dev/null >/dev/null 2>&1
	$(DOSTOOL) same $(TB)/dos1-tools.msx1.scr tests/dos1-tools.msx1.out
	$(DOSTOOL) cp tests/dos1-tools.msx1.out $@

# The floppy of the port on the disk interface of the machine itself.  On
# the MSX1 (MSX-DOS 1) COMMAND.COM sees that the kernel is not the port's
# and stays with the FCB commands; on the MSX2, with the default 128 KiB of
# fMSX, IO.SYS installs the kernel of the port with the banks taking turns
# in a segment, and the installation, which reads banks from the disk,
# delays the prompt.
STOCKRUN_msx1 = $(DOSRUN)
STOCKRUN_msx2 = $(FMSXHEAD) -frames 4600 -keys '$(STOCKKEYS_msx2)' -diska $(TESTDSK)
STOCKKEYS_msx2 = 2600:v,2620:e,2640:r,2660:RETURN,3000:d,3020:i,3040:r,3060:SPACE,3080:m,3100:s,3120:x,3140:d,3160:o,3180:s,3200:.,3220:s,3240:y,3260:s,3280:RETURN
$(TB)/stock.%.ok: $(TESTDSK) tests/stock.%.out $(DOSTOOL)
	$(DOSTOOL) mkdir $(TB)
	$(DOSTOOL) rm $(TB)/stock.$*.scr
	$(STOCKRUN_$*) -$* -dumpscreen $(TB)/stock.$*.scr </dev/null >/dev/null 2>&1
	$(DOSTOOL) same $(TB)/stock.$*.scr tests/stock.$*.out
	$(DOSTOOL) cp tests/stock.$*.out $@

# Opens the floppy in an emulator installed on the system. fMSX and openMSX
# are not dependencies of the project: make run uses whichever it finds on
# the PATH (fMSX first), and EMU=fmsx or EMU=openmsx chooses. In fMSX,
# MSX=msx1 or msx2; in openMSX, OPENMSX_MACHINE and OPENMSX_EXT (extensions,
# -ext).  The machine needs a floppy drive, which the openMSX default
# (C-BIOS) lacks: without OPENMSX_MACHINE, the first whose ROMs are in
# OPENMSX_ROMS (FS-A1ST, FS-A1FX), or the default if none is.
MSX      ?= msx2
OPENMSX_MACHINE ?= $(if $(wildcard $(OPENMSX_ROMS)/fs-a1st_*.rom),Panasonic_FS-A1ST,$(if $(wildcard $(OPENMSX_ROMS)/fs-a1fx_*.rom),Panasonic_FS-A1FX))
OPENMSX_EXT ?=
PATHDIRS  = $(subst :, ,$(PATH))
found     = $(firstword $(wildcard $(1) $(addsuffix /$(1),$(PATHDIRS))))
EMU      ?= $(if $(call found,$(FMSX)),fmsx,$(if $(call found,$(OPENMSX)),openmsx,none))

run: run-$(EMU)

run-fmsx: $(BUILD)/msxdos.dsk
	$(if $(call found,$(FMSX)),,$(error fMSX ($(FMSX)) is not installed))
	$(FMSX) -$(MSX) -diska $(BUILD)/msxdos.dsk

run-openmsx: $(BUILD)/msxdos.dsk
	$(if $(call found,$(OPENMSX)),,$(error openMSX ($(OPENMSX)) is not installed))
	$(OPENMSX) $(if $(OPENMSX_MACHINE),-machine $(OPENMSX_MACHINE)) \
	    $(addprefix -ext ,$(OPENMSX_EXT)) -diska $(BUILD)/msxdos.dsk

run-none:
	$(error no emulator found: install fMSX or openMSX, or give the executable in FMSX= or OPENMSX=)

clean: $(DOSTOOL)
	$(DOSTOOL) rm $(BUILD)
