#include <exec/types.h>
#include <proto/devicetree.h>
#include <resources/devicetree.h>

#include "emmc.h"
#include "hardware.h"

/* First two cells of an interrupt of the GIC: <type number flags> */
#define GIC_TYPE_SPI    0
#define GIC_SPI_BASE    32
#define GIC_PPI_BASE    16

/* Finds the first pin in "gpios" of a node: <&controller pin flags>. FALSE if there is none */
static BOOL find_pin(APTR key, struct DTReference *gpio, APTR DeviceTreeBase)
{
    return DT_GetReference(key, "gpios", "#gpio-cells", 0, gpio) == DTERR_OK && gpio->cells != 0;
}

/*
    BCM2712 (Pi 5 / CM5): the power and the voltage of the card are switched by pins of the always-on GPIO controller.
    The regulator of the card's power leads to it.
*/
static void find_card_power(struct EMMCBase *EMMCBase, APTR sd, APTR DeviceTreeBase)
{
    struct DTReference regulator, gpio;

    if (DT_GetReference(sd, "vmmc-supply", NULL, 0, &regulator) != DTERR_OK ||
        !find_pin(regulator.key, &gpio, DeviceTreeBase))
        return;

    ULONG pin = gpio.args[0];

    if (DT_IsCompatible(gpio.key, "brcm,brcmstb-gpio") && pin < 32 && (1UL << pin) == EMMC_BCM2712_GIO_SD_VCC)
        DT_GetRegAddress(gpio.key, 0, &EMMCBase->emmc_GioAon, NULL);
}

#define GPIO_ACTIVE_LOW     1       /* in the flags of a pin */

/* The activity LED. If the driver cannot switch it, or its pin belongs to somebody else, there is none */
static void find_led(struct EMMCBase *EMMCBase, APTR DeviceTreeBase)
{
    struct DTReference gpio;
    APTR regs = NULL;

    if (!find_pin(DT_OpenKey("/leds/led-act"), &gpio, DeviceTreeBase) || !DT_IsPinFree(gpio.key, gpio.args[0]))
        return;

    ULONG pin = gpio.args[0];

    if (EMMCBase->emmc_IsBCM2712)
    {
        /* First bank of the always-on controller, the one that switches the power of the card */
        if (DT_IsCompatible(gpio.key, "brcm,brcmstb-gpio") && pin < 32)
            DT_GetRegAddress(gpio.key, 0, &regs, NULL);
        if (regs != EMMCBase->emmc_GioAon)
            regs = NULL;
    }
    /* led() writes only the registers for the pins from 32 on */
    else if (DT_IsCompatible(gpio.key, "brcm,bcm2711-gpio") && pin >= 32 && pin < 58)
    {
        DT_GetRegAddress(gpio.key, 0, &regs, NULL);
    }

    EMMCBase->emmc_LedGpio = regs;
    EMMCBase->emmc_LedMask = 1UL << (pin & 31);
    EMMCBase->emmc_LedActiveLow = gpio.cells > 1 && (gpio.args[1] & GPIO_ACTIVE_LOW) != 0;
}

static void find_interrupt(struct EMMCBase *EMMCBase, APTR sd, APTR DeviceTreeBase)
{
    struct DTInterrupt interrupt;

    if (DT_GetInterrupt(sd, 0, &interrupt) != DTERR_OK)
        return;

    if (interrupt.cells != 3 || !DT_IsCompatible(interrupt.controller, "arm,gic-400"))
        return;

    EMMCBase->emmc_IntType = interrupt.specifier[2] & 0xf;
    EMMCBase->emmc_IntNumber =
        interrupt.specifier[1] + (interrupt.specifier[0] == GIC_TYPE_SPI ? GIC_SPI_BASE : GIC_PPI_BASE);
}

/* The memory that the controller reaches, with addresses for the 32 bits of an ADMA2 descriptor: the range with the table */
static void find_dma_range(struct EMMCBase *EMMCBase, APTR sd, APTR DeviceTreeBase)
{
    struct DTDMARange range;

    if (DT_FindDMARange(sd, EMMCBase->emmc_ADMA2Table, ADMA2_TABLE_SIZE, 32, &range) != DTERR_OK)
        return;

    EMMCBase->emmc_DMAStart = range.start;
    EMMCBase->emmc_DMAEnd = range.end;
    EMMCBase->emmc_DMAOffset = range.offsetLow;
}

void find_hardware(struct EMMCBase *EMMCBase, APTR DeviceTreeBase)
{
    /* On an error the address is not changed, it stays NULL */
    DT_GetRegAddress(DT_FindKeyByCompatible(NULL, "brcm,bcm2835-system-timer"), 0, &EMMCBase->emmc_TimerBase, NULL);

    APTR sd = DT_FindKeyByCompatible(NULL, "brcm,bcm2711-emmc2");

    if (sd == NULL)
    {
        /* BCM2712 has two of these controllers, the other one is for WiFi. The alias names the one of the card */
        sd = DT_FindKeyByAlias("mmc0");

        if (!DT_IsCompatible(sd, "brcm,bcm2712-sdhci") || !DT_IsAvailable(sd))
            return;

        EMMCBase->emmc_IsBCM2712 = 1;
        find_card_power(EMMCBase, sd, DeviceTreeBase);
    }

    DT_GetRegAddress(sd, 0, &EMMCBase->emmc_Regs, NULL);
    find_interrupt(EMMCBase, sd, DeviceTreeBase);
    find_dma_range(EMMCBase, sd, DeviceTreeBase);
    find_led(EMMCBase, DeviceTreeBase);
}
