#include "main.h"
#include "portmacro.h"
#include "projdefs.h"
#include "stm32f4xx_hal_def.h"
#include "stm32f4xx_hal_gpio.h"
#include "stm32f4xx_hal_uart.h"
#include <stdint.h>
#include <stdio.h>

// Muestreo de la respuesta al escalon
#define NUM_SAMPLES 200
#define SAMPLING_PERIOD_MS 1 // igual al periodo de Control_Task
#define TS (SAMPLING_PERIOD_MS / 1000.0f)

TIM_HandleTypeDef htim2;
TIM_HandleTypeDef htim4;
UART_HandleTypeDef huart1 = {0};

QueueHandle_t uart_Queue;
SemaphoreHandle_t xSemParse;
SemaphoreHandle_t xSampleSem;

// Control PID
int32_t setpoint = 2400;
int32_t currentPosition = 0;

double error = 0;
double sumError = 0;
double lastError = 0;

double Up, Ui, Ud;

double controlOutput = 0;

char uartBuffer[128];
uint8_t buflen;
uint8_t idx, byteRec, bufIn[32];

#define KP 1.033f
#define KI 0.00379f
#define KD 0.002f

#define PID_UMAX 999.0f
#define PID_EMAX 10000.0f
#define DEAD_ZONE 0

int32_t posSamples[NUM_SAMPLES];
int32_t uoutSamples[NUM_SAMPLES];

void Control_Task(void *pvParameters);
void Sample_Task(void *pvParameters);
void parse_Task(void *pvParameters);
int32_t Encoder_Read(void);
void Motor_Control(uint8_t direction, uint16_t speed);

int main(void) {
  System_Init();
  uart_Queue = xQueueCreate(128, sizeof(char));
  xSemParse = xSemaphoreCreateBinary();
  xSampleSem = xSemaphoreCreateBinary();

  xTaskCreate(Control_Task, "Control", 256, NULL, 4, NULL);
  xTaskCreate(parse_Task, "Parse", 128, NULL, 2, NULL);
  xTaskCreate(Sample_Task, "Sampler", 512, NULL, 1, NULL); // sprintf necesita stack

  vTaskStartScheduler();

  while (1)
    ;
}

/**
 * @brief Tarea de muestreo y envío de datos por UART.
 * Se activa al recibir un nuevo setpoint.
 */
void Sample_Task(void *pvParameters) {
  UNUSED(pvParameters);

  while (1) {
    // Espera un setpoint nuevo
    xSemaphoreTake(xSampleSem, portMAX_DELAY);

    // Control_Task sigue corriendo; aqui solo se guardan sus valores
    for (int i = 0; i < NUM_SAMPLES; i++) {
      posSamples[i] = currentPosition;
      uoutSamples[i] = (int32_t)controlOutput;
      vTaskDelay(pdMS_TO_TICKS(SAMPLING_PERIOD_MS));
    }

    buflen = sprintf(uartBuffer, "Time(s)\tPosition\tUout\r\n");
    for (int i = 0; i < buflen; i++) {
      xQueueSend(uart_Queue, uartBuffer + i, portMAX_DELAY);
    }

    for (int i = 0; i < NUM_SAMPLES; i++) {
      buflen = sprintf(uartBuffer, "%0.3f\t%li\t%li\r\n", (i * TS),
                       posSamples[i], uoutSamples[i]);
      for (int j = 0; j < buflen; j++) {
        xQueueSend(uart_Queue, uartBuffer + j, portMAX_DELAY);
      }
    }
  }
}

/**
 * @brief Tarea que parsea los comandos recibidos por UART.
 */
void parse_Task(void *pvParameters) {
  UNUSED(pvParameters);
  HAL_UART_Receive_IT(&huart1, &byteRec, 1);
  while (1) {
    xSemaphoreTake(xSemParse, portMAX_DELAY);

    sscanf((const char *)bufIn, "%li", &setpoint);

    xSemaphoreGive(xSampleSem);
  }
}

/**
 * @brief Tarea principal de control PID.
 * Se ejecuta cada 1 ms.
 */
void Control_Task(void *pvParameters) {
  TickType_t xLastWakeTime;
  const TickType_t xFrequency = pdMS_TO_TICKS(1); // Frecuencia: 1000 Hz

  xLastWakeTime = xTaskGetTickCount();

  for (;;) {
    currentPosition = Encoder_Read();

    error = setpoint - currentPosition;

    Up = KP * error;

    Ud = KD * (error - lastError);

    sumError += error;
    if (sumError > PID_EMAX)
      sumError = PID_EMAX;
    if (sumError < -PID_EMAX)
      sumError = -PID_EMAX;
    Ui = KI * sumError;

    lastError = error;

    double unsaturatedOutput = Up + Ui + Ud;

    if (unsaturatedOutput > PID_UMAX) {
      controlOutput = PID_UMAX;
    } else if (unsaturatedOutput < -PID_UMAX) {
      controlOutput = -PID_UMAX;
    } else {
      controlOutput = unsaturatedOutput;
    }

    if (controlOutput > DEAD_ZONE) {
      Motor_Control(MOTOR_FORWARD, (uint16_t)controlOutput);
    } else if (controlOutput < -DEAD_ZONE) {
      Motor_Control(MOTOR_BACKWARD, (uint16_t)(-controlOutput));
    } else {
      Motor_Control(MOTOR_STOP, 0);
    }
    vTaskDelayUntil(&xLastWakeTime, xFrequency);
  }
}

// --- El resto de tus funciones auxiliares permanecen igual ---

int32_t Encoder_Read(void) { return (int32_t)__HAL_TIM_GET_COUNTER(&htim2); }

// ... (Aquí irían tus otras funciones como Encoder_Reset, Encoder_GetState,
// etc. sin cambios) ...

void Motor_Control(uint8_t direction, uint16_t speed) {
  if (speed > 999)
    speed = 999;

  switch (direction) {
  case MOTOR_FORWARD:
    HAL_GPIO_WritePin(MOTOR_PORT, MOTOR_IN1_PIN, GPIO_PIN_SET);
    HAL_GPIO_WritePin(MOTOR_PORT, MOTOR_IN2_PIN, GPIO_PIN_RESET);
    break;

  case MOTOR_BACKWARD:
    HAL_GPIO_WritePin(MOTOR_PORT, MOTOR_IN1_PIN, GPIO_PIN_RESET);
    HAL_GPIO_WritePin(MOTOR_PORT, MOTOR_IN2_PIN, GPIO_PIN_SET);
    break;

  case MOTOR_STOP:
  default:
    HAL_GPIO_WritePin(MOTOR_PORT, MOTOR_IN1_PIN, GPIO_PIN_RESET);
    HAL_GPIO_WritePin(MOTOR_PORT, MOTOR_IN2_PIN, GPIO_PIN_RESET);
    speed = 0;
    break;
  }

  __HAL_TIM_SET_COMPARE(&htim4, TIM_CHANNEL_1, speed);
}

void vApplicationIdleHook(void) {
  char byteToSend;
  if (xQueueReceive(uart_Queue, &byteToSend, 0) == pdPASS) {
    HAL_UART_Transmit(&huart1, (uint8_t *)&byteToSend, 1, HAL_MAX_DELAY);
  }
}

void HAL_UART_RxCpltCallback(UART_HandleTypeDef *huart) {
  if (huart->Instance == USART1) {
    BaseType_t xHigherPriorityTaskWoken = pdFALSE;
    if (byteRec == '\n' || byteRec == '\r') {
      if (idx > 0) {
        bufIn[idx] = '\0';
        idx = 0;
        xSemaphoreGiveFromISR(xSemParse, &xHigherPriorityTaskWoken);
      }
    } else if (idx < sizeof(bufIn) - 1) {
      bufIn[idx++] = byteRec;
    }
    HAL_UART_Receive_IT(&huart1, &byteRec, 1);

    portYIELD_FROM_ISR(xHigherPriorityTaskWoken);
  }
}
