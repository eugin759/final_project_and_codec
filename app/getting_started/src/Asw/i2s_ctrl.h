#ifndef I2S_CTRL_H_
#define I2S_CTRL_H_

#include <stdint.h>
#include <stdbool.h>

/**
 * \brief Initializes the SSC peripheral in I2S Master Mode.
 * 
 * \param sample_rate The desired audio sample rate (e.g., 48000, 44100).
 * 
 * This function configures the SSC peripheral to act as an I2S master,
 * generating the Bit Clock (TK) and Word Select/Frame Sync (TF) based 
 * on the system's Master Clock (MCK). 
 * It configures a standard 16-bit, 2-channel I2S stream.
 */
void I2S_Ctrl_Init(uint32_t sample_rate);

#endif /* I2S_CTRL_H_ */
