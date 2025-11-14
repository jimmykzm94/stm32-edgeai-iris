#include "TFModel.h"

// Normalised values
const float iris_mean[4] = {5.84333333f, 3.05733333f, 3.758f, 1.19933333f};
const float iris_std_dev[4] = {0.82530129f, 0.43441097f, 1.75940407f, 0.75969263f};

/// @brief Find the index of the maximum value in an array
/// @param array Array of float values
/// @param length Length of the array
/// @return Maximum value index
uint8_t argmax(float *array, uint8_t length)
{
    uint8_t max_index = 0;
    float max_value = array[0];
    for (uint8_t i = 1; i < length; ++i)
    {
        if (array[i] > max_value)
        {
            max_value = array[i];
            max_index = i;
        }
    }
    return max_index;
}

/// @brief Normalize input data
/// @param array Array of float values to normalize
void normalize_input(const float *input, float *normalized_input)
{
    for (uint8_t i = 0; i < 4; i++)
    {
        normalized_input[i] = (input[i] - iris_mean[i]) / iris_std_dev[i];
    }
}

TFModel::TFModel() : resolver(),
                     model(nullptr),
                     interpreter(nullptr),
                     input_tensor(nullptr),
                     output_tensor(nullptr)
{
}

TfLiteStatus TFModel::init()
{
    model = tflite::GetModel(iris_model_tflite);
    if (model->version() != TFLITE_SCHEMA_VERSION)
    {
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
    if (allocate_status != kTfLiteOk)
    {
        printf("AllocateTensors() failed.\n");
        return allocate_status;
    }

    input_tensor = interpreter->input(0);
    output_tensor = interpreter->output(0);

    return kTfLiteOk;
}

TfLiteStatus TFModel::predict(const float *input, uint8_t *output)
{
    float normalized_input[4];
    float prediction_output[3];

    // Normalize input data
    normalize_input(input, normalized_input);

    for (size_t i = 0; i < input_tensor->bytes / sizeof(float); ++i)
    {
        input_tensor->data.f[i] = normalized_input[i];
    }

    TfLiteStatus invoke_status = interpreter->Invoke();
    if (invoke_status != kTfLiteOk)
    {
        printf("Invoke() failed.\n");
        return invoke_status;
    }

    for (size_t i = 0; i < output_tensor->bytes / sizeof(float); ++i)
    {
        prediction_output[i] = output_tensor->data.f[i];
    }

    // Argmax
    *output = argmax(prediction_output, output_tensor->bytes / sizeof(float));

    return kTfLiteOk;
}
