#ifndef TWI_CTRL_H_
#define TWI_CTRL_H_

#include <stdint.h>
#include <stdbool.h>

/* ----------------------------------------------------------------------------
 *         Definiciones y Tipos
 * ----------------------------------------------------------------------------*/

/** Frecuencia estándar para el bus TWI (400kHz) */
#define TWI_CTRL_DEFAULT_FREQ    400000U

/** 
 * \brief Códigos de estado devueltos al Application Software (ASW)
 */
typedef enum {
    TWI_SUCCESS = 0,
    TWI_ERROR_NACK
} TwiStatus_t;

/**
 * \brief Tipo de Callback para notificar al ASW cuando finaliza una transferencia.
 */
typedef void (*TwiCallback_t)(TwiStatus_t status);

/* ----------------------------------------------------------------------------
 *         Exported functions
 * ----------------------------------------------------------------------------*/

/**
 * \brief Inicializa el periférico TWIHS0 en modo Maestro.
 * Configura los pines PIO, habilita el reloj en el PMC, configura
 * la frecuencia y la interrupción en el NVIC.
 */
void TWI_Ctrl_Init(void);

/**
 * \brief Registra el callback global a ser llamado cuando finaliza 
 * una transferencia de lectura/escritura o cuando ocurre un error.
 * 
 * \param cb Puntero a la función callback.
 */
void TWI_Ctrl_SetCallback(TwiCallback_t cb);

/**
 * \brief Consulta si el bus TWI se encuentra ocupado realizando una transferencia.
 * 
 * \return true si está ocupado, false si está inactivo.
 */
bool TWI_Ctrl_IsBusy(void);

/**
 * \brief Escribe un bloque de datos en un esclavo TWI (No Bloqueante).
 * 
 * \param slaveAddr Direccion de 7 bits del esclavo.
 * \param regAddr   Direccion interna del registro en el esclavo.
 * \param regSize   Tamaño en bytes de la direccion interna (0 a 3).
 * \param buffer    Puntero al arreglo de datos a enviar.
 * \param length    Cantidad de bytes a enviar desde el buffer.
 */
void TWI_Ctrl_Write(
    uint8_t slaveAddr,
    uint32_t regAddr,
    uint8_t regSize,
    const uint8_t *buffer,
    uint32_t length);

/**
 * \brief Lee un bloque de datos desde un esclavo TWI (No Bloqueante).
 * 
 * \param slaveAddr Direccion de 7 bits del esclavo.
 * \param regAddr   Direccion interna del registro en el esclavo.
 * \param regSize   Tamaño en bytes de la direccion interna (0 a 3).
 * \param buffer    Puntero al arreglo donde se guardaran los datos leidos.
 * \param length    Cantidad de bytes a leer.
 */
void TWI_Ctrl_Read(
    uint8_t slaveAddr,
    uint32_t regAddr,
    uint8_t regSize,
    uint8_t *buffer,
    uint32_t length);

#endif /* TWI_CTRL_H_ */