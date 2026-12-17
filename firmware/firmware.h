/* The boot firmware of a disk interface (firmware/core.c and the hardware
 * of the interface, firmware/<name>.c).  Both reach their variables
 * through IY: at the INIT of the cartridge the area at FWTEMP, at the boot
 * the one in the page-3 part (S_VARS). */
#ifndef FIRMWARE_H
#define FIRMWARE_H

#define FWTEMP		0xC000	/* free at the INIT of the cartridges */
#define FW_DEVICES	2	/* devices of an interface: 1 and 2 */

#define V_LBA		0	/* 4: sector for HW_READ, absolute */
#define V_PART		4	/* 4: added to the sectors of FW_READ */
#define V_DEV		8	/* device of FW_READ, 1.. */
#define V_BASE		9	/* 2: where the page-3 part is, 0: at INIT */
#define V_CARDS		11	/* bit n: device n+1 initialized */
#define V_SDHC		12	/* bit n: device n+1 addressed by block */
#define V_HWDEV		13	/* device of HW_INIT and HW_READ */
#define V_HWBIT		14
#define V_HWARG		15	/* 2 */
#define V_TMP		17	/* 2 */
#define V_SIZE		20
#define V_BUF		20	/* 512: sector buffer (sector 0), right after */
#define V_ALL		(V_BUF + 512)

#endif
