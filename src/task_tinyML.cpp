#include "task_tinyML.h"

// Globals, for the convenience of one-shot setup.
namespace
{
    tflite::ErrorReporter *error_reporter = nullptr;
    const tflite::Model *model = nullptr;
    tflite::MicroInterpreter *interpreter = nullptr;
    TfLiteTensor *input = nullptr;
    TfLiteTensor *output = nullptr;
    constexpr int kTensorArenaSize = 8 * 1024; // Adjust size based on your model
    uint8_t tensor_arena[kTensorArenaSize];
} // namespace


void setupTinyML() {
    // Set up logging (optional)
    Serial.println("Setting up TinyML...");
    static tflite::MicroErrorReporter micro_error_reporter;
    error_reporter = &micro_error_reporter;

    // Load the model
    model = tflite::GetModel(trained_model);
    if (model->version() != TFLITE_SCHEMA_VERSION) {
        error_reporter->Report("Model provided is schema version %d not equal to supported version %d.",
                               model->version(), TFLITE_SCHEMA_VERSION);
        return;
    }

    // Set up the interpreter
    static tflite::AllOpsResolver resolver;
    static tflite::MicroInterpreter static_interpreter(model, resolver, tensor_arena, kTensorArenaSize, error_reporter);
    interpreter = &static_interpreter;

    // Allocate memory for tensors
    if (interpreter->AllocateTensors() != kTfLiteOk) {
        error_reporter->Report("AllocateTensors() failed");
        return;
    }

    // Get pointers to the input and output tensors
    input = interpreter->input(0);
    output = interpreter->output(0);

    Serial.println("TinyML setup complete.");
}

void taskTinyML(void *pvParameters) {

    setupTinyML();

    while (1) {
        // Prepare input data (replace with actual sensor data)
        input->data.f[0] = glob_temperature; // Example: using global temperature variable
        input->data.f[1] = glob_humidity;    // Example: using global humidity variable

        // Run inference
        if (interpreter->Invoke() != kTfLiteOk) {
            error_reporter->Report("Invoke failed");
            continue;
        }

        // Process output (replace with actual processing logic)
        float result = output->data.f[0]; // Assuming output is a single float
    Serial.println("Inference result: " + String(result, 2));

        vTaskDelay(5000); // Delay for 5 seconds before next inference
    }
}