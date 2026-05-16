#ifndef XDMAC_CTRL_H_
#define XDMAC_CTRL_H_

#include <stdint.h>

/**
 * \brief Initializes the XDMAC peripheral clock via PMC.
 */
void XDMAC_Ctrl_Init(void);

/**
 * \brief Configures and starts a single block transfer from SSC RX to memory.
 * 
 * \param dest_buffer Pointer to the destination RAM buffer.
 * \param length      Number of 32-bit words to transfer.
 */
void XDMAC_Start_Rx_Transfer(uint32_t *dest_buffer, uint32_t length);

#endif /* XDMAC_CTRL_H_ */
