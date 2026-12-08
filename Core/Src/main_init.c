#include "stm32f411xe.h"
#include "stm32f4xx.h"
#include "stm32f4xx_hal_cortex.h"
#include "stm32f4xx_hal_gpio.h"
#include <main.h>

extern UART_HandleTypeDef huart1;
extern TIM_HandleTypeDef htim2;
extern TIM_HandleTypeDef htim4;

void System_Init(void) {
  HAL_Init();
  Clock_Init();
  GPIO_Init();
  TIM2_Init();
  TIM4_Init();
  UART1_Init();
}
void Clock_Init(void) {
  // FUNCION PARA CONFIGURAR EL RELOJ a 100MHZ
  RCC_OscInitTypeDef osc_config = {0};
  osc_config.OscillatorType =
      RCC_OSCILLATORTYPE_HSE;           // ACTIVAMOS EL OSCILADOR EXTERNO 25MHz
  osc_config.HSEState = RCC_HSE_ON;     // ENCENDEMOS EL RELOJ
  osc_config.PLL.PLLState = RCC_PLL_ON; // ENCENDEMOS EL MULTIPLEXOR PLL
  osc_config.PLL.PLLSource =
      RCC_PLLSOURCE_HSE;     // FUENTE DEL PLL: HSE
  osc_config.PLL.PLLM = 25;  // Dividimos el PLL M por 25
  osc_config.PLL.PLLN = 200; // Multiplicamos por 200
  osc_config.PLL.PLLP = 2;   // DIVIDIMOS POR 2
  if (HAL_RCC_OscConfig(&osc_config) != HAL_OK) {
    Error_Handler();
  }

  RCC_ClkInitTypeDef clk_config = {0}; // ESTRUCTURA PARA EL MANEJADOR DEL CLOCK
  clk_config.ClockType =
      RCC_CLOCKTYPE_SYSCLK | RCC_CLOCKTYPE_HCLK | RCC_CLOCKTYPE_PCLK1 |
      RCC_CLOCKTYPE_PCLK2; // SELECCIONAMOS TODOS LOS TIPOS DE RELOJ
  clk_config.SYSCLKSource =
      RCC_SYSCLKSOURCE_PLLCLK; // SELECCIONAMOS PLLCLK DEL MULTIPLEXOR
  clk_config.AHBCLKDivider =
      RCC_SYSCLK_DIV1; // DIVIDIMOS ENTRE 1 EL PRESCALADOR AHB
  clk_config.APB1CLKDivider =
      RCC_HCLK_DIV2; // DIVIDIMOS ENTRE 2 EL PRESCALADOR APB1
  clk_config.APB2CLKDivider =
      RCC_HCLK_DIV1; // DIVIDIMOS ENTRE 1 EL PRESCALER APB2
  if (HAL_RCC_ClockConfig(&clk_config, FLASH_LATENCY_4) != HAL_OK) {
    Error_Handler();
  }
}

void GPIO_Init(void) {
  // Habilitar relojes para GPIOA, GPIOB y GPIOC
  __HAL_RCC_GPIOC_CLK_ENABLE();
  __HAL_RCC_GPIOA_CLK_ENABLE();
  __HAL_RCC_GPIOB_CLK_ENABLE();

  // Estructura para configuración de pines
  GPIO_InitTypeDef pin = {0};

  // Configurar LED de usuario (PC13)
  pin.Pin = GPIO_PIN_13;
  pin.Mode = GPIO_MODE_OUTPUT_PP;
  pin.Pull = GPIO_NOPULL;
  pin.Speed = GPIO_SPEED_FREQ_LOW;
  HAL_GPIO_Init(GPIOC, &pin);
  HAL_GPIO_WritePin(GPIOC, GPIO_PIN_13, GPIO_PIN_RESET);

  // Configurar pines de control del motor
  pin.Pin = MOTOR_IN1_PIN | MOTOR_IN2_PIN;
  pin.Mode = GPIO_MODE_OUTPUT_PP;
  pin.Pull = GPIO_NOPULL;
  pin.Speed = GPIO_SPEED_FREQ_MEDIUM;
  HAL_GPIO_Init(MOTOR_PORT, &pin);
}

void TIM2_Init(void) // Encoder
{
  GPIO_InitTypeDef qei_pin = {0};
  qei_pin.Pin = GPIO_PIN_0 | GPIO_PIN_1;
  qei_pin.Mode = GPIO_MODE_AF_PP;
  qei_pin.Pull = GPIO_PULLUP;
  qei_pin.Alternate = GPIO_AF1_TIM2;
  __HAL_RCC_GPIOA_CLK_ENABLE();
  HAL_GPIO_Init(GPIOA, &qei_pin);

  TIM_Encoder_InitTypeDef encoderInit = {0};
  htim2.Instance = TIM2;
  htim2.Init.Prescaler = 0;
  htim2.Init.AutoReloadPreload = 0;
  htim2.Init.Period = 0xFFFFFFFF;
  encoderInit.EncoderMode = TIM_ENCODERMODE_TI12;
  encoderInit.IC1Polarity = TIM_ENCODERINPUTPOLARITY_RISING;
  encoderInit.IC2Polarity = TIM_ENCODERINPUTPOLARITY_RISING;
  encoderInit.IC1Selection = TIM_ICSELECTION_DIRECTTI;
  encoderInit.IC2Selection = TIM_ICSELECTION_DIRECTTI;
  __HAL_RCC_TIM2_CLK_ENABLE();
  if (HAL_TIM_Encoder_Init(&htim2, &encoderInit) != HAL_OK)
    Error_Handler();
  HAL_TIM_Encoder_Start(&htim2, TIM_CHANNEL_ALL);
}

void TIM4_Init(void) {
  GPIO_InitTypeDef pwm_pin = {0};
  pwm_pin.Pin = PWM_PIN;
  pwm_pin.Mode = GPIO_MODE_AF_PP;
  pwm_pin.Alternate = GPIO_AF2_TIM4;
  __HAL_RCC_GPIOB_CLK_ENABLE();
  HAL_GPIO_Init(PWM_PORT, &pwm_pin);

  htim4.Instance = TIM4;
  htim4.Init.Prescaler = 0;
  htim4.Init.Period = 999;
  __HAL_RCC_TIM4_CLK_ENABLE();

  if (HAL_TIM_PWM_Init(&htim4) != HAL_OK)
    Error_Handler();

  TIM_OC_InitTypeDef pwmConfig = {0};
  pwmConfig.OCMode = TIM_OCMODE_PWM1;
  pwmConfig.OCPolarity = TIM_OCPOLARITY_HIGH;
  pwmConfig.OCNPolarity = TIM_OCPOLARITY_LOW;
  pwmConfig.Pulse = 0;

  if (HAL_TIM_OC_ConfigChannel(&htim4, &pwmConfig, TIM_CHANNEL_1) != HAL_OK)
    Error_Handler();
  HAL_TIM_PWM_Start(&htim4, TIM_CHANNEL_1);
}

void UART1_Init(void) {
  __HAL_RCC_GPIOA_CLK_ENABLE();
  __HAL_RCC_USART1_CLK_ENABLE();

  GPIO_InitTypeDef uart_pins = {0};
  uart_pins.Pin = GPIO_PIN_9 | GPIO_PIN_10;
  uart_pins.Mode = GPIO_MODE_AF_PP;
  // uart_pins.Pull      = GPIO_PULLUP;
  uart_pins.Alternate = GPIO_AF7_USART1;

  HAL_GPIO_Init(GPIOA, &uart_pins);

  HAL_NVIC_SetPriority(USART1_IRQn, 15, 0);
  HAL_NVIC_EnableIRQ(USART1_IRQn);

  huart1.Instance = USART1;
  huart1.Init.BaudRate = 115200;
  huart1.Init.Mode = UART_MODE_TX_RX;
  huart1.Init.WordLength = UART_WORDLENGTH_8B;
  huart1.Init.StopBits = UART_STOPBITS_1;
  huart1.Init.Parity = UART_PARITY_NONE;
  huart1.Init.HwFlowCtl = UART_HWCONTROL_NONE;
  huart1.Init.OverSampling = UART_OVERSAMPLING_16;
  if (HAL_UART_Init(&huart1) != HAL_OK)
    Error_Handler();
    
  // Habilitar interrupción de recepción
  SET_BIT(USART1->CR1, USART_CR1_RXNEIE);
}

void Error_Handler(void) {
  while (1) {
    HAL_GPIO_TogglePin(GPIOC, GPIO_PIN_13);
    HAL_Delay(100);
  }
}
