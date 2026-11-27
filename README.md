# STM32 Superloop Lab

Firmware de estudo para um STM32F103C8T6: cronômetro, aquisição analógica, display multiplexado e alarme com comunicação UART em loopback. O projeto foi desenvolvido a partir de um esqueleto de laboratório da disciplina de Sistemas Microprocessados da UFABC.

> **Estado:** proposta de firmware. A sintaxe foi inspecionada, mas o código ainda não foi compilado para o alvo nem validado na placa. Pinagem e polaridade dos LEDs e do buzzer são hipóteses que precisam ser confirmadas.

## Funcionalidades

- Cronômetro crescente com resolução de 100 ms, exibido como `m.ss.d` ao manter A1 pressionado; A3 o reinicia por interrupção.
- ADC1 em PA0, com quatro amostras por segundo; A2 exibe a tensão como `V.mmm`.
- Em repouso, todos os segmentos e pontos piscam a cada 500 ms, enquanto os LEDs percorrem D1–D4 em intervalos de 150 ms ligado e 150 ms desligado.
- Acima de 2,5 V, transmite `Erro` pela USART1; ao receber a mensagem no loopback, mostra `Erro`, pisca os LEDs em conjunto e alterna o buzzer a cada 300 ms. Ao retornar a 2,5 V ou menos, transmite `-00-`.
- Varredura de display, botões e indicação de alarme em superloop sem `HAL_Delay`. As interrupções cuidam do tick, do ADC, da recepção UART e de A3.

## Hardware e ligações

| Sinal | Pino | Situação |
| --- | --- | --- |
| ADC1_IN0 | PA0 | Entrada analógica |
| A1, A2, A3 | PA1, PA2, PA3 | Ativos em nível baixo; A3 usa EXTI3 |
| USART1 TX / RX | PA9 / PA10 | Fazer loopback entre TX e RX da mesma placa |
| Display: dados / clock / latch | PB10 / PB9 / PB6 | 74HC595, conforme driver fornecido |
| D1–D4 | PB12–PB15 | **Hipótese não confirmada**; ativos em nível baixo |
| Buzzer | PB5 | **Hipótese não confirmada**; ativo em nível baixo |

Os botões estão configurados sem pull interno e precisam de polarização externa. O cálculo de tensão assume referência de 3,3 V; mantenha PA0 na faixa permitida pela placa e compartilhe o GND das fontes de sinal. Antes de energizar, confirme pinagem, polaridade e alimentação com o esquema real da bancada. Para ajustar o mapeamento, edite `pinos_led[]` e `PINO_BUZZER` em `main.c`.

## Preparação e compilação

**Dependências:** STM32CubeIDE com CubeMX, pacote STM32CubeF1 (o `.ioc` indica V1.8.7), placa STM32F103C8T6, shield e programador compatível. O repositório não contém HAL, startup, linker script ou arquivos MSP: **não é um projeto CubeIDE completo pronto para compilar por si só**.

1. Importe ou abra `firmware/final_26.ioc` no CubeIDE/CubeMX e gere um projeto STM32CubeIDE com o pacote STM32CubeF1. Confirme que o clock HSE corresponde à placa; o arquivo configura SYSCLK de 72 MHz.
2. Após gerar o projeto, copie o conteúdo de `firmware/Core/Src/` para `Core/Src/` e o conteúdo de `firmware/Core/Inc/` para `Core/Inc/` do projeto gerado. Preserve os outros arquivos gerados, especialmente `stm32f1xx_hal_msp.c`, `stm32f1xx_it.h`, startup e linker script.
3. Confira a configuração MSP de ADC1 e USART1, bem como a chamada de inicialização da USART1 e os handlers de ADC, EXTI3, SysTick e USART1. A USART usa 115200 baud, 8 bits, sem paridade e 1 stop bit.
4. Compile pelo CubeIDE, resolva eventuais diferenças da versão de geração, confira as ligações e grave o firmware na placa.
5. Depois de uma nova geração pelo CubeMX, revise novamente as alterações nos arquivos de usuário e nas inicializações. O driver do display é um arquivo de usuário separado.

O fluxo e os resultados esperados estão detalhados em [teste de bancada](docs/testes-de-bancada.md); as premissas estão em [decisões técnicas](docs/decisoes-tecnicas.md).

## Organização

```text
firmware/
  final_26.ioc                 Configuração de referência do CubeMX
  Core/Inc/                    Cabeçalhos da aplicação e do display
  Core/Src/                    Aplicação, interrupções e driver do display
docs/
  decisoes-tecnicas.md         Arquitetura, limites e escolhas
  testes-de-bancada.md         Roteiro de integração e verificação
```

## Autoria e direitos

O projeto incorpora arquivos fornecidos para a disciplina, com avisos de autoria da STMicroelectronics e do material de laboratório mantidos nos próprios arquivos. Não foi adicionada uma licença aberta geral: a visibilidade pública do repositório não altera os direitos nem as condições aplicáveis aos componentes de terceiros. Confirme as permissões e licenças pertinentes antes de reutilizar ou redistribuir esses componentes em outros contextos.
