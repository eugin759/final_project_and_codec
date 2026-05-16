#ifndef CODEC_CTRL_H_
#define CODEC_CTRL_H_

#include <stdint.h>
#include <stdbool.h>

/**
 * \brief Initializes the onboard WM8904 audio codec.
 * Initiates the asynchronous I2C configuration sequence using the TWI control layer.
 */
void Codec_Init(void);

/**
 * \brief Checks if the codec initialization sequence has finished.
 * 
 * \return true if the configuration sequence is fully sent or aborted.
 */
bool Codec_IsInitComplete(void);

#endif /* CODEC_CTRL_H_ */
