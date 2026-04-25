#include "task_led.h"

void TaskLEDControl(void *pvParameters) {
  pinMode(GPIO_NUM_48, OUTPUT); // Initialize LED pin
  while(1) {
      digitalWrite(GPIO_NUM_48, HIGH); // Turn ON LED
      vTaskDelay(2000); // Delay for 2 seconds
      digitalWrite(GPIO_NUM_48, LOW); // Turn OFF LED
      vTaskDelay(2000);
  }
}
