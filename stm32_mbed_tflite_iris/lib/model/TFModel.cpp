#include "TFModel.h"

TFModel::TFModel() :
    resolver(),
    model(nullptr),
    interpreter(nullptr),
    input_tensor(nullptr),
    output_tensor(nullptr) {
}

TfLiteStatus TFModel::init() {
    model = tflite::GetModel(iris_model_tflite);
    if (model->version() != TFLITE_SCHEMA_VERSION) {
        printf("Model provided is schema version %ld not equal "
               "to supported version %d.\n",
               model->version(), TFLITE_SCHEMA_VERSION);
        return kTfLiteError;
    }

    // Add necessary operators to the resolver
    resolver.AddFullyConnected();
    resolver.AddRelu();
    resolver.AddSoftmax();

    interpreter = new tflite::MicroInterpreter(
        model, resolver, tensor_arena, kTensorArenaSize);

    TfLiteStatus allocate_status = interpreter->AllocateTensors();
    if (allocate_status != kTfLiteOk) {
        printf("AllocateTensors() failed.\n");
        return allocate_status;
    }

    input_tensor = interpreter->input(0);
    output_tensor = interpreter->output(0);

    return kTfLiteOk;
}

TfLiteStatus TFModel::predict(float* input, float* output) {
    for (size_t i = 0; i < input_tensor->bytes / sizeof(float); ++i) {
        input_tensor->data.f[i] = input[i];
    }

    TfLiteStatus invoke_status = interpreter->Invoke();
    if (invoke_status != kTfLiteOk) {
        printf("Invoke() failed.\n");
        return invoke_status;
    }

    for (size_t i = 0; i < output_tensor->bytes / sizeof(float); ++i) {
        output[i] = output_tensor->data.f[i];
    }

    return kTfLiteOk;
}
