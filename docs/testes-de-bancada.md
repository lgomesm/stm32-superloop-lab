# Testes de bancada

Registre placa, versão do CubeIDE, versão do pacote STM32CubeF1, mapeamento verificado e resultados. Até que isso seja feito, todos os itens abaixo estão **pendentes**.

1. Confira alimentação, GND comum, tensão máxima em PA0, polarização dos botões, pinagem e polaridade do shield. O mapeamento presumido do repositório não está confirmado. Identifique D1–D4 e o buzzer e ajuste `pinos_led[]` e `PINO_BUZZER` conforme necessário.
2. Importe o projeto da pasta firmware e compile no CubeIDE. Confira `stm32f1xx_hal_msp.c`, a ativação de USART1 e os handlers. Grave na placa. Una PA9 a PA10 apenas na mesma placa e não conecte simultaneamente duas saídas TX.
3. Com PA0 abaixo de 2,5 V e botões soltos, confirme `8.8.8.8.` em 500 ms ON/OFF e sequência D1–D4 em 150 ms ON/OFF. Verifique a ausência de cintilação perceptível.
4. Pressione A1, solte e pressione novamente: o cronômetro deve ter avançado enquanto estava oculto. Pressione A3: deve zerar e prosseguir. Confirme os pontos e zeros à esquerda. Pressione A2 e confira D2 e formato `V.mmm`; confirme a prioridade A1 com ambos pressionados.
5. Varie PA0 com uma fonte adequada dentro da faixa permitida, abaixo e acima de 2,5 V. Aguarde ao menos 250 ms após cada alteração. Acima, verifique `Erro`, LEDs simultâneos e buzzer de 300 ms ON/OFF; abaixo, confirme retorno ao modo correspondente aos botões atuais.
6. Se o alarme não responder, inspecione `adc_bruto`, `BufOUT`, `BufIN` e `alarme_recebido` no depurador, o jumper PA9/PA10, os pinos/clocks MSP e a interrupção USART1. Compare a leitura do ADC com um multímetro, considerando a referência real e o tempo de amostragem.
