#include "twi_ctrl.h"
#include "samv71q21.h"
#include "board.h"
#include "pio.h"
#include "twi.h"
#include <stddef.h>

/* Frecuencia TWI */
#define TWI_CTRL_FREQ    400000U

/* Estados de la Máquina de Estados del TWI */
typedef enum {
    TWI_STATE_IDLE,
    TWI_STATE_WRITE,
    TWI_STATE_READ
} TwiState_t;

/* Contexto de Control del TWI */
typedef struct {
    volatile TwiState_t state;
    uint8_t *rx_buffer;
    const uint8_t *tx_buffer;
    uint32_t length;
    volatile uint32_t index;
    TwiCallback_t callback;
    volatile bool busy;
} TwiContext_t;

/* Variables Globales / Estáticas */
static TwiContext_t twiCtx;
/* Redefined PINS_TWI0 to enforce PIO_PULLUP since I2C requires pull-ups */
static const Pin pinsTwi0[] = {
    {PIO_PA3A_TWD0, PIOA, ID_PIOA, PIO_PERIPH_A, PIO_PULLUP},
    {PIO_PA4A_TWCK0, PIOA, ID_PIOA, PIO_PERIPH_A, PIO_PULLUP}
};

/**
 * @brief Inicializa TWIHS0 en modo maestro e interrupciones.
 */
void TWI_Ctrl_Init(void)
{
    /* Inicializar el contexto */
    twiCtx.state = TWI_STATE_IDLE;
    twiCtx.busy = false;
    twiCtx.callback = NULL;

    /* 1. Habilitar clock periférico (PMC) */
    PMC->PMC_PCER0 = (1u << ID_TWIHS0);
    PMC->PMC_PCER0 = (1u << ID_PIOA);

    /* 2. Configurar pines SDA/SCL */
    PIO_Configure(pinsTwi0, PIO_LISTSIZE(pinsTwi0));

    /* 3. Configurar TWI maestro */
    TWI_ConfigureMaster(
        TWIHS0,
        TWI_CTRL_FREQ,
        BOARD_MCK);

    /* 4. Configurar e Habilitar Interrupciones TWI en el NVIC */
    NVIC_ClearPendingIRQ(TWIHS0_IRQn);
    NVIC_SetPriority(TWIHS0_IRQn, 4); // Prioridad media estándar
    NVIC_EnableIRQ(TWIHS0_IRQn);
}

/**
 * @brief Configura el callback de notificación para la capa superior (ASW).
 */
void TWI_Ctrl_SetCallback(TwiCallback_t cb)
{
    twiCtx.callback = cb;
}

/**
 * @brief Retorna si hay una transferencia en progreso.
 */
bool TWI_Ctrl_IsBusy(void)
{
    return twiCtx.busy;
}

/**
 * @brief Escritura No Bloqueante (Interrupt-Driven)
 */
void TWI_Ctrl_Write(
    uint8_t slaveAddr,
    uint32_t regAddr,
    uint8_t regSize,
    const uint8_t *buffer,
    uint32_t length)
{
    if ((buffer == NULL) || (length == 0)) return;
    if (twiCtx.busy) return;

    /* Configurar contexto para escritura */
    twiCtx.busy = true;
    twiCtx.state = TWI_STATE_WRITE;
    twiCtx.tx_buffer = buffer;
    twiCtx.rx_buffer = NULL;
    twiCtx.length = length;
    twiCtx.index = 1; /* El primer byte se envía manual */

    /* Iniciamos la escritura enviando el primer byte */
    TWI_StartWrite(TWIHS0, slaveAddr, regAddr, regSize, buffer[0]);

    /* Habilitar interrupciones de transmisión y de error */
    TWI_EnableIt(TWIHS0, TWIHS_IER_TXRDY | TWIHS_IER_NACK);
}

/**
 * @brief Lectura No Bloqueante (Interrupt-Driven)
 */
void TWI_Ctrl_Read(
    uint8_t slaveAddr,
    uint32_t regAddr,
    uint8_t regSize,
    uint8_t *buffer,
    uint32_t length)
{
    if ((buffer == NULL) || (length == 0)) return;
    if (twiCtx.busy) return;

    /* Configurar contexto para lectura */
    twiCtx.busy = true;
    twiCtx.state = TWI_STATE_READ;
    twiCtx.rx_buffer = buffer;
    twiCtx.tx_buffer = NULL;
    twiCtx.length = length;
    twiCtx.index = 0;

    /* Iniciar la lectura */
    TWI_StartRead(TWIHS0, slaveAddr, regAddr, regSize);

    /* SAMV71: Si es un solo byte, el STOP debe programarse inmediatamente */
    if (length == 1) {
        TWI_Stop(TWIHS0);
    }

    /* Habilitar interrupciones de recepción y de error */
    TWI_EnableIt(TWIHS0, TWIHS_IER_RXRDY | TWIHS_IER_NACK);
}

/**
 * @brief Handler de Interrupción para TWIHS0.
 * Vinculado al Vector Table de SAMV71 en startup.
 */
void TWIHS0_Handler(void)
{
    uint32_t status = TWI_GetMaskedStatus(TWIHS0);

    /* 1. Manejo de Errores (NACK) */
    if (status & TWIHS_SR_NACK) {
        TWI_DisableIt(TWIHS0, TWIHS_IER_RXRDY | TWIHS_IER_TXRDY | TWIHS_IER_TXCOMP | TWIHS_IER_NACK);
        TWI_Stop(TWIHS0);
        
        twiCtx.state = TWI_STATE_IDLE;
        twiCtx.busy = false;
        
        if (twiCtx.callback != NULL) {
            twiCtx.callback(TWI_ERROR_NACK);
        }
        return;
    }

    /* 2. Manejo de Escritura (TXRDY) */
    if (twiCtx.state == TWI_STATE_WRITE) {
        if (status & TWIHS_SR_TXRDY) {
            if (twiCtx.index < twiCtx.length) {
                /* Enviar el siguiente byte */
                TWI_WriteByte(TWIHS0, twiCtx.tx_buffer[twiCtx.index++]);
            } else {
                /* Ya se enviaron todos los bytes a THR, generar STOP para el final de la transmisión */
                TWI_Stop(TWIHS0);
                TWI_DisableIt(TWIHS0, TWIHS_IER_TXRDY);
                TWI_EnableIt(TWIHS0, TWIHS_IER_TXCOMP);
            }
        }
    } 
    /* 3. Manejo de Lectura (RXRDY) */
    else if (twiCtx.state == TWI_STATE_READ) {
        if (status & TWIHS_SR_RXRDY) {
            /* Leer el byte que llegó */
            twiCtx.rx_buffer[twiCtx.index++] = TWI_ReadByte(TWIHS0);
            
            /* SAMV71: Programar el STOP antes de leer el último byte (i.e. al leer el penúltimo) */
            if (twiCtx.index == (twiCtx.length - 1)) {
                TWI_Stop(TWIHS0);
            } 
            /* Se ha leído la totalidad de los bytes solicitados */
            else if (twiCtx.index == twiCtx.length) {
                TWI_DisableIt(TWIHS0, TWIHS_IER_RXRDY);
                TWI_EnableIt(TWIHS0, TWIHS_IER_TXCOMP);
            }
        }
    }

    /* 4. Fin físico de la Transferencia (TXCOMP) */
    if (status & TWIHS_SR_TXCOMP) {
        TWI_DisableIt(TWIHS0, TWIHS_IER_TXCOMP | TWIHS_IER_NACK);
        
        twiCtx.state = TWI_STATE_IDLE;
        twiCtx.busy = false;
        
        if (twiCtx.callback != NULL) {
            twiCtx.callback(TWI_SUCCESS);
        }
    }
}