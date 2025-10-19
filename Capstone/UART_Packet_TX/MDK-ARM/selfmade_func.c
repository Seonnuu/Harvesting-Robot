#include "selfmade_func.h"


void my_print(UART_HandleTypeDef *huart, const char *msg){
  HAL_UART_Transmit(huart, (uint8_t*)msg, strlen(msg), HAL_MAX_DELAY);
}
