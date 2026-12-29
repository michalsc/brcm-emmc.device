#ifndef __HARDWARE_H
#define __HARDWARE_H

#include "emmc.h"

/*
    Finds the hardware in the device tree and stores what the driver needs in EMMCBase: the registers of the SD
    controller, of the system timer, the mailbox and the GPIO controllers, the interrupt, and the memory reached by
    DMA. An address that was not found stays NULL. The table for ADMA2 has to be allocated before.

    Needs version 2 of devicetree.resource.
*/
void find_hardware(struct EMMCBase *EMMCBase, APTR DeviceTreeBase);

#endif /* __HARDWARE_H */
