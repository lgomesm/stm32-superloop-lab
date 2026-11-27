/* USER CODE BEGIN Header */
/**
  ******************************************************************************
  * @file           : main.c
  * @brief          : Main program body
  ******************************************************************************
  * @attention
  *
  * Copyright (c) 2026 STMicroelectronics.
  * All rights reserved.
  *
  * This software is licensed under terms that can be found in the LICENSE file
  * in the root directory of this software component.
  * If no LICENSE file comes with this software, it is provided AS-IS.
  *
  ******************************************************************************
  */
/* USER CODE END Header */
/* Includes ------------------------------------------------------------------*/
#include "main.h"

/* Private includes ----------------------------------------------------------*/
/* USER CODE BEGIN Includes */

/* USER CODE END Includes */

/* Private typedef -----------------------------------------------------------*/
/* USER CODE BEGIN PTD */

/* USER CODE END PTD */

/* Private define ------------------------------------------------------------*/
/* USER CODE BEGIN PD */

/* USER CODE END PD */

/* Private macro -------------------------------------------------------------*/
/* USER CODE BEGIN PM */

/* USER CODE END PM */

/* Private variables ---------------------------------------------------------*/
ADC_HandleTypeDef hadc1;

UART_HandleTypeDef huart1;

/* USER CODE BEGIN PV */
/* Estas variaveis sao compartilhadas entre interrupcoes e o superloop. */
volatile uint8_t tx_limpa_crono = 0;
static volatile uint16_t crono_decimos = 0; /* 0 a 5999: 0.00.0 a 9.59.9 */
static volatile uint16_t adc_bruto = 0;
static volatile uint8_t adc_valido = 0, requisita_adc = 0, sistema_pronto = 0;
static volatile uint8_t alarme_recebido = 0, uart_erro = 0;
uint8_t BufOUT[4] = {'-', '0', '0', '-'};
uint8_t BufIN[4];
size_t sizeBuffs = sizeof(BufOUT);
static int8_t DspHex[4];
/* ATENCAO: confirmar ordem de D1..D4 no shield; nivel baixo acende. */
static const uint16_t pinos_led[4] = {GPIO_PIN_12, GPIO_PIN_13, GPIO_PIN_14, GPIO_PIN_15};
#define PINO_BUZZER GPIO_PIN_5 /* confirmar na montagem; nivel baixo ativa */
#define PERIODO_VARREDURA_MS 2U
#define DEBOUNCE_MS 20U
/* USER CODE END PV */

/* Private function prototypes -----------------------------------------------*/
void SystemClock_Config(void);
static void MX_GPIO_Init(void);
static void MX_ADC1_Init(void);
static void MX_USART1_UART_Init(void);
static void MX_NVIC_Init(void);
/* USER CODE BEGIN PFP */
static uint8_t botao_filtrado(uint16_t pino, uint32_t agora, uint8_t indice);
static void escrever_leds(uint8_t mascara);
/* USER CODE END PFP */

/* Private user code ---------------------------------------------------------*/
/* USER CODE BEGIN 0 */
/* Debounce simetrico, sem interromper as demais tarefas. */
static uint8_t botao_filtrado(uint16_t pino, uint32_t agora, uint8_t indice)
{
  static uint8_t amostra[2] = {0, 0}, estavel[2] = {0, 0};
  static uint32_t mudou_em[2] = {0, 0};
  uint8_t atual = (HAL_GPIO_ReadPin(GPIOA, pino) == GPIO_PIN_RESET);
  if (atual != amostra[indice]) { amostra[indice] = atual; mudou_em[indice] = agora; }
  if ((uint32_t)(agora - mudou_em[indice]) >= DEBOUNCE_MS) estavel[indice] = atual;
  return estavel[indice];
}
static void escrever_leds(uint8_t mascara)
{
  for (uint8_t i = 0; i < 4; ++i)
    HAL_GPIO_WritePin(GPIOB, pinos_led[i], (mascara & (1U << i)) ? GPIO_PIN_RESET : GPIO_PIN_SET);
}
/* USER CODE END 0 */

/**
  * @brief  The application entry point.
  * @retval int
  */
int main(void)
{

  /* USER CODE BEGIN 1 */

  /* USER CODE END 1 */

  /* MCU Configuration--------------------------------------------------------*/

  /* Reset of all peripherals, Initializes the Flash interface and the Systick. */
  HAL_Init();

  /* USER CODE BEGIN Init */

  /* USER CODE END Init */

  /* Configure the system clock */
  SystemClock_Config();

  /* USER CODE BEGIN SysInit */

  /* USER CODE END SysInit */

  /* Initialize all configured peripherals */
  MX_GPIO_Init();
  MX_ADC1_Init();
  MX_USART1_UART_Init();

  /* Initialize interrupts */
  MX_NVIC_Init();
  /* USER CODE BEGIN 2 */
  uint32_t t_varre = HAL_GetTick(), inicio_modo = t_varre;
  uint8_t modo_anterior = 255, ultima_msg_enviada = 2;
  reset_pinos_emula_SPI();
  /* O codigo gerado deve habilitar a UART; repetir aqui garante a IRQ. */
  HAL_NVIC_SetPriority(USART1_IRQn, 0, 0);
  HAL_NVIC_EnableIRQ(USART1_IRQn);
  if (HAL_ADCEx_Calibration_Start(&hadc1) != HAL_OK) Error_Handler();
  if (HAL_UART_Receive_IT(&huart1, BufIN, sizeof BufIN) != HAL_OK) Error_Handler();
  sistema_pronto = 1;
/* USER CODE END 2 */

  /* Infinite loop */
  /* USER CODE BEGIN WHILE */
  while (1)
  {
    /* USER CODE END WHILE */
    /* USER CODE BEGIN 3 */
    uint32_t agora = HAL_GetTick();
    uint8_t a1 = botao_filtrado(GPIO_PIN_1, agora, 0);
    uint8_t a2 = botao_filtrado(GPIO_PIN_2, agora, 1);
    uint16_t leitura = adc_bruto; /* acesso atomico de 16 bits alinhados */
    uint16_t crono = crono_decimos;
    uint8_t desejado = adc_valido && ((uint32_t)leitura * 3300U > 2500U * 4095U);

    if (requisita_adc) {
      requisita_adc = 0;
      if (HAL_ADC_Start_IT(&hadc1) != HAL_OK) requisita_adc = 1;
    }
    /* Nao alterar BufOUT durante TX por interrupcao. Reenviar se a condicao mudou. */
    if (ultima_msg_enviada != desejado && huart1.gState == HAL_UART_STATE_READY) {
      if (desejado) { STR_BUFF(SNDERR); } else { STR_BUFF(SNDOK); }
      if (HAL_UART_Transmit_IT(&huart1, BufOUT, sizeof BufOUT) == HAL_OK)
        ultima_msg_enviada = desejado;
    }
    if (uart_erro) {
      uart_erro = 0;
      /* HAL encerra RX em caso de erro; escutar novamente. */
      if (HAL_UART_Receive_IT(&huart1, BufIN, sizeof BufIN) != HAL_OK) uart_erro = 1;
    }

    /* Prioridades: mensagem de alarme recebida > A1 > A2 > repouso. */
    uint8_t modo = alarme_recebido ? 3U : (a1 ? 1U : (a2 ? 2U : 0U));
    if (modo != modo_anterior) { modo_anterior = modo; inicio_modo = agora; }
    uint32_t fase = agora - inicio_modo;
    uint8_t pontos = 0, leds = 0;
    if (modo == 3U) {
      DspHex[3] = 0x0E; DspHex[2] = 'r'; DspHex[1] = 'r'; DspHex[0] = 'o';
      if ((fase / 150U) % 2U == 0U) leds = 0x0F;
      HAL_GPIO_WritePin(GPIOB, PINO_BUZZER, ((fase / 300U) % 2U == 0U) ? GPIO_PIN_RESET : GPIO_PIN_SET);
    } else {
      HAL_GPIO_WritePin(GPIOB, PINO_BUZZER, GPIO_PIN_SET);
      if (modo == 1U) {
        DspHex[3] = crono / 600U; DspHex[2] = (crono / 100U) % 6U;
        DspHex[1] = (crono / 10U) % 10U; DspHex[0] = crono % 10U;
        pontos = 0x0AU;
        if ((fase / 150U) % 2U == 0U) leds = 1U;
      } else if (modo == 2U) {
        uint16_t mv = ((uint32_t)leitura * 3300U) / 4095U;
        DspHex[3] = mv / 1000U; DspHex[2] = (mv / 100U) % 10U;
        DspHex[1] = (mv / 10U) % 10U; DspHex[0] = mv % 10U;
        pontos = 0x08U;
        if ((fase / 150U) % 2U == 0U) leds = 2U;
      } else {
        uint8_t ligado = ((fase / 500U) % 2U == 0U);
        for (uint8_t i = 0; i < 4; ++i) DspHex[i] = ligado ? 8 : DIG_APAGADO;
        pontos = ligado ? 0x0FU : 0U;
        /* Cada LED fica 150 ms ligado e 150 ms apagado antes do proximo. */
        if ((fase / 150U) % 2U == 0U) leds = 1U << ((fase / 300U) % 4U);
      }
    }
    escrever_leds(leds);
    if ((uint32_t)(agora - t_varre) >= PERIODO_VARREDURA_MS) {
      t_varre = agora;
      mostrar_no_display(DspHex, pontos);
    }
  }
  /* USER CODE END 3 */
}

/**
  * @brief System Clock Configuration
  * @retval None
  */
void SystemClock_Config(void)
{
  RCC_OscInitTypeDef RCC_OscInitStruct = {0};
  RCC_ClkInitTypeDef RCC_ClkInitStruct = {0};
  RCC_PeriphCLKInitTypeDef PeriphClkInit = {0};

  /** Initializes the RCC Oscillators according to the specified parameters
  * in the RCC_OscInitTypeDef structure.
  */
  RCC_OscInitStruct.OscillatorType = RCC_OSCILLATORTYPE_HSE;
  RCC_OscInitStruct.HSEState = RCC_HSE_ON;
  RCC_OscInitStruct.HSEPredivValue = RCC_HSE_PREDIV_DIV1;
  RCC_OscInitStruct.HSIState = RCC_HSI_ON;
  RCC_OscInitStruct.PLL.PLLState = RCC_PLL_ON;
  RCC_OscInitStruct.PLL.PLLSource = RCC_PLLSOURCE_HSE;
  RCC_OscInitStruct.PLL.PLLMUL = RCC_PLL_MUL9;
  if (HAL_RCC_OscConfig(&RCC_OscInitStruct) != HAL_OK)
  {
    Error_Handler();
  }

  /** Initializes the CPU, AHB and APB buses clocks
  */
  RCC_ClkInitStruct.ClockType = RCC_CLOCKTYPE_HCLK|RCC_CLOCKTYPE_SYSCLK
                              |RCC_CLOCKTYPE_PCLK1|RCC_CLOCKTYPE_PCLK2;
  RCC_ClkInitStruct.SYSCLKSource = RCC_SYSCLKSOURCE_PLLCLK;
  RCC_ClkInitStruct.AHBCLKDivider = RCC_SYSCLK_DIV1;
  RCC_ClkInitStruct.APB1CLKDivider = RCC_HCLK_DIV2;
  RCC_ClkInitStruct.APB2CLKDivider = RCC_HCLK_DIV1;

  if (HAL_RCC_ClockConfig(&RCC_ClkInitStruct, FLASH_LATENCY_2) != HAL_OK)
  {
    Error_Handler();
  }
  PeriphClkInit.PeriphClockSelection = RCC_PERIPHCLK_ADC;
  PeriphClkInit.AdcClockSelection = RCC_ADCPCLK2_DIV6;
  if (HAL_RCCEx_PeriphCLKConfig(&PeriphClkInit) != HAL_OK)
  {
    Error_Handler();
  }
}

/**
  * @brief NVIC Configuration.
  * @retval None
  */
static void MX_NVIC_Init(void)
{
  /* ADC1_2_IRQn interrupt configuration */
  HAL_NVIC_SetPriority(ADC1_2_IRQn, 0, 0);
  HAL_NVIC_EnableIRQ(ADC1_2_IRQn);
  /* EXTI3_IRQn interrupt configuration */
  HAL_NVIC_SetPriority(EXTI3_IRQn, 0, 0);
  HAL_NVIC_EnableIRQ(EXTI3_IRQn);
}

/**
  * @brief ADC1 Initialization Function
  * @param None
  * @retval None
  */
static void MX_ADC1_Init(void)
{

  /* USER CODE BEGIN ADC1_Init 0 */

  /* USER CODE END ADC1_Init 0 */

  ADC_ChannelConfTypeDef sConfig = {0};

  /* USER CODE BEGIN ADC1_Init 1 */

  /* USER CODE END ADC1_Init 1 */

  /** Common config
  */
  hadc1.Instance = ADC1;
  hadc1.Init.ScanConvMode = ADC_SCAN_DISABLE;
  hadc1.Init.ContinuousConvMode = DISABLE;
  hadc1.Init.DiscontinuousConvMode = DISABLE;
  hadc1.Init.ExternalTrigConv = ADC_SOFTWARE_START;
  hadc1.Init.DataAlign = ADC_DATAALIGN_RIGHT;
  hadc1.Init.NbrOfConversion = 1;
  if (HAL_ADC_Init(&hadc1) != HAL_OK)
  {
    Error_Handler();
  }

  /** Configure Regular Channel
  */
  sConfig.Channel = ADC_CHANNEL_0;
  sConfig.Rank = ADC_REGULAR_RANK_1;
  sConfig.SamplingTime = ADC_SAMPLETIME_1CYCLE_5;
  if (HAL_ADC_ConfigChannel(&hadc1, &sConfig) != HAL_OK)
  {
    Error_Handler();
  }
  /* USER CODE BEGIN ADC1_Init 2 */

  /* USER CODE END ADC1_Init 2 */

}

/**
  * @brief USART1 Initialization Function
  * @param None
  * @retval None
  */
static void MX_USART1_UART_Init(void)
{

  /* USER CODE BEGIN USART1_Init 0 */

  /* USER CODE END USART1_Init 0 */

  /* USER CODE BEGIN USART1_Init 1 */

  /* USER CODE END USART1_Init 1 */
  huart1.Instance = USART1;
  huart1.Init.BaudRate = 115200;
  huart1.Init.WordLength = UART_WORDLENGTH_8B;
  huart1.Init.StopBits = UART_STOPBITS_1;
  huart1.Init.Parity = UART_PARITY_NONE;
  huart1.Init.Mode = UART_MODE_TX_RX;
  huart1.Init.HwFlowCtl = UART_HWCONTROL_NONE;
  huart1.Init.OverSampling = UART_OVERSAMPLING_16;
  if (HAL_UART_Init(&huart1) != HAL_OK)
  {
    Error_Handler();
  }
  /* USER CODE BEGIN USART1_Init 2 */

  /* USER CODE END USART1_Init 2 */

}

/**
  * @brief GPIO Initialization Function
  * @param None
  * @retval None
  */
static void MX_GPIO_Init(void)
{
  GPIO_InitTypeDef GPIO_InitStruct = {0};
  /* USER CODE BEGIN MX_GPIO_Init_1 */

  /* USER CODE END MX_GPIO_Init_1 */

  /* GPIO Ports Clock Enable */
  __HAL_RCC_GPIOD_CLK_ENABLE();
  __HAL_RCC_GPIOA_CLK_ENABLE();
  __HAL_RCC_GPIOB_CLK_ENABLE();

  /*Configure GPIO pin Output Level */
  HAL_GPIO_WritePin(GPIOB, GPIO_PIN_10|GPIO_PIN_12|GPIO_PIN_13|GPIO_PIN_14
                          |GPIO_PIN_15|GPIO_PIN_5|GPIO_PIN_6|GPIO_PIN_9, GPIO_PIN_SET);

  /*Configure GPIO pins : PA1 PA2 */
  GPIO_InitStruct.Pin = GPIO_PIN_1|GPIO_PIN_2;
  GPIO_InitStruct.Mode = GPIO_MODE_INPUT;
  GPIO_InitStruct.Pull = GPIO_NOPULL;
  HAL_GPIO_Init(GPIOA, &GPIO_InitStruct);

  /*Configure GPIO pin : PA3 */
  GPIO_InitStruct.Pin = GPIO_PIN_3;
  GPIO_InitStruct.Mode = GPIO_MODE_IT_FALLING;
  GPIO_InitStruct.Pull = GPIO_NOPULL;
  HAL_GPIO_Init(GPIOA, &GPIO_InitStruct);

  /*Configure GPIO pins : PB10 PB12 PB13 PB14
                           PB15 PB5 PB6 PB9 */
  GPIO_InitStruct.Pin = GPIO_PIN_10|GPIO_PIN_12|GPIO_PIN_13|GPIO_PIN_14
                          |GPIO_PIN_15|GPIO_PIN_5|GPIO_PIN_6|GPIO_PIN_9;
  GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
  GPIO_InitStruct.Pull = GPIO_NOPULL;
  GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
  HAL_GPIO_Init(GPIOB, &GPIO_InitStruct);

  /* USER CODE BEGIN MX_GPIO_Init_2 */

  /* USER CODE END MX_GPIO_Init_2 */
}

/* USER CODE BEGIN 4 */
void HAL_ADC_ConvCpltCallback(ADC_HandleTypeDef *hadc)
{
  if (hadc->Instance == ADC1) {
    adc_bruto = (uint16_t)HAL_ADC_GetValue(hadc);
    adc_valido = 1;
  }
}
void HAL_UART_RxCpltCallback(UART_HandleTypeDef *huart)
{
  if (huart->Instance != USART1) return;
  if (memcmp(BufIN, SNDERR, sizeof BufIN) == 0) {
    alarme_recebido = 1;
  } else if (memcmp(BufIN, SNDOK, sizeof BufIN) == 0) {
    alarme_recebido = 0;
  }
  if (HAL_UART_Receive_IT(huart, BufIN, sizeof BufIN) != HAL_OK) {
    uart_erro = 1;
  }
}
void HAL_UART_ErrorCallback(UART_HandleTypeDef *huart)
{
  if (huart->Instance == USART1) uart_erro = 1;
}
void HAL_SYSTICK_Callback(void)
{
  static uint16_t ms_crono = 0, ms_adc = 0;
  if (!sistema_pronto) return;

  if (tx_limpa_crono) {
    tx_limpa_crono = 0;
    crono_decimos = 0;
    ms_crono = 0;
  } else if (++ms_crono >= 100U) {
    ms_crono = 0;
    if (++crono_decimos >= 6000U) crono_decimos = 0;
  }
  if (++ms_adc >= 250U) {
    ms_adc = 0;
    requisita_adc = 1;
  }
}
/* USER CODE END 4 */

/**
  * @brief  This function is executed in case of error occurrence.
  * @retval None
  */
void Error_Handler(void)
{
  /* USER CODE BEGIN Error_Handler_Debug */
  /* User can add his own implementation to report the HAL error return state */
  __disable_irq();
  while (1)
  {
  }
  /* USER CODE END Error_Handler_Debug */
}
#ifdef USE_FULL_ASSERT
/**
  * @brief  Reports the name of the source file and the source line number
  *         where the assert_param error has occurred.
  * @param  file: pointer to the source file name
  * @param  line: assert_param error line source number
  * @retval None
  */
void assert_failed(uint8_t *file, uint32_t line)
{
  /* USER CODE BEGIN 6 */
  /* User can add his own implementation to report the file name and line number,
     ex: printf("Wrong parameters value: file %s on line %d\r\n", file, line) */
  /* USER CODE END 6 */
}
#endif /* USE_FULL_ASSERT */
