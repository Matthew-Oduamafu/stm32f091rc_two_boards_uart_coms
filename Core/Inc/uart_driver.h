/**
 * @file uart_driver.h
 * @brief Professional UART driver for STM32 using HAL and interrupts
 * @author Matthew Oduamafu
 * @date 2025
 * 
 * Features:
 * - Interrupt-driven TX/RX
 * - Circular buffers for efficient data handling
 * - Thread-safe operations
 * - Error handling and recovery
 * - Multiple UART instance support
 */

#ifndef UART_DRIVER_H
#define UART_DRIVER_H

#include "main.h"
#include <stdint.h>
#include <stdbool.h>

/*============================================================================
 * Configuration Parameters
 *===========================================================================*/
#define UART_RX_BUFFER_SIZE     256U
#define UART_TX_BUFFER_SIZE     256U
#define UART_MAX_INSTANCES      3U

/*============================================================================
 * Error Codes
 *===========================================================================*/
typedef enum {
    UART_OK = 0,
    UART_ERROR_INVALID_PARAM,
    UART_ERROR_BUFFER_FULL,
    UART_ERROR_BUFFER_EMPTY,
    UART_ERROR_TIMEOUT,
    UART_ERROR_NOT_INITIALIZED,
    UART_ERROR_HAL_ERROR
} UART_Status_t;

/*============================================================================
 * Circular Buffer Structure
 *===========================================================================*/
typedef struct {
    uint8_t buffer[UART_RX_BUFFER_SIZE];
    volatile uint16_t head;
    volatile uint16_t tail;
    volatile uint16_t count;
} UART_RxBuffer_t;

typedef struct {
    uint8_t buffer[UART_TX_BUFFER_SIZE];
    volatile uint16_t head;
    volatile uint16_t tail;
    volatile uint16_t count;
} UART_TxBuffer_t;

/*============================================================================
 * UART Driver Handle Structure
 *===========================================================================*/
typedef struct {
    UART_HandleTypeDef *huart;
    UART_RxBuffer_t rxBuffer;
    UART_TxBuffer_t txBuffer;
    volatile bool isInitialized;
    volatile bool isTxBusy;
    uint8_t rxTempByte;
    volatile uint32_t rxErrorCount;
    volatile uint32_t txErrorCount;
} UART_Driver_t;

/*============================================================================
 * Public Function Prototypes
 *===========================================================================*/

/**
 * @brief Initialize the UART driver
 * @param driver Pointer to UART driver structure
 * @param huart Pointer to HAL UART handle
 * @return UART_Status_t Status code
 */
UART_Status_t UART_Driver_Init(UART_Driver_t *driver, UART_HandleTypeDef *huart);

/**
 * @brief Deinitialize the UART driver
 * @param driver Pointer to UART driver structure
 * @return UART_Status_t Status code
 */
UART_Status_t UART_Driver_DeInit(UART_Driver_t *driver);

/**
 * @brief Send data via UART (non-blocking)
 * @param driver Pointer to UART driver structure
 * @param data Pointer to data buffer
 * @param length Number of bytes to send
 * @return UART_Status_t Status code
 */
UART_Status_t UART_Driver_Transmit(UART_Driver_t *driver, const uint8_t *data, uint16_t length);

/**
 * @brief Send a string via UART
 * @param driver Pointer to UART driver structure
 * @param str Null-terminated string
 * @return UART_Status_t Status code
 */
UART_Status_t UART_Driver_TransmitString(UART_Driver_t *driver, const char *str);

/**
 * @brief Receive data from UART (non-blocking)
 * @param driver Pointer to UART driver structure
 * @param data Pointer to receive buffer
 * @param length Maximum number of bytes to receive
 * @param bytesRead Pointer to store actual bytes read
 * @return UART_Status_t Status code
 */
UART_Status_t UART_Driver_Receive(UART_Driver_t *driver, uint8_t *data, uint16_t length, uint16_t *bytesRead);

/**
 * @brief Read a single byte from RX buffer
 * @param driver Pointer to UART driver structure
 * @param data Pointer to store received byte
 * @return UART_Status_t Status code
 */
UART_Status_t UART_Driver_ReadByte(UART_Driver_t *driver, uint8_t *data);

/**
 * @brief Check number of bytes available in RX buffer
 * @param driver Pointer to UART driver structure
 * @return Number of bytes available
 */
uint16_t UART_Driver_Available(UART_Driver_t *driver);

/**
 * @brief Check if TX buffer is empty
 * @param driver Pointer to UART driver structure
 * @return true if empty, false otherwise
 */
bool UART_Driver_IsTxComplete(UART_Driver_t *driver);

/**
 * @brief Flush RX buffer
 * @param driver Pointer to UART driver structure
 * @return UART_Status_t Status code
 */
UART_Status_t UART_Driver_FlushRx(UART_Driver_t *driver);

/**
 * @brief Flush TX buffer
 * @param driver Pointer to UART driver structure
 * @return UART_Status_t Status code
 */
UART_Status_t UART_Driver_FlushTx(UART_Driver_t *driver);

/**
 * @brief Get RX error count
 * @param driver Pointer to UART driver structure
 * @return Error count
 */
uint32_t UART_Driver_GetRxErrorCount(UART_Driver_t *driver);

/**
 * @brief Get TX error count
 * @param driver Pointer to UART driver structure
 * @return Error count
 */
uint32_t UART_Driver_GetTxErrorCount(UART_Driver_t *driver);

/**
 * @brief IRQ handler - call from HAL RX complete callback
 * @param driver Pointer to UART driver structure
 */
void UART_Driver_RxCpltCallback(UART_Driver_t *driver);

/**
 * @brief IRQ handler - call from HAL TX complete callback
 * @param driver Pointer to UART driver structure
 */
void UART_Driver_TxCpltCallback(UART_Driver_t *driver);

/**
 * @brief IRQ handler - call from HAL error callback
 * @param driver Pointer to UART driver structure
 */
void UART_Driver_ErrorCallback(UART_Driver_t *driver);

#endif /* UART_DRIVER_H */