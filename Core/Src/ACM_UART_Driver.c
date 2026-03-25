/*
 * ACM_UART_Driver.c
 *
 *  Created on: 25 de mar. de 2026
 *      Author: pliniobs
 */

#include "ACM_UART_Driver.h"

#include <string.h>

#include "stm32l4xx_hal.h"
#include "usart.h"

#define ACM_UART_BUFFER_SIZE 256

uint8_t ACM_UART_Rx_Buffer[ACM_UART_BUFFER_SIZE];
uint8_t ACM_UART_Rx_Output_Buffer[ACM_UART_BUFFER_SIZE];
uint16_t RxDataLen = 0;
/**
 * @brief  Initializes the ACM UART Driver.
 * @retval None
 */
void ACM_UART_Driver_Init(void) {
  HAL_UARTEx_ReceiveToIdle_DMA(&hlpuart1, ACM_UART_Rx_Buffer,
                               ACM_UART_BUFFER_SIZE);
}

/**
 * @brief  Updates the ACM UART Driver.
 * @retval None
 */
void ACM_UART_Driver_Update(void) {}

void HAL_UARTEx_RxEventCallback(UART_HandleTypeDef *huart, uint16_t Size) {
  if (RxDataLen + Size > ACM_UART_BUFFER_SIZE) RxDataLen = 0;

  if (RxDataLen > 0) {
    memcpy(ACM_UART_Rx_Output_Buffer, &ACM_UART_Rx_Buffer[RxDataLen], Size);
    RxDataLen += Size;
  } else if (RxDataLen == 0) {
    memcpy(ACM_UART_Rx_Output_Buffer, ACM_UART_Rx_Buffer, Size);
    RxDataLen = Size;
  }
  HAL_UARTEx_ReceiveToIdle_DMA(&hlpuart1, ACM_UART_Rx_Buffer,
                               ACM_UART_BUFFER_SIZE);
}
