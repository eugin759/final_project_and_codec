#include "samv71q21.h"
#include "Fpu.h"
#include "twi_ctrl.h"
#include "codec_ctrl.h"
#include "i2s_ctrl.h"
#include "xdmac_ctrl.h"
#include "fft_ctrl.h"
#include "chip.h"

/* Global static arrays for the data */
float audio_input[1024];
float fft_magnitude[1024];
uint32_t max_index;
float max_power;
uint8_t id_buffer[2] = {0, 0};

/* Diagnostic Instrumentation (Hardware Dashboard) */
volatile uint8_t debug_i2s_active = 0;

int main(void)
{
    uint32_t rx_count = 0;
    uint32_t i;
    uint32_t dummy;
    /* Disable the Watchdog Timer (standard SAMV71 practice) */
    WDT->WDT_MR = WDT_MR_WDDIS;

    /* Enable hardware floating-point unit */
    Fpu_Enable();

    /* Initialize all modules sequentially */
    TWI_Ctrl_Init();
    Codec_Init();
    
    TWI_Ctrl_Read(0x1A, 0x00, 1, id_buffer, 2);
    I2S_Ctrl_Init(48000);

    /* 
     * Defensive background diagnostic polling loop for I2SC0.
     * Safely polls the status register ready flags using native bitmasks 
     * before reading from the receiver holding register.
     */
    rx_count = 0;
    for (i = 0; i < 500000; i++) {
        if (I2SC0->I2SC_SR & I2SC_SR_RXRDY) {
            dummy = I2SC0->I2SC_RHR; /* Read to clear flag and ensure data alignment */
            rx_count++;
            if (rx_count > 10) {
                debug_i2s_active = 1;
                break;
            }
        }
    }
    XDMAC_Ctrl_Init();

    /* Start the DMA transfer for 1024 samples */
    XDMAC_Start_Rx_Transfer((uint32_t *)audio_input, 1024);

    /* 
     * Create a blocking wait loop to poll the XDMAC status register 
     * until the transfer of 1024 samples is complete.
     * Channel 0 is used by XDMAC_Start_Rx_Transfer.
     */
    while ((XDMAC->XDMAC_CHID[0].XDMAC_CIS & XDMAC_CIS_BIS) == 0) {
        /* Wait for End of Block Interrupt Status flag */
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