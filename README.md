# STM32 Superloop Lab

Firmware de estudo para um STM32F103C8T6: cronômetro, aquisição analógica, display multiplexado e alarme com comunicação UART em loopback. O projeto foi desenvolvido a partir de um esqueleto de laboratório da disciplina de Sistemas Microprocessados da UFABC.

> **Estado:** proposta de firmware. O firmware foi compilado e ligado para Cortex-M3 com GNU Arm Embedded GCC 13.3.1. A importação gráfica no STM32CubeIDE 1.19 e a execução na placa estão pendentes. Pinagem e polaridade dos LEDs e do buzzer são hipóteses que precisam ser confirmadas.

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

## Abrir no STM32CubeIDE 1.19

1. Clone ou extraia o ZIP desta branch (codex/cubeide-1.19).
2. No STM32CubeIDE, use **File → Import → General → Existing Projects into Workspace**.
3. Em **Select root directory**, escolha a pasta **firmware/**. Ela contém os arquivos .project e .cproject. Selecione **final_26** e clique em **Finish**. Se o workspace já tiver outro projeto chamado final_26, use um workspace novo.
4. Selecione **Project → Build Project**. O projeto usa o GNU Tools for STM32 da IDE. A configuração Debug deve gerar firmware/Debug/final_26.elf. Para a placa, confira as ligações e use o ST-LINK com SWD.

Esta branch inclui os drivers HAL/CMSIS, o startup, a configuração dos periféricos e o script de memória para 64 KiB de flash e 20 KiB de SRAM. O fluxo de compilação usa esses arquivos diretamente, sem geração prévia. O .ioc original está em [docs/final_26.ioc](docs/final_26.ioc) como referência. Foi salvo pelo CubeMX 6.18.1. O CubeIDE 1.19 vem com CubeMX 6.15.0, portanto a edição gráfica do arquivo original nessa versão não foi validada.

O teste por linha de comando compilou e ligou o firmware completo com GNU Arm Embedded GCC 13.3.1. O ELF foi gerado com 9680 bytes de código/dados somente leitura e 32 bytes de dados inicializados. O linker do teste emitiu avisos da biblioteca de stubs de sistema e do segmento ELF RWX. A importação e o build pela interface da IDE ainda precisam ser conferidos na instalação 1.19.

Consulte [o roteiro de bancada](docs/testes-de-bancada.md), [as decisões técnicas](docs/decisoes-tecnicas.md) e [a origem dos drivers](docs/dependencias.md).

## Autoria e direitos

O projeto incorpora arquivos fornecidos para a disciplina, com avisos de autoria da STMicroelectronics e do material de laboratório mantidos nos próprios arquivos. Não foi adicionada uma licença aberta geral: a visibilidade pública do repositório não altera os direitos nem as condições aplicáveis aos componentes de terceiros. Confirme as permissões e licenças pertinentes antes de reutilizar ou redistribuir esses componentes em outros contextos.
