#ifndef FFT_CTRL_H_
#define FFT_CTRL_H_

#include <stdint.h>

/**
 * \brief Wrapper to process real-valued audio samples through the Fast Fourier Transform.
 * 
 * \param input_audio      Pointer to the real-valued input audio array (size: length).
 * \param output_magnitude Pointer to the output magnitude array (size: length).
 * \param length           Number of samples (supported: 256, 512, 1024, 2048).
 * \param max_index        Pointer to store the frequency bin index with maximum power.
 * \param max_power        Pointer to store the maximum power value.
 */
void FFT_Ctrl_Process(float *input_audio, float *output_magnitude, uint32_t length, uint32_t *max_index, float *max_power);

#endif /* FFT_CTRL_H_ */
