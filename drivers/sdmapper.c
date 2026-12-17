__asm
	.text
/* Driver for the SD Mapper/Megaram (msxsdmapper), two SD cards */

/* Based on the SD Mapper/Megaram driver v1.0.7 */
/* Copyright (c) 2014 Fabio Belavenuto */
/* Enhanced by FRS */

/* This documentation describes Open Hardware and is licensed under the CERN OHL v. 1.1. */
/* You may redistribute and modify this documentation under the terms of the */
/* CERN OHL v.1.1. (http://ohwr.org/cernohl). This documentation is distributed */
/* WITHOUT ANY EXPRESS OR IMPLIED WARRANTY, INCLUDING OF MERCHANTABILITY, */
/* SATISFACTORY QUALITY AND FITNESS FOR A PARTICULAR PURPOSE. */
/* Please see the CERN OHL v.1.1 for applicable conditions */

/* (MSXDOS: a driver in RAM with the v3 driver interface, as */
/* SUNRISE.DRV; the hardware is reached through the slot of the */
/* interface, see the layer at the end.  Other changes: the total of */
/* blocks of a card is 32 bits, as (C_SIZE+1)*1024 of the CSD v2, so */
/* cards of more than 8 GB keep their size; a card is initialized again */
/* only after an error or after it was missing, and is then reported as */
/* changed; the R800 transfers, the screen set up and the STOP pause of */
/* the boot are not here.) */

/* Technical info: */
/* 4000h~47FFh	: SPI data transfer window (read/write) */
/* 4800h		: Interface status and card select register (read/write) */
/*	<read> */
/*	b0	: 0=SD card present on slot-0 */
/*	b1	: 0=SD card present on slot-1 */
/*	b2	: 0=Write protecton enabled for SD card slot-0 */
/*	b3	: 0=Write protecton enabled for SD card slot-1 */
/*	b4	: SW0 status. 0=RAM enabled, 1=RAM disabled */
/*	b5	: SW1 status. 0=RAM mode: MegaRAM, 1=RAM mode: Memory Mapper */
/*	b6	: Reserved for future use. Must be masked out from readings. */
/*	b7	: 1=SPI transfer busy. 0=No ongoing SPI transfer */
/*	<write> */
/*	b0	: SD card slot-0 chip-select (0=selected) */
/*	b1	: SD card slot-1 chip-select (0=selected) */

/* 6001h		: Mode configuration register (write only) */
/*	b0	: 0=ROM mode, SPI interface disabled, 1=SPI interface enabled */

/* (MSXDOS: the SD Mapper v2 (msxsdmapperv2) as well, found by TEST_SDM, */
/* as its driver v1.1.0 (Copyright (c) 2017, 2018 Fabio R. */
/* Schmidlin) describes it: */
/* 6000h~67FFh	: ASCII16 page of 4000h-7FFFh; the registers below */
/*		  are only there with page 7 */
/* 7B00h~7EFFh	: SPI data transfer window (read/write) */
/* 7FF0h		: Interface status and card select register (read/write) */
/*	<read>  If no SD card is selected: */
/*	b1	: SW1 status (Driver selection) */
/*	b0	: SW0 status. 0=RAM disabled, 1=RAM enabled */
/*		If any SD card is selected: */
/*	b2	: 1=Write protecton enabled for SD card-slot selected */
/*	b1	: 0=SD card present in the selected card-slot */
/*	b0	: 1=SD Card on slot selected changed since last read */
/*	<write> */
/*	b0	: SD card slot-0 chip-select (1=selected) */
/*	b1	: SD card slot-1 chip-select (1=selected) */
/* 7FF1h		: 8-bit timer (not used) */
/* With the RAM switch on, the flash is in subslot 0 and the mapper in */
/* subslot 1.) */

/* (org 0x4000 in a ROM; a .DRV is linked at 4100h) */
DRV_START:

VER_MAIN = 1
VER_SEC = 0
VER_REV = 7

/* --- driver_result_codes.inc (driver SDK) --- */

RESULT_OK = 0	/*Subfunction completed successfully */
RESULT_TRUNCATED_STRING = 1	/*Returned string was truncated */
RESULT_INVALID_DEVICE = 2	/*Specified device is invalid */
RESULT_INIT_ERROR = 3	/*Driver initialization failed */
RESULT_NOT_IMPLEMENTED = 0xFF	/*Subfunction not implemented */

/*----------------------------------------------------------------------------- */
/* SPI addresses. Check the Technical info above for the bit contents */

CHAVEIASPI = 0x6001	/* Mode config register */
PORTCFG = 0x4800	/* Interface status and card select register */
PORTSPI = 0x4000	/* SPI data port */

/* SD Mapper v2 */
V2PAGE = 0x6000	/* ASCII16 page of 4000h-7FFFh: 7 for the registers */
V2CFG = 0x7FF0	/* Interface status and card select register */
V2SPI = 0x7B00	/* SPI data port */

/* Comandos SPI: */
CMD0 = 0 | 0x40
CMD1 = 1 | 0x40
CMD8 = 8 | 0x40
CMD9 = 9 | 0x40
CMD10 = 10 | 0x40
CMD12 = 12 | 0x40
CMD16 = 16 | 0x40
CMD17 = 17 | 0x40
CMD18 = 18 | 0x40
CMD24 = 24 | 0x40
CMD25 = 25 | 0x40
CMD55 = 55 | 0x40
CMD58 = 58 | 0x40
ACMD23 = 23 | 0x40
ACMD41 = 41 | 0x40

/* Work area variables */
BCSD = 0	/* Card Specific Data */
BCID1 = BCSD+16	/* Card-ID of card1 */
BCID2 = BCID1+16	/* Card-ID of card2 */
NUMSD = BCID2+16	/* Currently selected card: 1 or 2 */
CARDFLAGS = NUMSD+1	/* Flags that indicate card-change or card error */
NUMBLOCKS = CARDFLAGS+1	/* Number of blocks in multi-block operations */
BLOCKS1 = NUMBLOCKS+1	/* 4 bytes. Size of card1, in blocks. */
BLOCKS2 = BLOCKS1+4	/* 4 bytes. Size of card2, in blocks. */
TEMP = BLOCKS2+4	/* Temporary data */
WORKAREA_LEN = TEMP+1

/*----------------------------------------------------------------------------- */
/* Error codes for DEV_RW */

ENCOMP = 0xFF
EWRERR = 0xFE
EDISK = 0xFD
ENRDY = 0xFC
EDATA = 0xFA
ERNF = 0xF9
EWPROT = 0xF8
EUFORM = 0xF7
ESEEK = 0xF3
EIFORM = 0xF0
EIDEVL = 0xB5
EIPARM = 0x8B

/*----------------------------------------------------------------------------- */
/* Standard BIOS entries and work area */

CALSLT = 0x001C
MSXVER = 0x002D
EXPTBL = 0xFCC1

/*----------------------------------------------------------------------------- */

/*Driver signature */

	.ascii	"MSXDOSv3_DRIVER"
	.db	0

/*Jump table */

	jp	DRV_TIMI	/*TIMER_INT */
	jp	DRV_BASSTAT	/*OEMSTAT */
	jp	DRV_BASDEV	/*BASDEV */
	jp	DRV_EXTBIO	/*EXTBIO */
	jp	DRIVER_QUERY_IY
	jp	DEVICE_QUERY_IY
	jp	CUSTOM_DRIVER_QUERY
	jp	CUSTOM_DEVICE_QUERY
	jp	READ_WRITE_IY

/* 3 reserved entries + 5 direct call entries */
	ret
	ret
	ret
	ret
	ret
	ret
	ret
	ret
	ret
	ret
	ret
	ret
	ret
	ret
	ret
	ret
	ret
	ret
	ret
	ret
	ret
	ret
	ret
	ret

DRV_NAME:
	.ascii	"SD Mapper"
	.db	0

/* The entries keep IY of the caller: the routines of the original driver */
/* point it to their work area */

DRIVER_QUERY_IY:
	push	iy
	call	DRIVER_QUERY
	pop	iy
	ret

DEVICE_QUERY_IY:
	push	iy
	call	DEVICE_QUERY
	pop	iy
	ret

READ_WRITE_IY:
	push	iy
	call	READ_WRITE
	pop	iy
	ret

/* --- output_string.asm (driver SDK) --- */

/* Copy a zero-terminated string to a destination buffer with a length limit. */
/* The terminator zero is included in the maximum length; if the source string */
/* does not fit, the destination is truncated and zero-terminated. */

/* Input:  HL = Source string (zero-terminated) */
/*         DE = Destination buffer */
/*         B  = Maximum length including the terminator */
/* Output: A  = RESULT_OK or RESULT_TRUNCATED_STRING */
/*         DE = Pointer to the terminator zero in the destination */
/* Modifies: AF, B, DE, HL */

OUTPUT_STRING:
	ld	a,b
	or	a
	jr	nz,OUTPUT_STRING_LOOP
	ld	a,RESULT_TRUNCATED_STRING
	ret

OUTPUT_STRING_LOOP:
	ld	a,(hl)
	or	a
	ld	(de),a
	ret	z	/*A=0=RESULT_OK */

	inc	hl
	inc	de
	djnz	OUTPUT_STRING_LOOP

	dec	de
	xor	a
	ld	(de),a
	ld	a,RESULT_TRUNCATED_STRING
	ret

/* --- end of output_string.asm --- */


/*--- Driver query */
/*    Input:  A = Query index */
/*            F, BC, DE, HL = Depends on the query */
/*    Output: A = Error code: */
/*                RESULT_OK: success */
/*                RESULT_NOT_IMPLEMENTED: query not implemented */
/*                Others: depends on the query */
/*            F, BC, DE, HL = Depends on the query */

DRIVER_QUERY:
	dec	a
	jr	z,DO_DRVQ_GET_VERSION
	dec	a
	jr	z,DO_DRVQ_GET_STRING
	dec	a
	jr	z,RETURN_NOT_IMP	/* (3 and 4: ROM drivers only) */
	dec	a
	jr	z,RETURN_NOT_IMP
	dec	a
	jr	z,DO_DRVQ_GET_MAX_DEVICE
	dec	a
	jp	z,DO_DRVQ_INIT_RAM
	dec	a
	jp	z,DO_DRVQ_SHUTDOWN_RAM
RETURN_NOT_IMP:
	ld	a,RESULT_NOT_IMPLEMENTED
	ret

DO_DRVQ_GET_VERSION:
	ld	b,VER_MAIN
	ld	c,VER_SEC
	ld	d,VER_REV
	xor	a
	ret

DO_DRVQ_GET_STRING:
	ld	a,b	/*String index */
	ld	b,d	/*Buffer size */
	ex	de,hl
	dec	a
	ld	hl,DRV_NAME
	jp	z,OUTPUT_STRING
	ld	a,RESULT_NOT_IMPLEMENTED
	ret

DO_DRVQ_GET_MAX_DEVICE:
	ld	b,2
	xor	a
	ret

DRV_TIMI:
	ret

DRV_BASSTAT:
DRV_BASDEV:
	scf
	ret

DRV_EXTBIO:
	ret

CUSTOM_DRIVER_QUERY:
CUSTOM_DEVICE_QUERY:
	ld	a,RESULT_NOT_IMPLEMENTED
	ret


/*--- Device query */
/*    Input:  A = Query index */
/*            C = Device number */
/*            F, B, DE, HL = Depends on the query */
/*    Output: A = Error code: */
/*                RESULT_OK: success */
/*                RESULT_INVALID_DEVICE: Invalid device number */
/*                RESULT_NOT_IMPLEMENTED: query not implemented */
/*                Others: depends on the query */
/*            F, BC, DE, HL = Depends on the query */

DEVICE_QUERY:
	push	af
	ld	a,c
	or	a
	jr	z,INVALID_DEVICE
	cp	3
	jr	nc,INVALID_DEVICE
	pop	af
	dec	a
	jr	z,DO_DEVQ_GET_STRING
	dec	a
	jp	z,DO_DEVQ_GET_PARAMS
	dec	a
	jp	z,DO_DEVQ_GET_STATUS
	dec	a
	jp	z,DO_DEVQ_GET_AVAILABILITY
	ld	a,RESULT_NOT_IMPLEMENTED
	ret

INVALID_DEVICE:
	pop	af
	ld	a,RESULT_INVALID_DEVICE
	ret

/* Strings: 1 = manufacturer, 2 = medium name (the product name of the */
/* card), 3 = serial number, 4 = device name ("SD card slot n").  The */
/* first three come from the CID of a card that is ready.  The string is */
/* made zero-terminated in STRBUF, then copied with OUTPUT_STRING. */
/* Input: B = string, C = device, D = buffer size, HL = buffer */

DO_DEVQ_GET_STRING:
	push	hl
	push	de
	ld	a,b
	cp	4
	jr	z,DEVQ_STR_DEVNAME
	or	a
	jr	z,DEVQ_STR_NONE
	cp	4
	jr	nc,DEVQ_STR_NONE
	push	bc
	ld	a,c
	call	prontoCartao
	pop	bc
	jr	c,DEVQ_STR_NONE
	push	bc
	call	calculaCIDoffset	/* IX = CID */
	pop	bc
	ld	de,STRBUF
	ld	a,b
	dec	a
	jr	z,DEVQ_STR_MANUF
	dec	a
	jr	z,DEVQ_STR_PRODUCT

/* Serial number: "0x" and the 4 bytes of PSN */
	ld	a,'0'
	ld	(de),a
	inc	de
	ld	a,'x'
	ld	(de),a
	inc	de
	ld	b,4
DEVQ_STR_SERIAL:
	ld	a,(ix+9)
	inc	ix
	call	HexToAscii
	djnz	DEVQ_STR_SERIAL
	jr	DEVQ_STR_END

/* Manufacturer: "(id) name" */
DEVQ_STR_MANUF:
	ld	a,'('
	ld	(de),a
	inc	de
	ld	a,(ix)
	call	DecToAscii
	ld	a,')'
	ld	(de),a
	inc	de
	ld	a,' '
	ld	(de),a
	inc	de
	ld	a,(ix)
	call	pegaFabricante	/* HL = name, BC = its length */
	ldir
	jr	DEVQ_STR_END

/* Product name: the 5 characters of PNM */
DEVQ_STR_PRODUCT:
	push	ix
	pop	hl
	inc	hl
	inc	hl
	inc	hl
	ld	bc,5
	ldir

DEVQ_STR_END:
	xor	a
	ld	(de),a
	ld	hl,STRBUF
DEVQ_STR_OUT:
	pop	de
	ld	b,d	/* B = size */
	pop	de	/* DE = buffer */
	jp	OUTPUT_STRING

DEVQ_STR_DEVNAME:
	ld	hl,SLOT1_S
	dec	c
	jr	z,DEVQ_STR_OUT
	ld	hl,SLOT2_S
	jr	DEVQ_STR_OUT

DEVQ_STR_NONE:
	pop	de
	pop	hl
	ld	a,RESULT_NOT_IMPLEMENTED
	ret

/* Parameters: those of LUN_INFO, or for a device without a ready card the */
/* defaults of a removable block device of unknown size */

DO_DEVQ_GET_PARAMS:
	ld	a,h
	or	l
	ret	z	/*No buffer: just return no error (device id is ok) */

	ld	a,c
	ld	b,1
	call	LUN_INFO
	or	a
	ret	z

	push	hl
	pop	ix
	xor	a
	ld	(ix),a
	ld	(ix+1),a
	ld	(ix+2),2	/*Sector size, high byte */
	ld	(ix+3),a
	ld	(ix+4),a
	ld	(ix+5),a
	ld	(ix+6),a
	ld	(ix+7),1	/*Removable flag */
	ld	(ix+8),a
	ld	(ix+9),a
	ld	(ix+10),a
	ld	(ix+11),a
	xor	a
	ret

DO_DEVQ_GET_STATUS:
DO_DEVQ_GET_AVAILABILITY:
	ld	a,c
	ld	b,1
	call	DEV_STATUS
	ld	b,a
	xor	a
	ret

/* Read or write: Cy = 0 to read, 1 to write; A = device; B = sectors; */
/* HL = address; DE = address of the 4-byte sector number */

READ_WRITE:
	push	af
	or	a
	jr	z,RW_BADDEV
	cp	3
	jr	nc,RW_BADDEV
	pop	af
	ld	c,1
	jp	DEV_RW
RW_BADDEV:
	pop	af
	ld	a,EIDEVL
	ld	b,0
	ret

SLOT1_S:
	.ascii	"SD card slot 1"
	.db	0
SLOT2_S:
	.ascii	"SD card slot 2"
	.db	0


/*----------------------------------------------------------------------------- */

/* Driver initialization: find the interface and detect both cards */
/* (DRV_INIT of the original driver, second call) */

SDM_INIT:
	ld	iy,WRK
	ld	de,strTitle	/* prints the title */
	call	printString

	call	SDMAPPERINIT	/* SD-Mapper exclusive init */

	ld	(iy+CARDFLAGS),3	/* No card ready yet */

	ld	a,1	/* detectar cartao 1 */
	call	SDM_INIT_detecta
	ld	a,2	/* detectar cartao 2 */
	call	SDM_INIT_detecta
	call	modoROM
	ret

SDM_INIT_detecta:
	ld	(iy+NUMSD),a	/* processo de deteccao dos cartoes */
	ld	de,strCartao
	call	printString
	ld	a,(iy+NUMSD)
	add	a,'0'
	call	CHPUT
	ld	a,':'
	call	CHPUT
	ld	a,' '
	call	CHPUT
	call	modoSPI
	ld	c,(iy+NUMSD)
	call	CARD_IN	/* testar se cartao esta inserido */
	jr	z,SDM_INIT_naoVazio
	ld	de,strVazio	/* nao tem cartao no slot */
	jp	printString
SDM_INIT_naoVazio:
	call	detectaCartao	/* tem cartao no slot, inicializar e detectar */
	jr	nc,SDM_INIT_detectou
	call	desabilitaSDs
	ld	de,strNaoIdentificado
	jp	printString
SDM_INIT_detectou:
	call	limpaErroCartao
	call	calculaCIDoffset	/* calculamos em IX a posicao correta do offset CID */
	ld	a,(ix+15)	/* pegar byte SDV1 ou SDV2 */
	ld	de,strSDV1	/* e imprimir */
	or	a
	jr	z,SDM_INIT_pula1
	ld	de,strSDV2
SDM_INIT_pula1:
	call	printString
	ld	a,'('
	call	CHPUT
	call	calculaCIDoffset
	ld	a,(ix)	/* pegar byte do fabricante */
	call	printDecToAscii	/* Imprimir Manufacturer ID */
	ld	a,')'
	call	CHPUT
	ld	a,' '
	call	CHPUT
	call	calculaCIDoffset
	ld	a,(ix)	/* pegar byte do fabricante */
	call	pegaFabricante	/* achar nome do fabricante */
	ex	de,hl
	call	printString	/* e imprimir */
	ld	de,strCrLf
	jp	printString

SDMAPPERINIT:	/* This block is exclusive for the SD-Mapper */
	ld	de,strMr_mp_desativada
	call	modoSPI
	ld	a,(SDMV2)
	or	a
	jr	z,SDMAPPERINIT_v1
	xor	a	/* v2: no card selected, b0 = the RAM switch */
	call	WR_CFG
	call	RD_CFG
	call	modoROM
	and	1
	jr	z,SDMAPPERINIT_print
	ld	de,strMapper
	jr	SDMAPPERINIT_print
SDMAPPERINIT_v1:
	call	RD_CFG	/* testar se mapper/megaram esta ativa */
	and	0x10
	jr	z,SDMAPPERINIT_print	/* desativada, pula */
	ld	de,strMapper
	call	RD_CFG	/* ativa, testar se eh mapper ou megaram */
	and	0x20
	jp	nz,printString
	ld	de,strMegaram	/* Megaram ativa */
SDMAPPERINIT_print:
	call	modoROM
	jp	printString


/*=====  DEVICE-BASED routines of the driver */

/*----------------------------------------------------------------------------- */

/* Read or write logical sectors from/to a logical unit */

/*Input:    Cy=0 to read, 1 to write */
/*          A = Device number, 1 to 7 */
/*          B = Number of sectors to read or write */
/*          C = Logical unit number, 1 to 7 */
/*          HL = Source or destination memory address for the transfer */
/*          DE = Address where the 4 byte sector number is stored. */
/*Output:   A = Error code (the same codes of MSX-DOS are used) */
/*          B = Number of sectors actually read (in case of error only) */

DEV_RW:
	push	af
	cp	3	/* somente 2 dispositivos */
	jr	nc,DEV_RW_saicomerroidl
	dec	c	/* somente 1 logical unit */
	jr	nz,DEV_RW_saicomerroidl
	push	hl
	push	de
	push	bc
	call	prontoCartao	/* verificar se cartao esta OK */
	pop	bc
	pop	de
	pop	hl
	jr	nc,DEV_RW_ok
	pop	af
	ld	a,ENRDY	/* Not ready */
	ld	b,0
	ret
DEV_RW_saicomerroidl:
	pop	af
	ld	a,EIDEVL	/* error: Invalid device or LUN */
	ld	b,0
	ret
DEV_RW_ok:
	ld	(iy+NUMBLOCKS),b	/* save the number of blocks to transfer */
	push	hl
	push	de
	push	bc
	call	calculaCIDoffset	/* ix=CID offset */
	ld	a,(ix+15)	/* verificar se eh SDV1 ou SDV2 */
	pop	bc
	pop	de
	pop	hl
	ld	ixl,a	/* ixl=SDcard version */
	ld	ixh,b	/* ixh=Number of blocks to transfer */
	pop	af	/* f=read/write flag */
	jr	c,escrita	/* Skip if it's a write operation */
leitura:
	call	pegaSetor	/* BC DE = 32 bits numero do bloco */
	call	modoSPI
	call	LerBloco	/* chamar rotina de leitura de dados */
	call	modoROM
	jr	nc,leitura_ok
	call	marcaErroCartao	/* ocorreu erro na leitura, marcar erro */
	ld	a,(iy+NUMBLOCKS)	/* Get the number of requested blocks */
	sub	ixh	/* subtract the number of remaining blocks */
	ld	b,a	/* b=number of blocks read */
	ld	a,EDISK	/* General unknown disk error */
	ret
leitura_ok:
	xor	a	/* tudo OK */
	ret

escrita:
/* Test if the card is write protected */
	ld	c,(iy+NUMSD)	/* cartao atual (1 ou 2) */
	call	modoSPI
	call	CARD_WR	/* testar se cartao esta protegido */
	call	modoROM
	jr	nz,escrita_ok
	ld	a,EWPROT	/* disco protegido */
	ld	b,0	/* 0 blocks were written */
	ret
escrita_ok:
	call	pegaSetor	/* BC DE = 32 bits numero do bloco */
	call	modoSPI
	call	GravarBloco	/* chamar rotina de gravacao de dados */
	call	modoROM
	jr	nc,escrita_ok2
	call	marcaErroCartao	/* ocorreu erro, marcar nas flags */
	ld	a,(iy+NUMBLOCKS)	/* Get the number of requested blocks */
	sub	ixh	/* subtract the number of remaining blocks */
	ld	b,a	/* b=number of blocks written */
	ld	a,EWRERR	/* Write error */
	ret
escrita_ok2:
	xor	a	/* gravacao sem erros! */
	ret

/* BC DE := the 32-bit sector number at DE; HL is kept */
pegaSetor:
	push	hl
	ex	de,hl
	ld	e,(hl)
	inc	hl
	ld	d,(hl)
	inc	hl
	ld	c,(hl)
	inc	hl
	ld	b,(hl)
	pop	hl
	ret

/*----------------------------------------------------------------------------- */

/* Obtain device status */

/*Input:   A = Device index, 1 to 7 */
/*         B = Logical unit number, 1 to 7 */
/*             0 to return the status of the device itself. */
/*Output:  A = 0: not available, 1: available and not changed, */
/*             2: available and changed, 3: available, change unknown */

/* (MSXDOS: a card is initialized again only if it was missing or had an */
/* error, and then it is reported as changed) */

DEV_STATUS:
	cp	3	/* 2 dispositivos somente */
	jr	nc,DEV_STATUS_saicomerro
	dec	b	/* 1 logical unit somente */
	jr	nz,DEV_STATUS_saicomerro
	ld	iy,WRK
	ld	(iy+NUMSD),a
	ld	c,a
	ld	a,(iy+CARDFLAGS)
	and	c
	push	af	/* NZ: the card has to be detected again */
	call	prontoCartao
	pop	bc	/* (B = the flags before) */
	jr	c,DEV_STATUS_saicomerro
	ld	a,1	/* cartao OK e nao mudou */
	bit	6,c	/* Z of the AND above */
	ret	nz
	inc	a	/* cartao OK e mudou (detectado de novo) */
	ret
DEV_STATUS_saicomerro:
	xor	a	/* informa erro */
	ret

/*----------------------------------------------------------------------------- */

/* Obtain logical unit information */

/*Input:   A  = Device index, 1 to 7 */
/*         B  = Logical unit number, 1 to 7 */
/*         HL = Pointer to buffer in RAM. */
/*Output:  A = 0: Ok, buffer filled with information. */
/*             1: Error, device or logical unit not available */

LUN_INFO:
	cp	3	/* somente 2 dispositivo */
	jr	nc,LUN_INFO_saicomerro
	dec	b	/* somente 1 logical unit */
	jr	nz,LUN_INFO_saicomerro
	push	hl
	call	prontoCartao
	pop	hl
	jr	nc,LUN_INFO_ok	/* nao tem erro com o cartao */
LUN_INFO_saicomerro:
	ld	a,1	/* informar erro */
	ret
LUN_INFO_ok:
	push	hl
	call	calculaBLOCOSoffset	/* IX = total de blocos do cartao */
	pop	hl
	xor	a
	ld	(hl),a	/* Informar que o dispositivo eh do tipo block device */
	inc	hl
	ld	(hl),a	/* block size: 512 bytes (0200h) */
	inc	hl
	ld	(hl),2
	inc	hl
	ld	a,(ix)	/* copia numero de blocos total (32 bits) */
	ld	(hl),a
	inc	hl
	ld	a,(ix+1)
	ld	(hl),a
	inc	hl
	ld	a,(ix+2)
	ld	(hl),a
	inc	hl
	ld	a,(ix+3)
	ld	(hl),a
	inc	hl
	ld	(hl),1	/* flags: dispositivo R/W removivel */
	inc	hl
	xor	a	/* CHS = 0 */
	ld	(hl),a
	inc	hl
	ld	(hl),a
	inc	hl
	ld	(hl),a
	inc	hl
	ld	(hl),a
	ret

/*=====  Auxiliary routines */

/*------------------------------------------------ */
/* The card of device A ready: inserted, and initialized once since it */
/* was inserted or had an error.  Cy if not. */
/* Destroi AF, BC, DE, HL, IX; IY = work area */
/*------------------------------------------------ */
prontoCartao:
	ld	iy,WRK
	ld	(iy+NUMSD),a	/* salva numero do device atual (1 ou 2) */
	ld	c,a
	call	modoSPI
	call	CARD_IN	/* testar se cartao esta inserido */
	jr	nz,prontoCartao_erro
	ld	a,(iy+CARDFLAGS)
	and	c
	jr	z,prontoCartao_ok	/* initialized and no error since */
	call	detectaCartao
	jr	c,prontoCartao_erro
	call	limpaErroCartao
prontoCartao_ok:
	call	modoROM
	or	a
	ret
prontoCartao_erro:
	call	desabilitaSDs
	call	modoROM
	call	marcaErroCartao
	scf
	ret

/*------------------------------------------------ */
/* Marcar bit de erro nas flags */
/* Destroi AF, C */
/*------------------------------------------------ */
marcaErroCartao:
	ld	c,(iy+NUMSD)	/* cartao atual (1 ou 2) */
	ld	a,(iy+CARDFLAGS)	/* marcar erro */
	or	c
	ld	(iy+CARDFLAGS),a
	ret

/* Clear the error bit of the current card.  Destroi AF, C */
limpaErroCartao:
	ld	a,(iy+NUMSD)
	cpl
	ld	c,a
	ld	a,(iy+CARDFLAGS)
	and	c
	ld	(iy+CARDFLAGS),a
	ret

/*------------------------------------------------ */
/* Calcula offset do buffer na RAM em HL e IX para */
/* os dados do CID dependendo do tipo do cartao atual */
/* Destroi AF, DE, HL e IX */
/*------------------------------------------------ */
calculaCIDoffset:
	push	iy	/* copiamos IY para HL */
	pop	hl
	ld	d,0
	ld	e,BCID1	/* DE aponta para buffer BCID1 */
	ld	a,(iy+NUMSD)	/* vamos fazer IX apontar para o buffer correto */
	dec	a	/* dependendo do cartao: BCID1 ou BCID2 */
	jr	z,calculaCIDoffset_c1
	ld	e,BCID2	/* DE aponta para buffer BCID2 */
calculaCIDoffset_c1:
	add	hl,de	/* HL aponta para buffer correto */
	push	hl
	pop	ix	/* vamos colocar HL em IX */
	ret

/*------------------------------------------------ */
/* Calcula offset do buffer na RAM para os dados */
/* do total de blocos dependendo do cartao atual */
/* Offset fica em HL e IX */
/* Destroi AF, DE, HL e IX */
/*------------------------------------------------ */
calculaBLOCOSoffset:
	push	iy	/* copiamos IY para HL */
	pop	hl
	ld	d,0
	ld	e,BLOCKS1	/* DE aponta para buffer BLOCKS1 */
	ld	a,(iy+NUMSD)	/* Vamos fazer IX apontar para o buffer correto */
	dec	a	/* dependendo do cartao: BLOCKS1 ou BLOCKS2 */
	jr	z,calculaBLOCOSoffset_c1
	ld	e,BLOCKS2	/* DE aponta para buffer BLOCKS2 */
calculaBLOCOSoffset_c1:
	add	hl,de	/* HL aponta para buffer correto */
	push	hl
	pop	ix	/* Vamos colocar HL em IX */
	ret


/*------------------------------------------------ */
/* Minhas funcoes para cartao SD */
/*------------------------------------------------ */

/*------------------------------------------------ */
/* Processo de inicializacao e deteccao do cartao. */
/* Detecta se cartao responde, qual versao (SDV1 */
/* ou SDV2), faz a leitura do CSD e CID e calcula */
/* o numero de blocos do cartao, colocando o CID */
/* e total de blocos no buffer correto dependendo */
/* do cartao 1 ou 2. */
/* Retorna erro no carry. Se for 0 indica deteccao */
/* com sucesso. */
/* Destroi todos os registradores */
/*------------------------------------------------ */
detectaCartao:
	call	iniciaSD	/* manda pulsos de clock e comandos iniciais */
	ret	c	/* retorna se erro */
	call	testaSDCV2	/* tenta inicializar um cartao SDV2 */
	ret	c
	push	iy	/* colocar em HL buffer da RAM de trabalho */
	pop	hl	/* CSD esta no offset 0, nao precisamos somar */
	ld	a,CMD9	/* ler CSD */
	call	lerBlocoCxD
	ret	c
	call	calculaCIDoffset	/* calculamos em IX e HL a posicao correta do offset CID */
	ld	a,CMD10	/* ler CID */
	call	lerBlocoCxD
	ret	c
	ld	a,CMD58	/* ler OCR */
	ld	de,0
	call	SD_SEND_CMD_2_ARGS_GET_R3	/* enviar comando e receber resposta tipo R3 */
	ret	c
	call	calculaCIDoffset
	ld	a,b	/* testa bit CCS do OCR que informa se cartao eh SDV1 ou SDV2 */
	and	0x40
	ld	(ix+15),a	/* salva informacao da versao do SD (V1 ou V2) no byte 15 do CID */
	call	z,mudarTamanhoBlocoPara512	/* SDV1: blocos de 512 */
	ret	c
	call	desabilitaSDs
/* agora vamos calcular o total de blocos dependendo dos dados do CSD */
	call	calculaBLOCOSoffset	/* IX = o buffer do total de blocos */
	push	iy	/* copiamos IY para HL */
	pop	hl
	ld	d,0
	ld	e,BCSD+5
	add	hl,de	/* HL aponta para buffer BCSD+5 */
	ld	a,(iy+BCSD)
	and	0xC0	/* testa versao do registro CSD */
	jr	z,detectaCartao_calculaCSD1
	cp	0x40
	jr	z,detectaCartao_calculaCSD2
	scf	/* versao do registro CSD nao reconhecida, informa erro na deteccao */
	ret

/* ----------------------------------- */
/* Registro CSD versao 1 */
/* ----------------------------------- */
detectaCartao_calculaCSD1:
	ld	a,(hl)
	and	0x0F	/* isola READ_BL_LEN */
	push	af
	inc	hl
	ld	a,(hl)	/* 2 primeiros bits de C_SIZE */
	and	3
	ld	d,a
	inc	hl
	ld	e,(hl)	/* 8 bits de C_SIZE (DE contem os primeiros 10 bits de C_SIZE) */
	inc	hl
	ld	a,(hl)
	and	0xC0	/* 2 ultimos bits de C_SIZE */
	add	a,a	/* rotaciona a esquerda */
	rl	e	/* rotaciona para DE */
	rl	d
	add	a,a	/* mais uma rotacao */
	rl	e	/* rotaciona para DE */
	rl	d
	inc	de	/* agora DE contem todos os 12 bits de C_SIZE, incrementa 1 */
	inc	hl
	ld	a,(hl)	/* proximo byte */
	and	3	/* 2 bits de C_SIZE_MUL */
	ld	b,a	/* B contem os 2 bits de C_SIZE_MUL */
	inc	hl
	ld	a,(hl)	/* proximo byte */
	and	0x80	/* 1 bit de C_SIZE_MUL */
	add	a,a	/* rotaciona para esquerda jogando no carry */
	rl	b	/* rotaciona para B */
	inc	b	/* agora B contem os 3 bits de C_SIZE_MUL */
	inc	b	/* faz B = C_SIZE_MUL + 2 */
	pop	af	/* volta em A o READ_BL_LEN */
	add	a,b	/* A = READ_BL_LEN + (C_SIZE_MUL+2) */
	ld	bc,0
	call	detectaCartao_eleva2
	ld	e,d	/* aqui temos 32 bits (BC DE) com o tamanho do cartao */
	ld	d,c	/* divide por 256 */
	ld	c,b
	ld	b,0
	srl	c	/* divide por 2: BC DE = numero de blocos */
	rr	d
	rr	e
detectaCartao_salvaBlocos:
	ld	(ix+3),b	/* colocar no buffer BLOCOS correto a quantidade de blocos */
	ld	(ix+2),c
	ld	(ix+1),d
	ld	(ix),e
	xor	a	/* limpa carry */
	ret

detectaCartao_eleva2:	/* A = (READ_BL_LEN + (C_SIZE_MUL+2)), BC = 0, DE = C_SIZE */
	sla	e	/* rotacionamos C_SIZE por 'A' vezes */
	rl	d
	rl	c
	rl	b
	dec	a	/* subtraimos 1 */
	jr	nz,detectaCartao_eleva2
	ret	/* em BC DE temos o tamanho do cartao (bytes) em 32 bits */

/* ----------------------------------- */
/* Registro CSD versao 2: (C_SIZE+1) * 1024 blocos */
/* ----------------------------------- */
detectaCartao_calculaCSD2:
	inc	hl	/* HL ja aponta para BCSD+5, fazer HL apontar para BCSD+7 */
	inc	hl
	ld	a,(hl)
	and	0x3F
	ld	c,a
	inc	hl
	ld	d,(hl)
	inc	hl
	ld	e,(hl)	/* C D E = C_SIZE */
	ld	b,0
	inc	e	/* + 1 */
	jr	nz,detectaCartao_csd2mul
	inc	d
	jr	nz,detectaCartao_csd2mul
	inc	c
detectaCartao_csd2mul:
	ld	b,c	/* * 256 */
	ld	c,d
	ld	d,e
	ld	e,0
	sla	d	/* * 4 */
	rl	c
	rl	b
	sla	d
	rl	c
	rl	b
	jp	detectaCartao_salvaBlocos

/* ------------------------------------------------ */
/* Setar o tamanho do bloco para 512 se o cartao */
/* for SDV1 */
/* ------------------------------------------------ */
mudarTamanhoBlocoPara512:
	ld	a,CMD16
	ld	bc,0
	ld	de,512
	jp	SD_SEND_CMD_GET_ERROR

/* ------------------------------------------------ */
/* Tenta inicializar um cartao SDV2, se houver erro */
/* o cartao deve ser SDV1 */
/* ------------------------------------------------ */
testaSDCV2:
	ld	a,CMD8
	ld	de,0x1AA
	call	SD_SEND_CMD_2_ARGS_GET_R3
	ld	hl,SD_SEND_CMD1	/* HL aponta para rotina correta */
	jr	c,testaSDCV2_pula	/* cartao recusou CMD8, enviar comando CMD1 */
	ld	hl,SD_SEND_ACMD41	/* cartao aceitou CMD8, enviar comando ACMD41 */
testaSDCV2_pula:
	ld	bc,20	/* B = 0, C = 20: 5120 tentativas */
testaSDCV2_loop:
	push	bc
	call	testaSDCV2_jumpHL	/* chamar rotina correta em HL */
	pop	bc
	ret	nc
	djnz	testaSDCV2_loop
	dec	c
	jr	nz,testaSDCV2_loop
	scf
	ret
testaSDCV2_jumpHL:
	jp	(hl)	/* chamar rotina correta em HL */

/* ------------------------------------------------ */
/* Ler registro CID ou CSD, o comando vem em A */
/* HL = destino (16 bytes) */
/* ------------------------------------------------ */
lerBlocoCxD:
	push	hl
	call	SD_SEND_CMD_NO_ARGS
	pop	hl
	ret	c
	push	hl
	call	WAIT_RESP_FE
	pop	de
	ret	c
	ld	hl,(SPIADR)
	ld	bc,16
	call	SDM_LDIR
	call	RD_SPI	/* CRC */
	call	RD_SPI
	or	a
	jr	desabilitaSDs

/* ------------------------------------------------ */
/* Algoritmo para inicializar um cartao SD */
/* Destroi AF, B, DE */
/* ------------------------------------------------ */
iniciaSD:
	call	desabilitaSDs

	ld	b,10	/* enviar 80 pulsos de clock com cartao desabilitado */
enviaClocksInicio:
	ld	a,0xFF	/* manter MOSI em 1 */
	call	WR_SPI
	djnz	enviaClocksInicio
	call	setaSDAtual	/* ativar cartao atual */
	ld	b,8	/* 8 tentativas para CMD0 */
SD_SEND_CMD0:
	ld	a,CMD0	/* primeiro comando: CMD0 */
	ld	de,0
	push	bc
	call	SD_SEND_CMD_2_ARGS_TEST_BUSY
	pop	bc
	ret	nc	/* retorna se cartao respondeu ao CMD0 */
	djnz	SD_SEND_CMD0
	scf	/* cartao nao respondeu ao CMD0, informar erro */
/* fall throw */

/* ------------------------------------------------ */
/* Desabilitar (de-selecionar) todos os cartoes */
/* Nao destroi registradores */
/* ------------------------------------------------ */
desabilitaSDs:
	push	af
	ld	a,(SDMV2)	/* todos os /CS em 1 (v2: 0) */
	dec	a
	call	WR_CFG
	pop	af
	ret

/* ------------------------------------------------ */
/* Enviar comando ACMD41 */
/* ------------------------------------------------ */
SD_SEND_ACMD41:
	ld	a,CMD55
	call	SD_SEND_CMD_NO_ARGS
	ld	a,ACMD41
	ld	bc,0x4000
	ld	d,c
	ld	e,c
	jr	SD_SEND_CMD_GET_ERROR

/* ------------------------------------------------ */
/* Enviar CMD1 para cartao. Carry indica erro */
/* Destroi AF, BC, DE */
/* ------------------------------------------------ */
SD_SEND_CMD1:
	ld	a,CMD1
SD_SEND_CMD_NO_ARGS:
	ld	bc,0
	ld	d,b
	ld	e,c
SD_SEND_CMD_GET_ERROR:
	call	SD_SEND_CMD
	or	a
	ret	z	/* se A=0 nao houve erro, retornar */
/* fall throw */

/* ------------------------------------------------ */
/* Informar erro */
/* Nao destroi registradores */
/* ------------------------------------------------ */
setaErro:
	scf
	jr	desabilitaSDs

/* ------------------------------------------------ */
/* Enviar comando em A com 2 bytes de parametros */
/* em DE e testar retorno BUSY */
/* Retorna em A a resposta do cartao */
/* Destroi AF, BC */
/* ------------------------------------------------ */
SD_SEND_CMD_2_ARGS_TEST_BUSY:
	ld	bc,0
	call	SD_SEND_CMD
	ld	b,a
	and	0xFE	/* testar bit 0 (flag BUSY) */
	ld	a,b
	jr	nz,setaErro	/* BUSY em 1, informar erro */
	ret	/* sem erros */

/* ------------------------------------------------ */
/* Enviar comando em A com 2 bytes de parametros */
/* em DE e ler resposta do tipo R3 em BC DE */
/* Retorna em A a resposta do cartao */
/* Destroi AF, BC, DE, HL */
/* ------------------------------------------------ */
SD_SEND_CMD_2_ARGS_GET_R3:
	call	SD_SEND_CMD_2_ARGS_TEST_BUSY
	ret	c
	push	af
	call	WAIT_RESP_NO_FF
	ld	h,a
	call	WAIT_RESP_NO_FF
	ld	l,a
	call	WAIT_RESP_NO_FF
	ld	d,a
	call	WAIT_RESP_NO_FF
	ld	e,a
	ld	b,h
	ld	c,l
	pop	af
	ret

/* ------------------------------------------------ */
/* Enviar comando em A com 4 bytes de parametros */
/* em BC DE e enviar CRC correto se for CMD0 ou */
/* CMD8 e aguardar processamento do cartao */
/* Output  : A=0 if there was no error */
/* Modifies:  AF, B, AF' */
/* ------------------------------------------------ */
SD_SEND_CMD:
	ex	af,af
	call	setaSDAtual
	ex	af,af
	call	WR_SPI
	ex	af,af
	ld	a,b
	call	WR_SPI
	ld	a,c
	call	WR_SPI
	ld	a,d
	call	WR_SPI
	ld	a,e
	call	WR_SPI
	ex	af,af
	cp	CMD0
	ld	b,0x95	/* CRC para CMD0 */
	jr	z,enviaCRC
	cp	CMD8
	ld	b,0x87	/* CRC para CMD8 */
	jr	z,enviaCRC
	ld	b,0xFF	/* CRC dummy */
enviaCRC:
	ld	a,b
	call	WR_SPI
/* fall through to WAIT_RESP_NO_FF */

/* ------------------------------------------------ */
/* Esperar que resposta do cartao seja diferente */
/* de #FF */
/* Destroi AF, BC */
/* ------------------------------------------------ */
WAIT_RESP_NO_FF:
	ld	bc,1	/* 256 tentativas */
WAIT_RESP_NO_FF_loop:
	call	RD_SPI
	cp	0xFF	/* testa #FF */
	ret	nz	/* sai se nao for #FF */
	djnz	WAIT_RESP_NO_FF_loop
	dec	c
	jr	nz,WAIT_RESP_NO_FF_loop
	ret

/* ------------------------------------------------ */
/* Esperar que resposta do cartao seja #FE */
/* Destroi AF, B */
/* ------------------------------------------------ */
WAIT_RESP_FE:
	ld	b,10	/* 10 tentativas */
WAIT_RESP_FE_loop:
	push	bc
	call	WAIT_RESP_NO_FF	/* esperar resposta diferente de #FF */
	pop	bc
	cp	0xFE	/* resposta e #FE ? */
	ret	z	/* sim, retornamos com carry=0 */
	djnz	WAIT_RESP_FE_loop
	scf	/* erro, carry=1 */
	ret

/* ------------------------------------------------ */
/* Esperar que resposta do cartao seja diferente */
/* de #00 */
/* Destroi A, BC */
/* ------------------------------------------------ */
WAIT_RESP_NO_00:
	ld	bc,128	/* 32768 tentativas */
WAIT_RESP_NO_00_loop:
	call	RD_SPI
	or	a
	ret	nz	/* se resposta for <> #00, sai */
	djnz	WAIT_RESP_NO_00_loop
	dec	c
	jr	nz,WAIT_RESP_NO_00_loop
	scf	/* erro */
	ret

/* ------------------------------------------------ */
/* Ativa (seleciona) cartao atual baixando seu /CS */
/* Modify: AF */
/* ------------------------------------------------ */
setaSDAtual:
	call	RD_SPI	/* dummy read */
	ld	a,(SDMV2)
	or	a
	ld	a,(iy+NUMSD)
	jp	nz,WR_CFG	/* v2: 1 selects */
	cpl	/* inverte bits */
	jp	WR_CFG

/* ------------------------------------------------ */
/* Grava blocos de 512 bytes no cartao */
/* HL aponta para o inicio dos dados */
/* BC e DE contem o numero do bloco (BCDE = 32 bits) */
/* IXH = numero de blocos, IXL = versao do cartao */
/* Modifies:  AF, BC, DE, HL, IXL */
/* ------------------------------------------------ */
GravarBloco:
	dec	ixl	/* SDcard V1? */
	call	m,blocoParaByte	/* Yes, convert blocks to bytes */
	call	setaSDAtual	/* selecionar cartao atual */
	ld	a,ixh	/* get Number of blocks to write */
	dec	a
	jp	z,GravarBloco_umBloco	/* somente um bloco, gravar usando CMD24 */

/* multiplos blocos */
	push	bc
	push	de
	ld	a,CMD55	/* Multiplos blocos, mandar ACMD23 com total de blocos */
	call	SD_SEND_CMD_NO_ARGS
	ld	a,ACMD23
	ld	bc,0
	ld	d,c
	ld	e,ixh	/* e=Number of blocks to write */
	call	SD_SEND_CMD
	pop	de
	pop	bc
	or	a
	jr	nz,GravarBloco_erro	/* erro no ACMD23 */
	ld	a,CMD25	/* CMD25 = write multiple blocks */
	call	SD_SEND_CMD
	or	a
	jr	nz,GravarBloco_erro	/* erro */

GravarBloco_loop:
	ld	a,0xFC	/* mandar #FC para indicar que os proximos dados */
	call	WR_SPI	/* sao para gravacao */
	ld	de,(SPIADR)
	ld	bc,512
	call	SDM_LDIR
	ld	a,0xFF
	call	WR_SPI	/* Send a dummy 16bit CRC */
	call	WR_SPI
	call	WAIT_RESP_NO_FF	/* esperar cartao */
	and	0x1F	/* testa bits erro */
	cp	5
	jr	nz,GravarBloco_erro	/* resposta errada, informar erro */
	call	WAIT_RESP_NO_00	/* esperar cartao */
	jr	c,GravarBloco_erro
	dec	ixh	/* nblocks=nblocks-1 */
	jp	nz,GravarBloco_loop
	call	RD_SPI	/* acabou os blocos, fazer 2 dummy reads */
	call	RD_SPI
	ld	a,0xFD	/* enviar #FD para informar ao cartao que acabou os dados */
	call	WR_SPI
	call	RD_SPI	/* dummy reads */
	call	RD_SPI
	call	WAIT_RESP_NO_00	/* esperar cartao */
	jp	GravarBloco_fim	/* CMD25 concluido, sair informando nenhum erro */

GravarBloco_erro:
	scf
	jp	terminaLeituraEscritaBloco

GravarBloco_umBloco:
	ld	a,CMD24	/* CMD24 = Write Single Block */
	call	SD_SEND_CMD_GET_ERROR
	jp	c,terminaLeituraEscritaBloco	/* erro */
	ld	a,0xFE	/* mandar #FE para indicar que vamos mandar dados para gravacao */
	call	WR_SPI
	ld	de,(SPIADR)
	ld	bc,512
	call	SDM_LDIR
	dec	ixh
	ld	a,0xFF	/* envia dummy CRC */
	call	WR_SPI
	call	WR_SPI
	call	WAIT_RESP_NO_FF	/* esperar cartao */
	and	0x1F	/* testa bits erro */
	cp	5
	scf
	jp	nz,terminaLeituraEscritaBloco	/* resposta errada, informar erro */
	call	WAIT_RESP_NO_00	/* esperar cartao (MSXDOS: busy is 00h; the */
	jr	c,terminaLeituraEscritaBloco	/* original waited for not FFh, */
GravarBloco_fim:	/* 256 reads of FFh at the end) */
	xor	a	/* zera carry e informa nenhum erro */
terminaLeituraEscritaBloco:
	push	af
	call	desabilitaSDs	/* desabilitar todos os cartoes */
	pop	af
	ret

/* ------------------------------------------------ */
/* Ler blocos de 512 bytes do cartao */
/* HL aponta para o inicio dos dados */
/* BC e DE contem o numero do bloco (BCDE = 32 bits) */
/* IXH = numero de blocos, IXL = versao do cartao */
/* Destroi AF, BC, DE, HL, IXL */
/* ------------------------------------------------ */
LerBloco:
	dec	ixl	/* SDcard V1? */
	call	m,blocoParaByte	/* Yes, convert blocks to bytes */
	call	setaSDAtual
	ld	a,ixh	/* get Number of blocks to read */
	dec	a
	jp	z,LerBloco_umBloco	/* somente um bloco, pular */

/* multiplos blocos */
	ld	a,CMD18	/* CMD18 = Read Multiple Blocks */
	call	SD_SEND_CMD_GET_ERROR
	jr	c,terminaLeituraEscritaBloco
	ex	de,hl	/* de=destination address */

LerBloco_loop:
	ld	bc,0
LerBloco_waitFE:
	call	RD_SPI
	cp	0xFE
	jr	z,LerBloco_FEok
	djnz	LerBloco_waitFE	/* fast card wait */
	dec	c
	jr	nz,LerBloco_waitFE	/* slow card wait */
	scf
	jr	terminaLeituraEscritaBloco
LerBloco_FEok:
	ld	hl,(SPIADR)
	ld	bc,512
	call	SDM_LDIR
	call	RD_SPI	/* discard 16bit CRC */
	call	RD_SPI
	dec	ixh	/* nblocks=nblocks-1 */
	jp	nz,LerBloco_loop
	ld	a,CMD12	/* acabou os blocos, mandar CMD12 para cancelar leitura */
	call	SD_SEND_CMD_NO_ARGS
	jp	LerBloco_fim

LerBloco_umBloco:
	ld	a,CMD17	/* CMD17 = Read Single Block */
	call	SD_SEND_CMD_GET_ERROR
	jp	c,terminaLeituraEscritaBloco
	call	WAIT_RESP_FE
	jp	c,terminaLeituraEscritaBloco
	ex	de,hl
	ld	hl,(SPIADR)
	ld	bc,512
	call	SDM_LDIR
	dec	ixh
	call	RD_SPI	/* discard 16bit CRC */
	call	RD_SPI
LerBloco_fim:
	xor	a	/* zera carry para informar leitura sem erros */
	jp	terminaLeituraEscritaBloco

/* ------------------------------------------------ */
/* Converte blocos para bytes. Na pratica faz */
/* BC DE = (BC DE) * 512 */
/* ------------------------------------------------ */
blocoParaByte:
	ld	b,c
	ld	c,d
	ld	d,e
	ld	e,0
	sla	d
	rl	c
	rl	b
	ret


/* ========================================================================== */
/* Funcoes utilitarias */
/* ========================================================================== */

/* ------------------------------------------------ */
/* Imprime string na tela apontada por DE */
/* Destroi todos os registradores */
/* ------------------------------------------------ */
printString:
	ld	a,(de)
	or	a
	ret	z
	call	CHPUT
	inc	de
	jr	printString

/* ------------------------------------------------ */
/* Converte o byte em A para string em decimal no */
/* buffer apontado por DE */
/* Destroi AF, BC, HL, DE */
/* ------------------------------------------------ */
DecToAscii:
	ld	h,0
	ld	l,a	/* copiar A para HL */
	ld	(iy+TEMP),1	/* flag para indicar que devemos cortar os zeros a esquerda */
	ld	bc,-100	/* centenas */
	call	DecToAscii_num1
	ld	c,-10	/* dezenas */
	call	DecToAscii_num1
	ld	(iy+TEMP),2	/* unidade deve exibir 0 se for zero e nao corta-lo */
	ld	c,-1	/* unidades */
DecToAscii_num1:
	ld	a,'0'-1
DecToAscii_num2:
	inc	a	/* contar o valor em ascii de '0' a '9' */
	add	hl,bc	/* somar com negativo */
	jr	c,DecToAscii_num2	/* ainda nao zeramos */
	sbc	hl,bc	/* retoma valor original */
	dec	(iy+TEMP)	/* se flag do corte do zero indicar para nao cortar, pula */
	jr	nz,DecToAscii_naozero
	cp	'0'	/* devemos cortar os zeros a esquerda. Eh zero? */
	jr	nz,DecToAscii_naozero
	inc	(iy+TEMP)	/* se for zero, nao salvamos e voltamos a flag */
	ret
DecToAscii_naozero:
	ld	(de),a	/* eh zero ou eh outro numero, salvar */
	inc	de	/* incrementa ponteiro de destino */
	ret

/* ------------------------------------------------ */
/* Converte o byte em A para string em hexa no */
/* buffer apontado por DE */
/* Destroi AF, C, DE */
/* ------------------------------------------------ */
HexToAscii:
	ld	c,a
	rra
	rra
	rra
	rra
	call	HexToAscii_conv
	ld	a,c
HexToAscii_conv:
	and	0x0F
	add	a,0x90
	daa
	adc	a,0x40
	daa
	ld	(de),a
	inc	de
	ret

/* ------------------------------------------------ */
/* Converte o byte em A para string em decimal e */
/* imprime na tela */
/* Destroi AF, BC, HL, DE */
/* ------------------------------------------------ */
printDecToAscii:
	ld	h,0
	ld	l,a	/* copiar A para HL */
	ld	b,1	/* flag para indicar que devemos cortar os zeros a esquerda */
	ld	de,-100	/* centenas */
	call	printDecToAscii_num1
	ld	e,-10	/* dezenas */
	call	printDecToAscii_num1
	ld	b,2	/* unidade deve exibir 0 se for zero e nao corta-lo */
	ld	e,-1	/* unidades */
printDecToAscii_num1:
	ld	a,'0'-1
printDecToAscii_num2:
	inc	a	/* contar o valor em ascii de '0' a '9' */
	add	hl,de	/* somar com negativo */
	jr	c,printDecToAscii_num2	/* ainda nao zeramos */
	sbc	hl,de	/* retoma valor original */
	djnz	printDecToAscii_naozero	/* se flag do corte do zero indicar para nao cortar, pula */
	cp	'0'	/* devemos cortar os zeros a esquerda. Eh zero? */
	jr	nz,printDecToAscii_naozero
	inc	b	/* se for zero, nao imprimimos e voltamos a flag */
	ret
printDecToAscii_naozero:
	push	hl	/* nao eh zero ou eh outro numero, imprimir */
	push	bc
	push	de
	call	CHPUT
	pop	de
	pop	bc
	pop	hl
	ret

/* ------------------------------------------------ */
/* Procura pelo nome do fabricante em uma tabela. */
/* A contem o byte do fabricante */
/* Devolve HL apontando para o buffer do fabricante */
/* e BC com o comprimento do texto */
/* Destroi AF, BC, HL */
/* ------------------------------------------------ */
pegaFabricante:
	ld	c,a
	ld	hl,tblFabricantes

pegaFabricante_loop:
	ld	a,(hl)
	inc	hl
	cp	c
	jr	z,pegaFabricante_achado
	or	a
	jr	z,pegaFabricante_achado
	push	bc
	call	pegaFabricante_achado
	add	hl,bc
	inc	hl
	pop	bc
	jr	pegaFabricante_loop

pegaFabricante_achado:
	ld	c,0
	push	hl
	xor	a
pegaFabricante_loop2:
	inc	c
	inc	hl
	cp	(hl)
	jr	nz,pegaFabricante_loop2
	pop	hl
	ld	b,0
	ret

tblFabricantes:
	.db	1
	.ascii	"Panasonic"
	.db	0
	.db	2
	.ascii	"Toshiba"
	.db	0
	.db	3
	.ascii	"SanDisk"
	.db	0
	.db	4
	.ascii	"SMI-S"
	.db	0
	.db	6
	.ascii	"Renesas"
	.db	0
	.db	17
	.ascii	"Dane-Elec"
	.db	0
	.db	19
	.ascii	"KingMax"
	.db	0
	.db	21
	.ascii	"Samsung"
	.db	0
	.db	24
	.ascii	"Infineon"
	.db	0
	.db	26
	.ascii	"PQI"
	.db	0
	.db	27
	.ascii	"Sony"
	.db	0
	.db	28
	.ascii	"Transcend"
	.db	0
	.db	29
	.ascii	"A-DATA"
	.db	0
	.db	31
	.ascii	"SiliconPower"
	.db	0
	.db	39
	.ascii	"Verbatim"
	.db	0
	.db	65
	.ascii	"OKI"
	.db	0
	.db	115
	.ascii	"SilverHT"
	.db	0
	.db	137
	.ascii	"L.Data"
	.db	0
	.db	0
	.ascii	"Generico"
	.db	0

/* ========================================================================== */
strTitle:
	.ascii	"FBLabs SDHC driver v"
	.db	VER_MAIN+0x30
	.ascii	"."
	.db	VER_SEC+0x30
	.ascii	"."
	.db	VER_REV+0x30
	.db	13,10,0

strCrLf:
	.db	13,10,0
strCartao:
	.ascii	"Slot "
	.db	0
strVazio:
	.ascii	"Empty"
	.db	13,10,0
strNaoIdentificado:
	.ascii	"Unknown!"
	.db	13,10,0
strMr_mp_desativada:
	.ascii	"Slot expander/Mapper/MegaRAM disabled"
	.db	13,10,0
strMapper:
	.ascii	"Slot expanded and Memory Mapper enabled"
	.db	13,10,0
strMegaram:
	.ascii	"Slot expander and MegaRAM enabled"
	.db	13,10,0
strSDV1:
	.ascii	"SDV1 - "
	.db	0
strSDV2:
	.ascii	"SDV2 - "
	.db	0
NOSDM_S:
	.ascii	"SD Mapper: no interface found"
	.db	13,10,0


/*============================================================================= */
/* The layer that makes this a driver in RAM (MSXDOS) */
/*============================================================================= */

/* The driver runs in 4100h of a segment of the mapper, in page 1, and the */
/* registers of the interface are in page 1 of its slot: each one is read */
/* and written through RDSLT and WRSLT, keeping every register and the */
/* flags, and the 512-byte transfers run from page 3, from a routine */
/* copied to the stack that puts the slot of the interface in page 1. */

RAMAD0 = 0xF341	/* The RAM slots of pages 0-3 */
DRVTBL = 0xFB21	/* Drives and slot of each disk interface */

/* Driver query 6: initialize the driver in RAM */
/* Input:  B = RAM slot, C = segment of the driver, DE = character output */
/* Output: A = RESULT_OK or RESULT_INIT_ERROR, B = 0 (no hooks) */

DO_DRVQ_INIT_RAM:
	ld	a,b
	ld	(MYSLOT),a
	ld	a,c
	ld	(MYSEG),a
	ld	(PRTRT),de
	call	FIND_SDM
	jr	c,DO_DRVQ_INIT_RAM_nosdm
	call	SDM_INIT
	ld	b,0
	xor	a
	ret
DO_DRVQ_INIT_RAM_nosdm:
	ld	de,NOSDM_S
	call	printString
	ld	a,RESULT_INIT_ERROR
	ret

/* Driver query 7: shut down the driver in RAM */

DO_DRVQ_SHUTDOWN_RAM:
	xor	a
	ret

/* A character to the routine the initialization got; every register is */
/* kept but AF */
CHPUT:
	push	hl
	ld	hl,(PRTRT)
	ex	(sp),hl
	ret

/* Find the slot of the interface, SDMSLOT: the one in the initialization */
/* data ("n" or "n-m", as DEVICE=SDMAPPER.DRV 1 gives it), or the first */
/* one, among the slots that are neither RAM nor a disk interface, that */
/* answers as the SPI port.  Output: Cy if none. */

FIND_SDM:
	ld	hl,0x4000	/* The initialization data */
	ld	a,(hl)
	or	a
	jr	z,FIND_SDM_scan
	ld	b,a
FIND_SDM_skip:
	inc	hl
	ld	a,(hl)
	cp	' '
	jr	nz,FIND_SDM_digit
	djnz	FIND_SDM_skip
	jr	FIND_SDM_scan
FIND_SDM_digit:
	sub	'0'
	cp	4
	jr	nc,FIND_SDM_scan
	ld	c,a	/* C = primary slot */
	inc	hl
	ld	a,(hl)
	cp	'-'
	ld	a,c
	jr	nz,FIND_SDM_given
	inc	hl
	ld	a,(hl)
	sub	'0'
	cp	4
	jr	nc,FIND_SDM_scan
	rlca
	rlca
	or	c
	or	0x80
FIND_SDM_given:
	call	TEST_SDM
	ret	nc
	scf
	ret
FIND_SDM_scan:
	ld	c,0	/* Primary slot */
FIND_SDM_prim:
	ld	hl,EXPTBL
	ld	a,l
	add	a,c
	ld	l,a
	ld	a,(hl)
	and	0x80
	or	c	/* A = slot, expanded or not */
	ld	b,4
	jp	p,FIND_SDM_one
FIND_SDM_sec:
	push	bc
	call	FIND_SDM_try
	pop	bc
	ret	nc
	add	a,4
	djnz	FIND_SDM_sec
	jr	FIND_SDM_nextprim
FIND_SDM_one:
	call	FIND_SDM_try
	ret	nc
FIND_SDM_nextprim:
	inc	c
	ld	a,c
	cp	4
	jr	nz,FIND_SDM_prim
	scf
	ret

/* Try the slot in A unless it is RAM or a disk interface (DRVTBL). */
/* Output: Cy if it is not the interface; A is kept */
FIND_SDM_try:
	push	af
	ld	hl,RAMAD0
	ld	b,4
FIND_SDM_ram:
	cp	(hl)
	jr	z,FIND_SDM_no
	inc	hl
	djnz	FIND_SDM_ram
	ld	hl,DRVTBL+1
	ld	b,4
FIND_SDM_drv:
	cp	(hl)
	jr	z,FIND_SDM_no
	inc	hl
	inc	hl
	djnz	FIND_SDM_drv
	call	TEST_SDM
	jr	c,FIND_SDM_no
	pop	af
	or	a
	ret
FIND_SDM_no:
	pop	af
	scf
	ret

/* Is the interface in slot A?  With the SPI port on and no card */
/* selected, the status register reads with bits 7 and 6 clear (no */
/* transfer, reserved; v2: bits 7-2) and the data port gives FFh for any */
/* byte sent.  The v1 first: on a v2 its data port reads the flash, and */
/* on a v1 the status register of the v2 too.  If so SDMSLOT is A and */
/* SDMV2 the version.  Output: Cy if not; A is kept */
TEST_SDM:
	ld	(SDMSLOT),a
	push	af
	xor	a
	call	TEST_SDM_v
	jr	nc,TEST_SDM_yes
	ld	a,1
	call	TEST_SDM_v
	jr	c,TEST_SDM_none
TEST_SDM_yes:
	pop	af
	or	a
	ret
TEST_SDM_none:
	pop	af
	scf
	ret

/* The test of the version A (0: v1, 1: v2) */
TEST_SDM_v:
	call	SET_VER
	push	af
	call	modoSPI
	call	desabilitaSDs
	ld	e,0xC0
	ld	a,(SDMV2)
	or	a
	jr	z,TEST_SDM_mask
	ld	e,0xFC
TEST_SDM_mask:
	call	RD_CFG
	and	e
	jr	nz,TEST_SDM_no
	xor	a
	call	WR_SPI
	call	RD_SPI
	inc	a
	jr	nz,TEST_SDM_no
	call	modoROM
	pop	af
	or	a
	ret
TEST_SDM_no:
	call	modoROM
	pop	af
	scf
	ret

/* The version A (0: v1, 1: v2): SDMV2 and the addresses of its registers; */
/* every register is kept */
SET_VER:
	push	hl
	ld	(SDMV2),a
	ld	hl,PORTSPI
	or	a
	jr	z,SET_VER_1
	ld	hl,V2SPI
SET_VER_1:
	ld	(SPIADR),hl
	ld	hl,PORTCFG
	jr	z,SET_VER_2
	ld	hl,V2CFG
SET_VER_2:
	ld	(CFGADR),hl
	ld	hl,CHAVEIASPI
	jr	z,SET_VER_3
	ld	hl,V2PAGE
SET_VER_3:
	ld	(MODEADR),hl
	pop	hl
	ret

/* --- The registers, through the slot of the interface */

/* ------------------------------------------------ */
/* Chaveia para modo SPI / modo ROM */
/* (v2: the page 7 of the flash, the page 0 again) */
/* ------------------------------------------------ */
modoSPI:
	push	af
	ld	a,(SDMV2)
	or	a
	ld	a,1
	jr	z,modoSPI_1
	ld	a,7
modoSPI_1:
	call	WR_MODE
	pop	af
	ret

modoROM:
	push	af
	xor	a
	call	WR_MODE
	pop	af
	ret

/* The card C (1 or 2) is in: Z if so.  Corrupts AF */
CARD_IN:
	ld	a,(SDMV2)
	or	a
	jr	nz,CARD_IN_v2
	call	RD_CFG
	and	c
	ret
CARD_IN_v2:
	ld	a,c	/* its status, with it selected */
	call	WR_CFG
	call	RD_CFG
	call	desabilitaSDs
	and	2
	ret

/* The card C (1 or 2) is not write protected: NZ if so.  Corrupts AF */
CARD_WR:
	ld	a,(SDMV2)
	or	a
	jr	nz,CARD_WR_v2
	push	bc
	sla	c	/* bits 2 or 3 */
	sla	c
	call	RD_CFG
	and	c
	pop	bc
	ret
CARD_WR_v2:
	ld	a,c
	call	WR_CFG
	call	RD_CFG
	call	desabilitaSDs
	cpl
	and	4
	ret

RD_SPI:
	push	hl
	ld	hl,(SPIADR)
	jr	sdm_rd
RD_CFG:
	push	hl
	ld	hl,(CFGADR)

/* A := the byte at HL of the slot of the interface; every other register */
/* and the flags are kept, and the interrupts are left as they were */
/* (the caller pushed HL) */
sdm_rd:
	push	af
	push	bc
	push	de
	ld	a,i	/* P/V := interrupts enabled */
	push	af
	ld	a,(SDMSLOT)
	call	0x000C	/* RDSLT */
	ld	(SDM_TMP),a
	pop	af
	jp	po,sdm_rd_di
	ei
sdm_rd_di:
	pop	de
	pop	bc
	pop	af
	ld	a,(SDM_TMP)
	pop	hl
	ret

WR_SPI:
	push	hl
	ld	hl,(SPIADR)
	jr	sdm_wr
WR_CFG:
	push	hl
	ld	hl,(CFGADR)
	jr	sdm_wr
WR_MODE:
	push	hl
	ld	hl,(MODEADR)

/* The byte at HL of the slot of the interface := A; every register and */
/* the flags are kept (the caller pushed HL) */
sdm_wr:
	push	af
	push	bc
	push	de
	ld	e,a
	ld	a,i
	push	af
	ld	a,(SDMSLOT)
	call	0x0014	/* WRSLT */
	pop	af
	jp	po,sdm_wr_di
	ei
sdm_wr_di:
	pop	de
	pop	bc
	pop	af
	pop	hl
	ret

/* --- Transfers: HL = source, DE = destination, BC = length, one of the */
/* two in the SPI window of the interface (4000h-47FFh, v2 7B00h-7EFFh: */
/* the 1 KB from SPIADR); as LDIR, HL and */
/* DE advance and BC ends zero.  The other side in page 1 (the segment of */
/* the driver) goes through 64 bytes of the stack. */

SDM_LDIR:
	push	af
	push	ix
	ld	a,b
	or	c
	jp	z,sldir_ret
	ld	a,(SPIADR+1)	/* Reading: HL in the SPI window */
	cpl
	inc	a
	add	a,h
	cp	4
	jr	nc,sldir_write
	ld	a,d
	and	0xC0
	cp	0x40
	jr	z,sldir_rchunk
	call	SDM_XFER
	jp	sldir_ret
sldir_write:
	ld	a,h
	and	0xC0
	cp	0x40
	jr	z,sldir_wchunk
	call	SDM_XFER
	jp	sldir_ret

sldir_rchunk:	/* interface -> stack -> page 1 */
	ld	ix,0-64
	add	ix,sp
	ld	sp,ix
sldir_rloop:
	ld	(XF_LEFT),bc
	call	sldir_n	/* BC := the chunk */
	push	de
	push	bc
	push	ix
	pop	de
	call	SDM_XFER
	pop	bc
	pop	de
	push	hl
	push	ix
	pop	hl
	push	bc
	ldir
	pop	bc
	pop	hl
	call	sldir_less
	jr	nz,sldir_rloop
	jr	sldir_unchunk

sldir_wchunk:	/* page 1 -> stack -> interface */
	ld	ix,0-64
	add	ix,sp
	ld	sp,ix
sldir_wloop:
	ld	(XF_LEFT),bc
	call	sldir_n
	push	de
	push	bc
	push	ix
	pop	de
	ldir
	pop	bc
	pop	de
	push	hl
	push	ix
	pop	hl
	push	bc
	call	SDM_XFER
	pop	bc
	pop	hl
	call	sldir_less
	jr	nz,sldir_wloop
sldir_unchunk:
	ld	ix,64
	add	ix,sp
	ld	sp,ix
sldir_ret:
	ld	bc,0
	pop	ix
	pop	af
	ret

/* BC := the smaller of BC and 64 */
sldir_n:
	ld	a,b
	or	a
	jr	nz,sldir_n64
	ld	a,c
	cp	64
	ret	c
sldir_n64:
	ld	bc,64
	ret

/* BC := what is left, (XF_LEFT) minus BC; NZ if it is not zero */
sldir_less:
	push	hl
	ld	hl,(XF_LEFT)
	or	a
	sbc	hl,bc
	ld	b,h
	ld	c,l
	pop	hl
	ld	a,b
	or	c
	ret

/* LDIR from page 3, with the interface in page 1 and the interrupts off */
SDM_XFER:
	ld	(XF_HL),hl
	ld	(XF_DE),de
	ld	(XF_BC),bc
	push	af
	ld	a,i
	push	af
	di
	ld	hl,0-(XFER_END-XFER_CODE)
	add	hl,sp
	ld	sp,hl
	ex	de,hl
	ld	hl,XFER_CODE
	ld	bc,XFER_END-XFER_CODE
	push	de
	ldir
	pop	hl
	ld	(XF_JP+1),hl
	push	hl
	ld	bc,XFER_SDMSLOT-XFER_CODE
	add	hl,bc
	ld	a,(SDMSLOT)
	ld	(hl),a
	pop	hl
	ld	bc,XFER_MYSLOT-XFER_CODE
	add	hl,bc
	ld	a,(MYSLOT)
	ld	(hl),a
	ld	hl,(XF_HL)
	ld	de,(XF_DE)
	ld	bc,(XF_BC)
	call	XF_JP
	ld	(XF_HL),hl
	ld	(XF_DE),de
	ld	hl,XFER_END-XFER_CODE
	add	hl,sp
	ld	sp,hl
	pop	af
	jp	po,sdm_xfer_di
	ei
sdm_xfer_di:
	pop	af
	ld	hl,(XF_HL)
	ld	de,(XF_DE)
	ld	bc,0
	ret
XF_JP:
	jp	0

/* Copied to the stack: the slots are patched in */
XFER_CODE:
	push	hl
	push	de
	push	bc
	.db	0x3E	/* ld a,n */
XFER_SDMSLOT:
	.db	0
	ld	h,0x40
	call	0x0024	/* ENASLT: the interface in page 1 */
	pop	bc
	pop	de
	pop	hl
	ldir
	push	hl
	push	de
	push	bc
	.db	0x3E
XFER_MYSLOT:
	.db	0
	ld	h,0x40
	call	0x0024	/* ENASLT: the driver again */
	pop	bc
	pop	de
	pop	hl
	ret
XFER_END:

/* --- Variables and work area, in the segment */

PRTRT:	.dw	0
XF_HL:	.dw	0
XF_DE:	.dw	0
XF_BC:	.dw	0
XF_LEFT:	.dw	0
MYSLOT:	.db	0
MYSEG:	.db	0
SDMSLOT:	.db	0
SDMV2:	.db	0	/* 1: the SD Mapper v2 */
SPIADR:	.dw	PORTSPI	/* its registers */
CFGADR:	.dw	PORTCFG
MODEADR:	.dw	CHAVEIASPI
SDM_TMP:	.db	0
STRBUF:
	.ds	72
WRK:
	.ds	WORKAREA_LEN

DRV_END:
__endasm;
