# STM32 Superloop Lab

Firmware de estudo para um STM32F103C8T6: cronômetro, aquisição analógica, display multiplexado e alarme com comunicação UART em loopback. O projeto foi desenvolvido a partir de um esqueleto de laboratório da disciplina de Sistemas Microprocessados da UFABC.

> **Estado:** versão final fornecida após as modificações em aula. A compilação independente e a importação nesta instalação ainda devem ser verificadas. A pinagem e a polaridade dos LEDs e do buzzer dependem da montagem utilizada.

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

1. No STM32CubeIDE, selecione **File → Import → General → Existing Projects into Workspace** e escolha a pasta `firmware`.
2. Importe o projeto `final_26` e execute **Project → Build Project**.
3. Use o ST-LINK e a configuração de depuração da sua instalação para gravar na placa.

Esta branch contém os arquivos do projeto recebido após a aula. Os arquivos de build, os dados locais do workspace e a configuração de depuração com caminho pessoal foram omitidos. O `.ioc` está em `firmware/final_26.ioc`; regenerar o projeto pode alterar o código, portanto faça uma cópia antes de gerar novamente.

Na versão de aula, a UART transmite `Erro` ou `-00-` a cada 250 ms quando está disponível. A recepção é feita byte a byte e a condição de alarme é desativada se não houver mensagem válida por 600 ms. Consulte [as decisões técnicas](docs/decisoes-tecnicas.md) e [o roteiro de testes](docs/testes-de-bancada.md).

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
