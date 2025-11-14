#ifndef TFMODEL_H
#define TFMODEL_H

#include "tensorflow/lite/micro/system_setup.h"
#include "tensorflow/lite/micro/micro_interpreter.h"
#include "tensorflow/lite/schema/schema_generated.h"
#include "tensorflow/lite/micro/micro_mutable_op_resolver.h"

#include "iris_model.h"

class TFModel
{
public:
    TFModel();
    TfLiteStatus init();
    TfLiteStatus predict(const float *input, uint8_t *output);

private:
    tflite::MicroMutableOpResolver<5> resolver; // Adjust the number based
    const tflite::Model *model;
    tflite::MicroInterpreter *interpreter;
    TfLiteTensor *input_tensor;
    TfLiteTensor *output_tensor;

    static const int kTensorArenaSize = 3 * 1024;
    uint8_t tensor_arena[kTensorArenaSize];
};

#endif // TFMODEL_H
