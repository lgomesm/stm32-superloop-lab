# Decisões técnicas

## Escalonamento e tempo

O SysTick de 1 ms incrementa o cronômetro a cada 100 ms e sinaliza a necessidade de conversão ADC a cada 250 ms. O superloop inicia a conversão sem aguardar e monta a indicação com base nos resultados mais recentes. O display é multiplexado por software, com intervalo nominal de 2 ms por dígito (125 quadros/s). O código usa diferenças de `HAL_GetTick()` sem espera bloqueante. Os períodos são nominais e dependem de um clock e de um tempo de execução corretos.

A3 usa EXTI3 e sinaliza uma solicitação; o próximo tick zera o contador e a fração de décimo. A1/A2 passam por debounce de 20 ms; A3 usa intervalo de 250 ms. O cronômetro continua enquanto oculto e retorna a `0.00.0` após `9.59.9`, por existir apenas um dígito de minutos.

## Estados e prioridade

A prioridade é: alarme recebido > A1 > A2 > repouso. O enunciado não define A1 e A2 simultâneos; escolheu-se A1. Ao terminar o alarme, o modo é escolhido pelos botões naquele momento. O estado padrão interpreta 150 ms ON/OFF como um intervalo apagado entre LEDs sucessivos.

## Aquisição e alarme

O ADC de 12 bits é convertido por `amostra × 3300 / 4095` em milivolts, assumindo referência de 3300 mV. A comparação com 2500 mV usa a leitura antes do truncamento, com primeiro código acima do limite igual a 3103. O ADC está configurado no `.ioc` com tempo de amostragem curto; confirme precisão e impedância da fonte. Para fonte de alta impedância pode ser necessário aumentar o tempo de amostragem no CubeMX sem alterar o período de 250 ms.

O alarme é decidido pela amostra mais recente. A detecção de uma mudança pode demorar até aproximadamente 250 ms mais o processamento e a UART. Sem histerese, ruído próximo ao limite pode causar alternâncias frequentes. A implementação usa exatamente o limiar solicitado; a necessidade de histerese deve ser validada com a disciplina.

A UART envia periodicamente mensagens de quatro bytes ASCII `Erro` ou `-00-`, a cada 250 ms quando o transmissor está disponível. A recepção processa os bytes individualmente e procura uma mensagem válida. O programa mantém um prazo de 600 ms desde a última mensagem válida e desativa o alarme quando a comunicação expira ou há erro UART. Uma mensagem recebida não confirma, por si só, a integridade física do jumper. O buffer de transmissão não é alterado durante o envio.

## Limites da entrega

O código do display fornecido apagava zeros à esquerda, incompatível com os formatos exigidos; a versão aqui preserva todos os dígitos e percorre os quatro por chamada. O esqueleto tinha uma condição de varredura invertida e não atualizava o instante anterior; a implementação corrige ambos.

PB12–PB15 e PB5 são apenas hipóteses de mapeamento dos LEDs e buzzer. O `.ioc` não informa seus nomes funcionais. Não foi realizada compilação STM32 nem ensaio físico; este repositório não deve ser apresentado como solução validada antes desses testes.
