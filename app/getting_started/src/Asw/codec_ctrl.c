#include "codec_ctrl.h"
#include "twi_ctrl.h"
#include <stddef.h>

#define WM8904_ADDR 0x1A

/* WM8904 uses 8-bit register addresses and 16-bit register data */
typedef struct {
    uint8_t reg;
    uint8_t val[2]; // MSB first, then LSB
} wm8904_reg_t;

/* Standard initialization sequence for WM8904 */
/* Standard initialization sequence for WM8904 - Versión Extendida */
static const wm8904_reg_t wm8904_init_seq[] = {
    { 0x00, {0x00, 0x00} }, /* R0: Reset */
    { 0x04, {0x00, 0x19} }, /* R4: Bias y VMID (Encendido analógico) */
    { 0x05, {0x00, 0x47} }, /* R5: VMID startup rápido */
    { 0x0D, {0x00, 0x01} }, /* R13: MIC Bias enable */
    { 0x0C, {0x00, 0x03} }, /* R12: PGA enable (INL_ENA y INR_ENA) */
    { 0x12, {0x00, 0x03} }, /* R18: ADC enable (ADCL_ENA y ADCR_ENA) */
    { 0x14, {0x84, 0x5E} }, /* R20: FLL Control 1 */
    { 0x16, {0x00, 0x06} }, /* R22: Clock Rates 1 */
    { 0x2C, {0x00, 0x1F} }, /* R44: Input Left (Max Volume, Unmuted) */
    { 0x2D, {0x00, 0x1F} }, /* R45: Input Right (Max Volume, Unmuted) */
    { 0x2E, {0x00, 0x11} }, /* R46: Analogue Left Input 1 (Differential Line: IN1L+, IN2L-) */
    { 0x2F, {0x00, 0x21} }, /* R47: Analogue Right Input 1 (Differential Line: IN1R+, IN3R-) */
    { 0x18, {0x00, 0x02} }, /* R24: Audio Interface 0 (I2S 16-bit) */
    { 0x19, {0x00, 0x02} }  /* R25: Audio Interface 1 (Sample Rate) */
};

#define INIT_SEQ_LEN (sizeof(wm8904_init_seq) / sizeof(wm8904_init_seq[0]))

static volatile uint32_t current_init_step = 0;
static volatile bool codec_init_complete = false;

/* Callback to process the background TWI sequence */
static void codec_twi_callback(TwiStatus_t status) {
    if (status == TWI_SUCCESS) {
        current_init_step++;
        if (current_init_step < INIT_SEQ_LEN) {
            /* Send the next register in the sequence */
            TWI_Ctrl_Write(WM8904_ADDR, 
                           wm8904_init_seq[current_init_step].reg, 
                           1, 
                           wm8904_init_seq[current_init_step].val, 
                           2);
        } else {
            /* Sequence fully completed */
            codec_init_complete = true;
        }
    } else {
        /* Error handling (e.g. NACK). Abort sequence for now. */
        codec_init_complete = true;
    }
}

void Codec_Init(void) {
    current_init_step = 0;
    codec_init_complete = false;
    
    /* Register the global callback for TWI events */
    TWI_Ctrl_SetCallback(codec_twi_callback);
    
    /* Start the transfer of the first register if the sequence isn't empty */
    if (INIT_SEQ_LEN > 0) {
        TWI_Ctrl_Write(WM8904_ADDR, 
                       wm8904_init_seq[0].reg, 
                       1, 
                       wm8904_init_seq[0].val, 
                       2);
    } else {
        codec_init_complete = true;
    }
}

bool Codec_IsInitComplete(void) {
    return codec_init_complete;
}
