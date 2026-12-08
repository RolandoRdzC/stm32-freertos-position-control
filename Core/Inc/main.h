#ifndef __MAIN_H
#define __MAIN_H

#include "stm32f4xx_hal.h"
#include <stdint.h>
#include <stdio.h>
#include <string.h>

#include "stm32f4xx_hal_uart.h"
#include <FreeRTOS.h>
#include <queue.h>
#include <semphr.h>
#include <task.h>
#include <timers.h>

#define PWM_PIN GPIO_PIN_6
#define PWM_PORT GPIOB

#define MOTOR_IN1_PIN GPIO_PIN_4
#define MOTOR_IN2_PIN GPIO_PIN_5
#define MOTOR_PORT GPIOB

#define MOTOR_STOP 0
#define MOTOR_FORWARD 1
#define MOTOR_BACKWARD 2

#define PULSES_PER_REV 1200
#define ENCODER_TIMEOUT 1000

typedef struct {
  int32_t lastCount;
  int32_t totalCount;
  int32_t revolutions;
  int16_t direction; // 1: clockwise, -1: counterclockwise, 0: stopped
} EncoderState_t;

void System_Init(void);
void Clock_Init(void);
void GPIO_Init(void);
void Error_Handler();
void TIM2_Init(void);
void TIM4_Init(void);
void UART1_Init(void);

void Debug_Task(void *pvParameters);
void Motor_Task(void *pvParameters);
void Encoder_Task(void *pvParameters);
void Motor_Control(uint8_t direction, uint16_t speed);
void Encoder_GetState(EncoderState_t *state);
int32_t Encoder_Read(void);
void Encoder_Reset(void);
void Control_Task(void *pvParameters);
void parse_Task(void *pvParameters);

#endif /* __MAIN_H */
