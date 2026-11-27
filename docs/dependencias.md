# Dependências

A pasta firmware/Drivers contém um recorte dos componentes necessários ao alvo STM32F103C8T6. Os avisos e os arquivos de licença dos respectivos projetos estão incluídos.

- [STM32F1 HAL](https://github.com/STMicroelectronics/stm32f1xx-hal-driver/tree/77fbb30b7a1d02533980400083e48c559aae5a4f) e [CMSIS Device F1](https://github.com/STMicroelectronics/cmsis-device-f1/tree/8a76309ed1250d817e9c888c4417171d2ba3ba63) nas revisões usadas pelo STM32CubeF1 v1.8.6. Deste último vieram também o startup e o arquivo de clock do sistema.
- [CMSIS Core 5.9.0](https://github.com/ARM-software/CMSIS_5/tree/5.9.0) da Arm, com os cabeçalhos para Cortex-M3 e GCC.

Os metadados do Eclipse/CDT seguem a estrutura do [exemplo STM32CubeIDE da ST](https://github.com/STMicroelectronics/STM32CubeG4/tree/master/Projects/NUCLEO-G474RE/Examples/TIM/TIM_PWMOutput/STM32CubeIDE), com alvo, caminhos e fontes ajustados para o STM32F103. A versão integrada do CubeMX é indicada no [errata do STM32CubeIDE 1.19.x](https://wiki.st.com/stm32mcu/wiki/STM32CubeIDE:STM32CubeIDE_errata_1.19.x).
