#include "samv71q21.h"
#include "Fpu.h"
#include "twi_ctrl.h"
#include "codec_ctrl.h"
#include "i2s_ctrl.h"
#include "xdmac_ctrl.h"
#include "fft_ctrl.h"
#include "chip.h"

#include "wm8904.h"

/* Global static arrays for the data */
int32_t pcm_buffer[1024]; /* Raw DMA PCM buffer */
float audio_input[1024];  /* Converted float buffer for FFT */
float fft_magnitude[1024];
uint32_t max_index;
float max_power;
uint8_t id_buffer[2] = {0, 0};

/* Diagnostic Instrumentation (Hardware Dashboard) */
volatile uint8_t debug_i2c_ok = 0;
volatile uint8_t debug_i2s_active = 0;
volatile uint8_t debug_codec_id_match = 0;

volatile uint8_t debug_i2c_timeout = 0;

int main(void)
{
    uint32_t rx_count = 0;
    uint32_t i;
    uint32_t dummy;
    uint32_t timeout_counter;

    /* Disable the Watchdog Timer (standard SAMV71 practice) */
    WDT->WDT_MR = WDT_MR_WDDIS;

    /* Enable hardware floating-point unit */
    Fpu_Enable();

    /* Initialize all modules sequentially */
    TWI_Ctrl_Init();
    Codec_Init();

    /* --- DIAGNOSTIC LAYER (Hardware Dashboard) --- */
    
    /* 
     * 1. I2C (Control Path) & 3. Codec (Hardware) Validation
     * Test if I2C Master can generate a START condition and receive a hardware ACK.
     * We read the known constant ID register from the WM8904.
     */
    
    /* Wait for background Codec_Init to clear the bus, with a timeout */
    timeout_counter = 0;
    while (TWI_Ctrl_IsBusy() && timeout_counter < 500000) {
        timeout_counter++;
    }
    if (timeout_counter >= 500000) {
        debug_i2c_timeout = 1;
    }

    TWI_Ctrl_Read(WM8904_SLAVE_ADDRESS, WM8904_REG_RESET, 1, id_buffer, 2);
    
    /* Non-blocking TWI Read: wait for interrupt-driven transaction to finish */
    timeout_counter = 0;
    while (TWI_Ctrl_IsBusy() && timeout_counter < 500000) {
        timeout_counter++;
    }
    
    if (timeout_counter >= 500000) {
        debug_i2c_timeout = 1;
    }

    /* Validate the expected WM8904 ID (0x8904) */
    if (id_buffer[0] == 0x89 && id_buffer[1] == 0x04) {
        debug_i2c_ok = 1;         // Proves START + ACK
        debug_codec_id_match = 1; // Proves chip is powered and responsive
    }

    /* 
     * 2. I2S/SSC (Data Path) Validation
     * Implement a check to see if I2S clocks (BCLK/LRCK) are present.
     * We verify if the SSC registers show live data activity (Receive Holding Register updates).
     */
    I2S_Ctrl_Init(48000);
    
    rx_count = 0;
    for (i = 0; i < 500000; i++) {
        if (SSC->SSC_SR & SSC_SR_RXRDY) {
            dummy = SSC->SSC_RHR; // Read to clear RXRDY flag
            rx_count++;
            if (rx_count > 10) {
                debug_i2s_active = 1;
                break;
            }
        }
    }
    /* --- END DIAGNOSTIC LAYER --- */

    XDMAC_Ctrl_Init();

    /* Start the DMA transfer for 1024 samples */
    XDMAC_Start_Rx_Transfer((uint32_t *)pcm_buffer, 1024);

    /* 
     * Create a reliable blocking wait loop to poll the XDMAC status register 
     * until the transfer of 1024 samples is physically complete.
     * Channel 0 is used by XDMAC_Start_Rx_Transfer.
     */
    while ((XDMAC->XDMAC_CHID[0].XDMAC_CIS & XDMAC_CIS_BIS) == 0) {
        /* Wait for End of Block Interrupt Status flag */
    }

    /* --- GHOST SIGNAL INJECTION (ISOLATED FOR HARDWARE MODE) --- */
    /* Bypass analog failures: overwrite pcm_buffer with a synthetic 1kHz square wave */
    /*
    for (i = 0; i < 1024; i++) {
        // At 48kHz, a 1kHz wave takes 48 frames (96 interleaved samples) per cycle.
        // Half-cycle is 48 samples.
        if ((i % 96) < 48) {
            pcm_buffer[i] = 0x00003FFF;
        } else {
            pcm_buffer[i] = (int32_t)0xFFFFC000;
        }
    }
    */
    /* ----------------------------------------------------------- */

    /* Convert 16-bit raw PCM data to float for the FPU/FFT to prevent Subnormal NaN exceptions */
    for (i = 0; i < 1024; i++) {
        /* Extract 16-bit signed PCM from the 32-bit SSC register read */
        int16_t sample = (int16_t)(pcm_buffer[i] & 0xFFFF);
        audio_input[i] = (float)sample;
    }

    /* Once complete, execute the FFT wrapper */
    FFT_Ctrl_Process(audio_input, fft_magnitude, 1024, &max_index, &max_power);

    /* 
     * End of execution.
     * INSTRUCTION: Pause the debugger here and use winIDEA's memory export 
     * feature to graph the `audio_input` and `fft_magnitude` arrays.
     */
    while (1) {
        //__BKPT(0); /* winIDEA export breakpoint */
      //__asm("BKPT #0");
      __asm("nop");
    }

    return 0;
}