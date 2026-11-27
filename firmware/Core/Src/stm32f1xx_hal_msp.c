#include "main.h"

void HAL_MspInit(void)
{
  __HAL_RCC_AFIO_CLK_ENABLE();
  __HAL_RCC_PWR_CLK_ENABLE();
  __HAL_AFIO_REMAP_SWJ_NOJTAG();
}

void HAL_ADC_MspInit(ADC_HandleTypeDef *hadc)
{
  if (hadc->Instance != ADC1) return;

  __HAL_RCC_ADC1_CLK_ENABLE();
  __HAL_RCC_GPIOA_CLK_ENABLE();
  GPIO_InitTypeDef pin = {.Pin = GPIO_PIN_0, .Mode = GPIO_MODE_ANALOG};
  HAL_GPIO_Init(GPIOA, &pin);
}

void HAL_UART_MspInit(UART_HandleTypeDef *huart)
{
  if (huart->Instance != USART1) return;

  __HAL_RCC_USART1_CLK_ENABLE();
  __HAL_RCC_GPIOA_CLK_ENABLE();
  GPIO_InitTypeDef pin = {
    .Pin = GPIO_PIN_9,
    .Mode = GPIO_MODE_AF_PP,
    .Speed = GPIO_SPEED_FREQ_HIGH,
  };
  HAL_GPIO_Init(GPIOA, &pin);

  pin.Pin = GPIO_PIN_10;
  pin.Mode = GPIO_MODE_INPUT;
  HAL_GPIO_Init(GPIOA, &pin);
}
