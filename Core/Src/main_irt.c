#include <main.h>

extern UART_HandleTypeDef huart1;
extern uint8_t byteRec;

void USART1_IRQHandler(void) {
  if(USART1->SR & USART_SR_RXNE) {  // Si hay un byte recibido
    byteRec = (uint8_t)(USART1->DR & 0xFF);  // Lee el byte
    HAL_UART_RxCpltCallback(&huart1);  // Llama al callback directamente
  }
}
