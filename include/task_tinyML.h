#ifndef TASK_TINYML_H
#define TASK_TINYML_H

#include <Arduino.h>

#include "trained_model.h"
#include "global.h"

#include <TensorFlowLite_ESP32.h>
#include "tensorflow/lite/micro/all_ops_resolver.h"
#include "tensorflow/lite/micro/micro_error_reporter.h"
#include "tensorflow/lite/micro/micro_interpreter.h"
#include "tensorflow/lite/micro/system_setup.h"
#include "tensorflow/lite/schema/schema_generated.h"

void setupTinyML();
void taskTinyML(void *pvParameters);


#endif // TASK_TINYML_H