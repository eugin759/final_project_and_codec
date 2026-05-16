#include "xdmac_ctrl.h"
#include "samv71q21.h"

/* Use XDMAC Channel 0 for the SSC RX background transfer */
#define XDMAC_CH_SSC_RX 0

void XDMAC_Ctrl_Init(void)
{
    /* Enable XDMAC clock in PMC 
     * ID_XDMAC is 58, which resides in the PCER1 register (58 - 32 = 26). 
     */
    PMC->PMC_PCER1 = (1u << (ID_XDMAC - 32));
}

void XDMAC_Start_Rx_Transfer(uint32_t *dest_buffer, uint32_t length)
{
    /* 1. Disable the channel before configuring */
    XDMAC->XDMAC_GD = (XDMAC_GD_DI0 << XDMAC_CH_SSC_RX);

    /* 2. Configure Source Address: SSC Receive Holding Register (Fixed) */
    XDMAC->XDMAC_CHID[XDMAC_CH_SSC_RX].XDMAC_CSA = (uint32_t)&(SSC->SSC_RHR);

    /* 3. Configure Destination Address: Destination Buffer in RAM (Incremented) */
    XDMAC->XDMAC_CHID[XDMAC_CH_SSC_RX].XDMAC_CDA = (uint32_t)dest_buffer;

    /* 4. Configure Block Length (Number of data chunks) */
    XDMAC->XDMAC_CHID[XDMAC_CH_SSC_RX].XDMAC_CUBC = XDMAC_CUBC_UBLEN(length);

    /* 5. Configure Channel Control Register
     * - TYPE: Peripheral to Memory
     * - MBSIZE: Single data burst
     * - DSYNC: Hardware synchronization driven by Peripheral to Memory
     * - CSIZE: Chunk size of 1 data unit
     * - DWIDTH: 32-bit word size
     * - SAM: Fixed Source Address (SSC RHR doesn't move)
     * - DAM: Incremented Destination Address (RAM buffer increments)
     * - PERID: Hardware Request ID (Mapped to ID_SSC)
     */
    XDMAC->XDMAC_CHID[XDMAC_CH_SSC_RX].XDMAC_CC = 
          XDMAC_CC_TYPE_PER_TRAN
        | XDMAC_CC_MBSIZE_SINGLE
        | XDMAC_CC_DSYNC_PER2MEM
        | XDMAC_CC_CSIZE_CHK_1
        | XDMAC_CC_DWIDTH_WORD
        | XDMAC_CC_SAM_FIXED_AM
        | XDMAC_CC_DAM_INCREMENTED_AM
        | XDMAC_CC_PERID(33); /* HW Interface 33 = SSC RX */

    /* 6. Clear pending interrupts for the channel (read clears it) */
    (void)XDMAC->XDMAC_CHID[XDMAC_CH_SSC_RX].XDMAC_CIS;

    /* Flush SSC registers to clear RXOVR and RXRDY before enabling DMA */
    (void)SSC->SSC_SR;
    (void)SSC->SSC_RHR;

    /* 7. Enable the channel to arm the background transfer */
    XDMAC->XDMAC_GE = (XDMAC_GE_EN0 << XDMAC_CH_SSC_RX);
}
