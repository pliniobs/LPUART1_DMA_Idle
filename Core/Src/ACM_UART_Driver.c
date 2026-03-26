/*
 * ACM_UART_Driver.c
 *
 *  Created on: 25 de mar. de 2026
 *      Author: pliniobs
 */

#include "ACM_UART_Driver.h"

#include <string.h>

#include "FreeRTOS.h"
#include "queue.h"
#include "stm32l4xx_hal.h"
#include "stm32l4xx_hal_uart.h"
#include "task.h"
#include "timers.h"

uint8_t ACM_UART_Rx_Buffer[ACM_UART_BUFFER_SIZE];
uint8_t ACM_UART_Rx_Output_Buffer[ACM_UART_BUFFER_SIZE];
uint16_t RxDataLen = 0;

UART_HandleTypeDef hlpuart1;
DMA_HandleTypeDef hdma_lpuart1_rx;

static QueueHandle_t acm_task_input_q = NULL;

void ACM_UART_Port_Init(void);

static void ACM_UART_Task(void *pvParameters);

/**
 * @brief  Initializes the ACM UART Driver.
 * @retval None
 */
void ACM_UART_Driver_Init(void) {
  HAL_UARTEx_ReceiveToIdle_DMA(&hlpuart1, ACM_UART_Rx_Buffer, ACM_UART_BUFFER_SIZE);
  xTaskCreate(ACM_UART_Task, "ACM UART Task", configMINIMAL_STACK_SIZE + 10, NULL, configMAX_PRIORITIES - 1, NULL);
  acm_task_input_q = xQueueCreate(1, sizeof(ACM_UART_Input_Message_t));
}

static void ACM_UART_Task(void *pvParameters) {
  ACM_UART_Input_Message_t ACM_Rx_Message;
  for (;;) {
    if (xQueueReceive(acm_task_input_q, &ACM_Rx_Message, portMAX_DELAY) == pdPASS) {
      if (ACM_Rx_Message.Command == ACM_UART_INCOMMING_DATA) {
        vTaskDelay(pdMS_TO_TICKS(300));    // Wait for 300 milliseconds to the end of message
        HAL_UART_AbortReceive(&hlpuart1);  // Stop the DMA reception to process the data

        if (RxDataLen > 0) {
          ACM_UART_Rx_Buffer[RxDataLen] = '\0';  // Null-terminate the received data
          if (ACM_UART_Rx_Buffer[RxDataLen - 1] == '\n' || ACM_UART_Rx_Buffer[RxDataLen - 1] == '\r') {
            ACM_UART_Rx_Buffer[RxDataLen - 1] = '\0';  // Remove the newline character
            RxDataLen--;                               // Adjust the data length after removing the newline
          }

          if (ACM_UART_Rx_Buffer[RxDataLen - 1] == '\n' || ACM_UART_Rx_Buffer[RxDataLen - 1] == '\r') {
            ACM_UART_Rx_Buffer[RxDataLen - 1] = '\0';  // Remove the newline character
            RxDataLen--;                               // Adjust the data length after removing the newline
          }
        }

        if (RxDataLen > 0) {
          HAL_UART_Transmit(&hlpuart1, ACM_UART_Rx_Buffer, RxDataLen, 10);
        }
        HAL_UARTEx_ReceiveToIdle_DMA(&hlpuart1, ACM_UART_Rx_Buffer, ACM_UART_BUFFER_SIZE);
        RxDataLen = 0;  // Reset the data length after processing
      }
    }
  }
}
/**
 * @brief  Updates the ACM UART Driver.
 * @retval None
 */
void ACM_UART_Driver_Update(void) {}

ACM_UART_Input_Message_t ACM_Interrupt_Message;
void HAL_UARTEx_RxEventCallback(UART_HandleTypeDef *huart, uint16_t Size) {
  BaseType_t xHigherPriorityTaskWoken;

  if (RxDataLen + Size > ACM_UART_BUFFER_SIZE) RxDataLen = 0;

  if (RxDataLen > 0) {
    memcpy(ACM_UART_Rx_Output_Buffer + RxDataLen, ACM_UART_Rx_Buffer, Size);
    RxDataLen += Size;
  } else if (RxDataLen == 0) {
    memcpy(ACM_UART_Rx_Output_Buffer, ACM_UART_Rx_Buffer, Size);
    RxDataLen = Size;
  }
  HAL_UARTEx_ReceiveToIdle_DMA(&hlpuart1, ACM_UART_Rx_Buffer, ACM_UART_BUFFER_SIZE);

  ACM_Interrupt_Message.Command = ACM_UART_INCOMMING_DATA;  // Notify the task that new data has arrived
  xQueueSendFromISR(acm_task_input_q, &ACM_Interrupt_Message, &xHigherPriorityTaskWoken);
  //  /* Now the buffer is empty we can switch context if necessary. */
  //  if (xHigherPriorityTaskWoken) {
  //    /* Actual macro used here is port specific. */
  //    portYIELD_FROM_ISR();
  //  }
}

void ACM_UART_Port_Init(void) {
  GPIO_InitTypeDef GPIO_InitStruct = {0};
  RCC_PeriphCLKInitTypeDef PeriphClkInit = {0};

  PeriphClkInit.PeriphClockSelection = RCC_PERIPHCLK_LPUART1;
  PeriphClkInit.Lpuart1ClockSelection = RCC_LPUART1CLKSOURCE_PCLK1;
  if (HAL_RCCEx_PeriphCLKConfig(&PeriphClkInit) != HAL_OK) {
  }

  /* LPUART1 clock enable */
  __HAL_RCC_LPUART1_CLK_ENABLE();

  __HAL_RCC_GPIOG_CLK_ENABLE();
  HAL_PWREx_EnableVddIO2();
  /**LPUART1 GPIO Configuration
  PG7     ------> LPUART1_TX
  PG8     ------> LPUART1_RX
  */
  GPIO_InitStruct.Pin = GPIO_PIN_7 | GPIO_PIN_8;
  GPIO_InitStruct.Mode = GPIO_MODE_AF_PP;
  GPIO_InitStruct.Pull = GPIO_NOPULL;
  GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_VERY_HIGH;
  GPIO_InitStruct.Alternate = GPIO_AF8_LPUART1;
  HAL_GPIO_Init(GPIOG, &GPIO_InitStruct);

  /* LPUART1 DMA Init */
  /* LPUART1_RX Init */
  hdma_lpuart1_rx.Instance = DMA1_Channel1;
  hdma_lpuart1_rx.Init.Request = DMA_REQUEST_LPUART1_RX;
  hdma_lpuart1_rx.Init.Direction = DMA_PERIPH_TO_MEMORY;
  hdma_lpuart1_rx.Init.PeriphInc = DMA_PINC_DISABLE;
  hdma_lpuart1_rx.Init.MemInc = DMA_MINC_ENABLE;
  hdma_lpuart1_rx.Init.PeriphDataAlignment = DMA_PDATAALIGN_BYTE;
  hdma_lpuart1_rx.Init.MemDataAlignment = DMA_MDATAALIGN_BYTE;
  hdma_lpuart1_rx.Init.Mode = DMA_NORMAL;
  hdma_lpuart1_rx.Init.Priority = DMA_PRIORITY_LOW;
  if (HAL_DMA_Init(&hdma_lpuart1_rx) != HAL_OK) {
    while (1) {
    }
  }

  __HAL_LINKDMA(&hlpuart1, hdmarx, hdma_lpuart1_rx);

  hlpuart1.Instance = LPUART1;
  hlpuart1.Init.BaudRate = 115200;
  hlpuart1.Init.WordLength = UART_WORDLENGTH_8B;
  hlpuart1.Init.StopBits = UART_STOPBITS_1;
  hlpuart1.Init.Parity = UART_PARITY_NONE;
  hlpuart1.Init.Mode = UART_MODE_TX_RX;
  hlpuart1.Init.HwFlowCtl = UART_HWCONTROL_NONE;
  hlpuart1.Init.OneBitSampling = UART_ONE_BIT_SAMPLE_DISABLE;
  hlpuart1.Init.ClockPrescaler = UART_PRESCALER_DIV1;
  hlpuart1.AdvancedInit.AdvFeatureInit = UART_ADVFEATURE_NO_INIT;
  hlpuart1.FifoMode = UART_FIFOMODE_DISABLE;
  if (HAL_UART_Init(&hlpuart1) != HAL_OK) {
    while (1);
  }
  if (HAL_UARTEx_SetTxFifoThreshold(&hlpuart1, UART_TXFIFO_THRESHOLD_1_8) != HAL_OK) {
    while (1);
  }
  if (HAL_UARTEx_SetRxFifoThreshold(&hlpuart1, UART_RXFIFO_THRESHOLD_1_8) != HAL_OK) {
    while (1);
  }
  if (HAL_UARTEx_DisableFifoMode(&hlpuart1) != HAL_OK) {
    while (1);
  }

  /* LPUART1 interrupt Init */
  HAL_NVIC_SetPriority(LPUART1_IRQn, 5, 0);
  HAL_NVIC_EnableIRQ(LPUART1_IRQn);
}
