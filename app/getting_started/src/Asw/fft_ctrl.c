#include "fft_ctrl.h"
#include "fft.h" 

/* Maximum FFT size supported by the library implementation (fft_float.c) */
#define MAX_FFT_SIZE 2048

/* 
 * The underlying arm_cfft_f32 function requires the input to be an array
 * of interleaved real and imaginary values. We allocate a static buffer
 * capable of holding the maximum supported FFT size to avoid dynamic allocation.
 * Size is MAX_FFT_SIZE * 2 (Real + Imaginary).
 */
static float complex_input_buffer[MAX_FFT_SIZE * 2];

void FFT_Ctrl_Process(float *input_audio, float *output_magnitude, uint32_t length, uint32_t *max_index, float *max_power)
{
    uint32_t i;

    /* Protect against overflowing our static buffer */
    if (length > MAX_FFT_SIZE) {
        length = MAX_FFT_SIZE;
    }

    /* 
     * Format real input to complex input:
     * Even indices = Real part (audio sample)
     * Odd indices  = Imaginary part (0.0f)
     */
    for (i = 0; i < length; i++) {
        complex_input_buffer[i * 2]     = input_audio[i];
        complex_input_buffer[i * 2 + 1] = 0.0f;
    }

    /* 
     * Execute the FFT library function.
     * The complex_input_buffer is processed in-place, and the magnitudes
     * are computed and stored into the output_magnitude array.
     */
    fft(complex_input_buffer, output_magnitude, length, max_index, max_power);
}
