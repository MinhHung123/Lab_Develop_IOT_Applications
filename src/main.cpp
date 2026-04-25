#define SDA_PIN 11
#define SCL_PIN 12

#include <Arduino.h>
#include "task_led.h"
#include "task_temp_humid.h"
#include "task_coreIOT.h"
#include "mainServer.h"
#include "global.h"
#include "task_coreIOT.h"
#include "task_neo_led.h"
#include "task_tinyML.h"

void setup() {
  // put your setup code here, to run once:
  Serial.begin(115200);
  Wire.begin(SDA_PIN, SCL_PIN);
  setupSTAMode(); // Set up WiFi connection

  //xTaskCreate(TaskNEOLED, "NEOLED Task", 2048, NULL, 1, NULL);
  xTaskCreate(task_temp_humid, "TempHumidTask", 4096, NULL, 1, NULL);
  xTaskCreate(TaskLEDControl, "LED Control", 2048, NULL, 2, NULL);
  xTaskCreate(TaskCoreIOT, "CoreIOT Task", 4096, NULL, 3, NULL);
  xTaskCreate(taskTinyML, "TinyML Task", 4096, NULL, 4, NULL);
}

void loop() {
  // Serial.println("Hello Custom Board");
  // delay(1000);
}