/**
 * @file uart_driver.c
 * @brief Implementation of UART driver for STM32
 */

#include "../Inc/uart_driver.h"
#include <string.h>

/*============================================================================
 * Private Function Prototypes
 *===========================================================================*/
static UART_Status_t RxBuffer_Put(UART_RxBuffer_t *buf, uint8_t data);
static UART_Status_t RxBuffer_Get(UART_RxBuffer_t *buf, uint8_t *data);
static uint16_t RxBuffer_Available(UART_RxBuffer_t *buf);
static void RxBuffer_Flush(UART_RxBuffer_t *buf);

static UART_Status_t TxBuffer_Put(UART_TxBuffer_t *buf, uint8_t data);
static UART_Status_t TxBuffer_Get(UART_TxBuffer_t *buf, uint8_t *data);
static uint16_t TxBuffer_Available(UART_TxBuffer_t *buf);
static void TxBuffer_Flush(UART_TxBuffer_t *buf);

static void StartTransmission(UART_Driver_t *driver);

/*============================================================================
 * Public Function Implementations
 *===========================================================================*/

/**
 * @brief Initialize the UART driver
 */
UART_Status_t UART_Driver_Init(UART_Driver_t *driver, UART_HandleTypeDef *huart)
{
    if (driver == NULL || huart == NULL) {
        return UART_ERROR_INVALID_PARAM;
    }

    // Initialize driver structure
    memset(driver, 0, sizeof(UART_Driver_t));
    driver->huart = huart;
    driver->isInitialized = true;
    driver->isTxBusy = false;

    // Initialize buffers
    RxBuffer_Flush(&driver->rxBuffer);
    TxBuffer_Flush(&driver->txBuffer);

    // Start receiving first byte
    HAL_StatusTypeDef halStatus = HAL_UART_Receive_IT(driver->huart, &driver->rxTempByte, 1U);

    if (halStatus != HAL_OK) {
        driver->isInitialized = false;
        return UART_ERROR_HAL_ERROR;
    }

    return UART_OK;
}

/**
 * @brief Deinitialize the UART driver
 */
UART_Status_t UART_Driver_DeInit(UART_Driver_t *driver)
{
    if (driver == NULL || !driver->isInitialized) {
        return UART_ERROR_INVALID_PARAM;
    }

    // Abort ongoing operations
    HAL_UART_AbortTransmit_IT(driver->huart);
    HAL_UART_AbortReceive_IT(driver->huart);

    // Clear buffers
    RxBuffer_Flush(&driver->rxBuffer);
    TxBuffer_Flush(&driver->txBuffer);

    driver->isInitialized = false;
    driver->isTxBusy = false;

    return UART_OK;
}

/**
 * @brief Send data via UART (non-blocking)
 */
UART_Status_t UART_Driver_Transmit(UART_Driver_t *driver, const uint8_t *data, uint16_t length)
{
    if (driver == NULL || data == NULL || length == 0) {
        return UART_ERROR_INVALID_PARAM;
    }

    if (!driver->isInitialized) {
        return UART_ERROR_NOT_INITIALIZED;
    }

    // Put data into TX buffer
    for (uint16_t i = 0; i < length; i++) {
        UART_Status_t status = TxBuffer_Put(&driver->txBuffer, data[i]);
        if (status != UART_OK) {
            driver->txErrorCount++;
            return status;
        }
    }

    // Start transmission if not already busy
    if (!driver->isTxBusy) {
        StartTransmission(driver);
    }

    return UART_OK;
}

/**
 * @brief Send a string via UART
 */
UART_Status_t UART_Driver_TransmitString(UART_Driver_t *driver, const char *str)
{
    if (str == NULL) {
        return UART_ERROR_INVALID_PARAM;
    }

    uint16_t length = strlen(str);
    return UART_Driver_Transmit(driver, (const uint8_t *)str, length);
}

/**
 * @brief Receive data from UART (non-blocking)
 */
UART_Status_t UART_Driver_Receive(UART_Driver_t *driver, uint8_t *data, uint16_t length, uint16_t *bytesRead)
{
    if (driver == NULL || data == NULL || bytesRead == NULL) {
        return UART_ERROR_INVALID_PARAM;
    }

    if (!driver->isInitialized) {
        return UART_ERROR_NOT_INITIALIZED;
    }

    *bytesRead = 0;

    for (uint16_t i = 0; i < length; i++) {
        UART_Status_t status = RxBuffer_Get(&driver->rxBuffer, &data[i]);
        if (status != UART_OK) {
            break;
        }
        (*bytesRead)++;
    }

    return (*bytesRead > 0) ? UART_OK : UART_ERROR_BUFFER_EMPTY;
}

/**
 * @brief Read a single byte from RX buffer
 */
UART_Status_t UART_Driver_ReadByte(UART_Driver_t *driver, uint8_t *data)
{
    if (driver == NULL || data == NULL) {
        return UART_ERROR_INVALID_PARAM;
    }

    if (!driver->isInitialized) {
        return UART_ERROR_NOT_INITIALIZED;
    }

    return RxBuffer_Get(&driver->rxBuffer, data);
}

/**
 * @brief Check number of bytes available in RX buffer
 */
uint16_t UART_Driver_Available(UART_Driver_t *driver)
{
    if (driver == NULL || !driver->isInitialized) {
        return 0;
    }

    return RxBuffer_Available(&driver->rxBuffer);
}

/**
 * @brief Check if TX buffer is empty
 */
bool UART_Driver_IsTxComplete(UART_Driver_t *driver)
{
    if (driver == NULL || !driver->isInitialized) {
        return true;
    }

    return (!driver->isTxBusy && TxBuffer_Available(&driver->txBuffer) == 0);
}

/**
 * @brief Flush RX buffer
 */
UART_Status_t UART_Driver_FlushRx(UART_Driver_t *driver)
{
    if (driver == NULL || !driver->isInitialized) {
        return UART_ERROR_INVALID_PARAM;
    }

    RxBuffer_Flush(&driver->rxBuffer);
    return UART_OK;
}

/**
 * @brief Flush TX buffer
 */
UART_Status_t UART_Driver_FlushTx(UART_Driver_t *driver)
{
    if (driver == NULL || !driver->isInitialized) {
        return UART_ERROR_INVALID_PARAM;
    }

    TxBuffer_Flush(&driver->txBuffer);
    driver->isTxBusy = false;
    return UART_OK;
}

/**
 * @brief Get RX error count
 */
uint32_t UART_Driver_GetRxErrorCount(UART_Driver_t *driver)
{
    if (driver == NULL) {
        return 0;
    }
    return driver->rxErrorCount;
}

/**
 * @brief Get TX error count
 */
uint32_t UART_Driver_GetTxErrorCount(UART_Driver_t *driver)
{
    if (driver == NULL) {
        return 0;
    }
    return driver->txErrorCount;
}

/**
 * @brief IRQ handler - RX complete callback
 */
void UART_Driver_RxCpltCallback(UART_Driver_t *driver)
{
    if (driver == NULL || !driver->isInitialized) {
        return;
    }

    // Store received byte in circular buffer
    UART_Status_t status = RxBuffer_Put(&driver->rxBuffer, driver->rxTempByte);

    if (status != UART_OK) {
        driver->rxErrorCount++;
    }

    // Continue receiving next byte
    HAL_UART_Receive_IT(driver->huart, &driver->rxTempByte, 1);
}

/**
 * @brief IRQ handler - TX complete callback
 */
void UART_Driver_TxCpltCallback(UART_Driver_t *driver)
{
    if (driver == NULL || !driver->isInitialized) {
        return;
    }

    driver->isTxBusy = false;

    // Continue transmission if more data in buffer
    if (TxBuffer_Available(&driver->txBuffer) > 0) {
        StartTransmission(driver);
    }
}

/**
 * @brief IRQ handler - error callback
 */
void UART_Driver_ErrorCallback(UART_Driver_t *driver)
{
    if (driver == NULL) {
        return;
    }

    // Increment error counters
    uint32_t errorCode = HAL_UART_GetError(driver->huart);

    if (errorCode & HAL_UART_ERROR_PE) driver->rxErrorCount++; // Parity error
    if (errorCode & HAL_UART_ERROR_NE) driver->rxErrorCount++; // Noise error
    if (errorCode & HAL_UART_ERROR_FE) driver->rxErrorCount++; // Frame error
    if (errorCode & HAL_UART_ERROR_ORE) driver->rxErrorCount++; // Overrun error

    // Restart reception
    HAL_UART_Receive_IT(driver->huart, &driver->rxTempByte, 1);
}

/*============================================================================
 * Private Function Implementations - RX Buffer
 *===========================================================================*/

static UART_Status_t RxBuffer_Put(UART_RxBuffer_t *buf, uint8_t data)
{
    if (buf->count >= UART_RX_BUFFER_SIZE) {
        return UART_ERROR_BUFFER_FULL;
    }

    buf->buffer[buf->head] = data;
    buf->head = (buf->head + 1) % UART_RX_BUFFER_SIZE;
    buf->count++;

    return UART_OK;
}

static UART_Status_t RxBuffer_Get(UART_RxBuffer_t *buf, uint8_t *data)
{
    if (buf->count == 0) {
        return UART_ERROR_BUFFER_EMPTY;
    }

    *data = buf->buffer[buf->tail];
    buf->tail = (buf->tail + 1) % UART_RX_BUFFER_SIZE;
    buf->count--;

    return UART_OK;
}

static uint16_t RxBuffer_Available(UART_RxBuffer_t *buf)
{
    return buf->count;
}

static void RxBuffer_Flush(UART_RxBuffer_t *buf)
{
    buf->head = 0;
    buf->tail = 0;
    buf->count = 0;
}

/*============================================================================
 * Private Function Implementations - TX Buffer
 *===========================================================================*/

static UART_Status_t TxBuffer_Put(UART_TxBuffer_t *buf, uint8_t data)
{
    if (buf->count >= UART_TX_BUFFER_SIZE) {
        return UART_ERROR_BUFFER_FULL;
    }

    buf->buffer[buf->head] = data;
    buf->head = (buf->head + 1) % UART_TX_BUFFER_SIZE;
    buf->count++;

    return UART_OK;
}

static UART_Status_t TxBuffer_Get(UART_TxBuffer_t *buf, uint8_t *data)
{
    if (buf->count == 0) {
        return UART_ERROR_BUFFER_EMPTY;
    }

    *data = buf->buffer[buf->tail];
    buf->tail = (buf->tail + 1) % UART_TX_BUFFER_SIZE;
    buf->count--;

    return UART_OK;
}

static uint16_t TxBuffer_Available(UART_TxBuffer_t *buf)
{
    return buf->count;
}

static void TxBuffer_Flush(UART_TxBuffer_t *buf)
{
    buf->head = 0;
    buf->tail = 0;
    buf->count = 0;
}

/*============================================================================
 * Private Helper Functions
 *===========================================================================*/

static void StartTransmission(UART_Driver_t *driver)
{
    uint8_t data;

    if (TxBuffer_Get(&driver->txBuffer, &data) == UART_OK) {
        driver->isTxBusy = true;
        HAL_StatusTypeDef halStatus = HAL_UART_Transmit_IT(driver->huart, &data, 1);

        if (halStatus != HAL_OK) {
            driver->isTxBusy = false;
            driver->txErrorCount++;
        }
    }
}