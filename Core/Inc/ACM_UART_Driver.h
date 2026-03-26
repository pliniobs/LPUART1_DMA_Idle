/*
 * ACM_UART_Driver.h
 *
 *  Created on: 25 de mar. de 2026
 *      Author: pliniobs
 */

#ifndef LPUART1_DMA_IDLE_CORE_INC_ACM_UART_DRIVER_H_
#define LPUART1_DMA_IDLE_CORE_INC_ACM_UART_DRIVER_H_

#include <stdint.h>

#include "stm32l4xx_hal.h"

#define ACM_UART_BUFFER_SIZE 256  // Adjust the buffer size as needed

typedef enum {
  ACM_UART_INCOMMING_DATA = 0x0000,
  ACM_UART_TRANSMIT_DATA = 0x0001,
} ACM_UART_Cmd_t;

typedef struct {
  uint8_t data[ACM_UART_BUFFER_SIZE];
  ACM_UART_Cmd_t Command;
} ACM_UART_Input_Message_t;

/**
 * @brief  Initializes the ACM UART Driver.
 * @retval None
 */
void ACM_UART_Driver_Init(void);

/**
 * @brief  Updates the ACM UART Driver.
 * @retval None
 */
void ACM_UART_Driver_Update(void);

#endif /* LPUART1_DMA_IDLE_CORE_INC_ACM_UART_DRIVER_H_ */
