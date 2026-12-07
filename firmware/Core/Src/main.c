#include "main.h"
#include <string.h>

#define PINO_BUZZER GPIO_PIN_5
#define PERIODO_VARREDURA_MS 2U
#define DEBOUNCE_MS 20U
#define PERIODO_TX_MS 250U
#define TIMEOUT_RX_MS 600U

ADC_HandleTypeDef hadc1;
UART_HandleTypeDef huart1;
volatile uint8_t tx_limpa_crono = 0;
static volatile uint16_t crono_decimos = 0, adc_bruto = 0;
static volatile uint8_t adc_valido = 0, requisita_adc = 0, sistema_pronto = 0;
static volatile uint8_t alarme_recebido = 0, uart_erro = 0, rx_valido = 0;
static volatile uint32_t ultimo_rx_ms = 0;
volatile uint32_t contador_tx = 0, contador_rx = 0, contador_rx_validos = 0, contador_erros = 0;
uint8_t BufOUT[4] = {'-', '0', '0', '-'};
uint8_t BufIN[4];
static uint8_t rx_byte = 0, rx_quantidade = 0;
size_t sizeBuffs = sizeof(BufOUT);
static int8_t DspHex[4];
static const uint16_t pinos_led[4] = {GPIO_PIN_12, GPIO_PIN_13, GPIO_PIN_14, GPIO_PIN_15};

void SystemClock_Config(void);
static void MX_GPIO_Init(void);
static void MX_ADC1_Init(void);
static void MX_USART1_UART_Init(void);
static void MX_NVIC_Init(void);

static uint8_t botao_filtrado(uint16_t pino, uint32_t agora, uint8_t indice)
{
    static uint8_t amostra[2] = {0, 0}, estavel[2] = {0, 0};
    static uint32_t mudou_em[2] = {0, 0};
    uint8_t atual = (HAL_GPIO_ReadPin(GPIOA, pino) == GPIO_PIN_RESET);
    if (atual != amostra[indice]) {
        amostra[indice] = atual;
        mudou_em[indice] = agora;
    }
    if ((uint32_t)(agora - mudou_em[indice]) >= DEBOUNCE_MS) {
        estavel[indice] = atual;
    }
    return estavel[indice];
}

static void escrever_leds(uint8_t mascara)
{
    for (uint8_t i = 0; i < 4; ++i) {
        HAL_GPIO_WritePin(GPIOB, pinos_led[i], (mascara & (1U << i)) ? GPIO_PIN_RESET : GPIO_PIN_SET);
    }
}

int main(void)
{
    HAL_Init();
    SystemClock_Config();
    MX_GPIO_Init();
    MX_ADC1_Init();
    MX_USART1_UART_Init();
    MX_NVIC_Init();

    uint32_t t_varre = HAL_GetTick(), inicio_modo = t_varre, t_tx = t_varre;
    uint8_t modo_anterior = 255;
    /* Mantém RX em nível alto quando não há sinal conectado. */
    GPIO_InitTypeDef rx_pin = {0};
    rx_pin.Pin = GPIO_PIN_10;
    rx_pin.Mode = GPIO_MODE_INPUT;
    rx_pin.Pull = GPIO_PULLUP;
    HAL_GPIO_Init(GPIOA, &rx_pin);
    reset_pinos_emula_SPI();
    HAL_NVIC_SetPriority(USART1_IRQn, 0, 0);
    HAL_NVIC_EnableIRQ(USART1_IRQn);
    HAL_GPIO_WritePin(GPIOB, PINO_BUZZER, GPIO_PIN_SET);
    memset(BufIN, 0, sizeof BufIN);
    rx_quantidade = 0;
    rx_valido = 0;
    alarme_recebido = 0;
    uart_erro = 0;
    if (HAL_ADCEx_Calibration_Start(&hadc1) != HAL_OK) {
        Error_Handler();
    }
    if (HAL_UART_Receive_IT(&huart1, &rx_byte, 1) != HAL_OK) {
        Error_Handler();
    }
    sistema_pronto = 1;

    while (1) {
        uint32_t agora = HAL_GetTick();
        uint8_t a1 = botao_filtrado(GPIO_PIN_1, agora, 0);
        uint8_t a2 = botao_filtrado(GPIO_PIN_2, agora, 1);
        uint16_t leitura = adc_bruto;
        uint16_t crono = crono_decimos;
        uint8_t acima_limite = adc_valido && ((uint32_t)leitura * 3300U > 2500U * 4095U);
        if (requisita_adc) {
            requisita_adc = 0;
            if (HAL_ADC_Start_IT(&hadc1) != HAL_OK) {
                requisita_adc = 1;
            }
        }
        /* A leitura do ADC determina a mensagem enviada a cada período. */
        if ((uint32_t)(agora - t_tx) >= PERIODO_TX_MS && huart1.gState == HAL_UART_STATE_READY) {
            t_tx = agora;
            if (acima_limite) {
                STR_BUFF(SNDERR);
            } else {
                STR_BUFF(SNDOK);
            }
            if (HAL_UART_Transmit_IT(&huart1, BufOUT, sizeof BufOUT) == HAL_OK) {
                contador_tx++;
            }
        }
        /* Reinicia a recepção após erro da UART. */
        if (uart_erro) {
            HAL_NVIC_DisableIRQ(USART1_IRQn);
            uart_erro = 0;
            alarme_recebido = 0;
            rx_valido = 0;
            rx_quantidade = 0;
            HAL_UART_AbortReceive(&huart1);
            __HAL_UART_CLEAR_OREFLAG(&huart1);
            memset(BufIN, 0, sizeof BufIN);
            if (HAL_UART_Receive_IT(&huart1, &rx_byte, 1) != HAL_OK) {
                uart_erro = 1;
            }
            HAL_NVIC_EnableIRQ(USART1_IRQn);
        }
        /* Protege a leitura e a atualização do estado compartilhado com a UART. */
        HAL_NVIC_DisableIRQ(USART1_IRQn);
        uint32_t tempo_rx = HAL_GetTick();
        uint8_t comunicacao_ativa = rx_valido && !uart_erro && ((uint32_t)(tempo_rx - ultimo_rx_ms) <= TIMEOUT_RX_MS);
        if (!comunicacao_ativa) {
            alarme_recebido = 0;
            rx_valido = 0;
        }
        uint8_t erro_ativo = comunicacao_ativa && alarme_recebido;
        HAL_NVIC_EnableIRQ(USART1_IRQn);
        /* Prioridade: alarme, A1, A2 e repouso. */
        uint8_t modo = erro_ativo ? 3U : (a1 ? 1U : (a2 ? 2U : 0U));
        if (modo != modo_anterior) {
            modo_anterior = modo;
            inicio_modo = agora;
        }
        uint32_t fase = agora - inicio_modo;
        uint8_t pontos = 0, leds = 0;
        if (modo == 3U) {
            /* Exibe Erro, pisca os LEDs e alterna o buzzer a cada 300 ms. */
            DspHex[3] = 0x0E;
            DspHex[2] = 'r';
            DspHex[1] = 'r';
            DspHex[0] = 'o';
            if ((fase / 150U) % 2U == 0U) {
                leds = 0x0F;
            }
            HAL_GPIO_WritePin(GPIOB, PINO_BUZZER, ((fase / 300U) % 2U == 0U) ? GPIO_PIN_RESET : GPIO_PIN_SET);
        } else {
            HAL_GPIO_WritePin(GPIOB, PINO_BUZZER, GPIO_PIN_SET);
            if (modo == 1U) {
                DspHex[3] = crono / 600U;
                DspHex[2] = (crono / 100U) % 6U;
                DspHex[1] = (crono / 10U) % 10U;
                DspHex[0] = crono % 10U;
                pontos = 0x0AU;
                if ((fase / 150U) % 2U == 0U) {
                    leds = 1U;
                }
            } else if (modo == 2U) {
                /* Converte a amostra para milivolts considerando referência de 3,3 V. */
                uint16_t mv = ((uint32_t)leitura * 3300U) / 4095U;
                DspHex[3] = mv / 1000U;
                DspHex[2] = (mv / 100U) % 10U;
                DspHex[1] = (mv / 10U) % 10U;
                DspHex[0] = mv % 10U;
                pontos = 0x08U;
                if ((fase / 150U) % 2U == 0U) {
                    leds = 2U;
                }
            } else {
                uint8_t ligado = ((fase / 500U) % 2U == 0U);
                for (uint8_t i = 0; i < 4; ++i) {
                    DspHex[i] = ligado ? 8 : DIG_APAGADO;
                }
                pontos = ligado ? 0x0FU : 0U;
                if ((fase / 150U) % 2U == 0U) {
                    leds = 1U << ((fase / 300U) % 4U);
                }
            }
        }
        escrever_leds(leds);
        if ((uint32_t)(agora - t_varre) >= PERIODO_VARREDURA_MS) {
            t_varre = agora;
            mostrar_no_display(DspHex, pontos);
        }
    }
}

void SystemClock_Config(void)
{
    RCC_OscInitTypeDef RCC_OscInitStruct = {0};
    RCC_ClkInitTypeDef RCC_ClkInitStruct = {0};
    RCC_PeriphCLKInitTypeDef PeriphClkInit = {0};
    RCC_OscInitStruct.OscillatorType = RCC_OSCILLATORTYPE_HSE;
    RCC_OscInitStruct.HSEState = RCC_HSE_ON;
    RCC_OscInitStruct.HSEPredivValue = RCC_HSE_PREDIV_DIV1;
    RCC_OscInitStruct.HSIState = RCC_HSI_ON;
    RCC_OscInitStruct.PLL.PLLState = RCC_PLL_ON;
    RCC_OscInitStruct.PLL.PLLSource = RCC_PLLSOURCE_HSE;
    RCC_OscInitStruct.PLL.PLLMUL = RCC_PLL_MUL9;
    if (HAL_RCC_OscConfig(&RCC_OscInitStruct) != HAL_OK) {
        Error_Handler();
    }
    RCC_ClkInitStruct.ClockType = RCC_CLOCKTYPE_HCLK | RCC_CLOCKTYPE_SYSCLK | RCC_CLOCKTYPE_PCLK1 | RCC_CLOCKTYPE_PCLK2;
    RCC_ClkInitStruct.SYSCLKSource = RCC_SYSCLKSOURCE_PLLCLK;
    RCC_ClkInitStruct.AHBCLKDivider = RCC_SYSCLK_DIV1;
    RCC_ClkInitStruct.APB1CLKDivider = RCC_HCLK_DIV2;
    RCC_ClkInitStruct.APB2CLKDivider = RCC_HCLK_DIV1;
    if (HAL_RCC_ClockConfig(&RCC_ClkInitStruct, FLASH_LATENCY_2) != HAL_OK) {
        Error_Handler();
    }
    PeriphClkInit.PeriphClockSelection = RCC_PERIPHCLK_ADC;
    PeriphClkInit.AdcClockSelection = RCC_ADCPCLK2_DIV6;
    if (HAL_RCCEx_PeriphCLKConfig(&PeriphClkInit) != HAL_OK) {
        Error_Handler();
    }
}

static void MX_NVIC_Init(void)
{
    HAL_NVIC_SetPriority(ADC1_2_IRQn, 0, 0);
    HAL_NVIC_EnableIRQ(ADC1_2_IRQn);
    HAL_NVIC_SetPriority(EXTI3_IRQn, 0, 0);
    HAL_NVIC_EnableIRQ(EXTI3_IRQn);
    HAL_NVIC_SetPriority(USART1_IRQn, 0, 0);
    HAL_NVIC_EnableIRQ(USART1_IRQn);
}

static void MX_ADC1_Init(void)
{
    ADC_ChannelConfTypeDef sConfig = {0};
    hadc1.Instance = ADC1;
    hadc1.Init.ScanConvMode = ADC_SCAN_DISABLE;
    hadc1.Init.ContinuousConvMode = DISABLE;
    hadc1.Init.DiscontinuousConvMode = DISABLE;
    hadc1.Init.ExternalTrigConv = ADC_SOFTWARE_START;
    hadc1.Init.DataAlign = ADC_DATAALIGN_RIGHT;
    hadc1.Init.NbrOfConversion = 1;
    if (HAL_ADC_Init(&hadc1) != HAL_OK) {
        Error_Handler();
    }
    sConfig.Channel = ADC_CHANNEL_0;
    sConfig.Rank = ADC_REGULAR_RANK_1;
    sConfig.SamplingTime = ADC_SAMPLETIME_1CYCLE_5;
    if (HAL_ADC_ConfigChannel(&hadc1, &sConfig) != HAL_OK) {
        Error_Handler();
    }
}

static void MX_USART1_UART_Init(void)
{
    huart1.Instance = USART1;
    huart1.Init.BaudRate = 115200;
    huart1.Init.WordLength = UART_WORDLENGTH_8B;
    huart1.Init.StopBits = UART_STOPBITS_1;
    huart1.Init.Parity = UART_PARITY_NONE;
    huart1.Init.Mode = UART_MODE_TX_RX;
    huart1.Init.HwFlowCtl = UART_HWCONTROL_NONE;
    huart1.Init.OverSampling = UART_OVERSAMPLING_16;
    if (HAL_UART_Init(&huart1) != HAL_OK) {
        Error_Handler();
    }
}

static void MX_GPIO_Init(void)
{
    GPIO_InitTypeDef GPIO_InitStruct = {0};
    __HAL_RCC_GPIOD_CLK_ENABLE();
    __HAL_RCC_GPIOA_CLK_ENABLE();
    __HAL_RCC_GPIOB_CLK_ENABLE();
    HAL_GPIO_WritePin(GPIOB, GPIO_PIN_10 | GPIO_PIN_12 | GPIO_PIN_13 | GPIO_PIN_14 | GPIO_PIN_15 | GPIO_PIN_5 | GPIO_PIN_6 | GPIO_PIN_9, GPIO_PIN_SET);
    GPIO_InitStruct.Pin = GPIO_PIN_1 | GPIO_PIN_2;
    GPIO_InitStruct.Mode = GPIO_MODE_INPUT;
    GPIO_InitStruct.Pull = GPIO_NOPULL;
    HAL_GPIO_Init(GPIOA, &GPIO_InitStruct);
    GPIO_InitStruct.Pin = GPIO_PIN_3;
    GPIO_InitStruct.Mode = GPIO_MODE_IT_FALLING;
    GPIO_InitStruct.Pull = GPIO_NOPULL;
    HAL_GPIO_Init(GPIOA, &GPIO_InitStruct);
    GPIO_InitStruct.Pin = GPIO_PIN_10 | GPIO_PIN_12 | GPIO_PIN_13 | GPIO_PIN_14 | GPIO_PIN_15 | GPIO_PIN_5 | GPIO_PIN_6 | GPIO_PIN_9;
    GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
    GPIO_InitStruct.Pull = GPIO_NOPULL;
    GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
    HAL_GPIO_Init(GPIOB, &GPIO_InitStruct);
}

void HAL_ADC_ConvCpltCallback(ADC_HandleTypeDef *hadc)
{
    if (hadc->Instance == ADC1) {
        adc_bruto = (uint16_t)HAL_ADC_GetValue(hadc);
        adc_valido = 1;
    }
}

void HAL_UART_RxCpltCallback(UART_HandleTypeDef *huart)
{
    if (huart->Instance != USART1) {
        return;
    }
    contador_rx++;
    if (huart->ErrorCode != HAL_UART_ERROR_NONE || uart_erro) {
        uart_erro = 1;
        alarme_recebido = 0;
        rx_valido = 0;
        return;
    }
    /* Desloca a janela de quatro bytes para reconhecer as mensagens. */
    memmove(BufIN, BufIN + 1, sizeof BufIN - 1);
    BufIN[sizeof BufIN - 1] = rx_byte;
    if (rx_quantidade < sizeof BufIN) {
        rx_quantidade++;
    }
    if (rx_quantidade == sizeof BufIN) {
        if (memcmp(BufIN, SNDERR, sizeof BufIN) == 0) {
            ultimo_rx_ms = HAL_GetTick();
            rx_valido = 1;
            alarme_recebido = 1;
            contador_rx_validos++;
            rx_quantidade = 0;
            memset(BufIN, 0, sizeof BufIN);
        } else if (memcmp(BufIN, SNDOK, sizeof BufIN) == 0) {
            ultimo_rx_ms = HAL_GetTick();
            rx_valido = 1;
            alarme_recebido = 0;
            contador_rx_validos++;
            rx_quantidade = 0;
            memset(BufIN, 0, sizeof BufIN);
        }
    }
    if (HAL_UART_Receive_IT(huart, &rx_byte, 1) != HAL_OK) {
        uart_erro = 1;
        rx_valido = 0;
        alarme_recebido = 0;
    }
}

void HAL_UART_ErrorCallback(UART_HandleTypeDef *huart)
{
    if (huart->Instance == USART1) {
        contador_erros++;
        alarme_recebido = 0;
        rx_valido = 0;
        uart_erro = 1;
    }
}

void HAL_SYSTICK_Callback(void)
{
    /* O SysTick acumula milissegundos para o cronômetro e o ADC. */
    static uint16_t ms_crono = 0, ms_adc = 0;
    if (!sistema_pronto) {
        return;
    }
    if (tx_limpa_crono) {
        tx_limpa_crono = 0;
        crono_decimos = 0;
        ms_crono = 0;
    } else if (++ms_crono >= 100U) {
        ms_crono = 0;
        if (++crono_decimos >= 6000U) {
            crono_decimos = 0;
        }
    }
    if (++ms_adc >= 250U) {
        ms_adc = 0;
        requisita_adc = 1;
    }
}

void Error_Handler(void)
{
    __disable_irq();
    HAL_GPIO_WritePin(GPIOB, PINO_BUZZER, GPIO_PIN_SET);
    while (1) {
    }
}

#ifdef USE_FULL_ASSERT
void assert_failed(uint8_t *file, uint32_t line)
{
}
#endif
