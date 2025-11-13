#include "mbed.h"
#include "TFModel.h"

/// @brief Sample input data for RunSample command
float input[5][4] = {
    { 0.310997534f, -0.592373012f,  0.535408562f,  0.000877548f },
    { -0.173673948f,  1.709594650f, -1.169714250f, -1.183812110f },
    { 2.249683460f, -1.052766540f,  1.785831950f,  1.448831580f },
    { 0.189829664f, -0.362176246f,  0.421733708f,  0.395774101f },
    { 1.159172630f, -0.592373012f,  0.592245988f,  0.264141916f }
};

/// @brief Shared data structure for communication between threads
struct Prediction
{
    EventFlags event_flags;
    Mutex mutex;
    char command[60];
};
Prediction data;

// TensorFlow Lite model instance
TFModel model;

// Normalised values
const float mean[4] = {5.84333333f, 3.05733333f, 3.758f, 1.19933333f};
const float std_dev[4] = {0.82530129f, 0.43441097f, 1.75940407f, 0.75969263f};

// Hardware
BufferedSerial uart(PA_2, PA_3, 115200);
DigitalOut led(LED1);

/// @brief Find the index of the maximum value in an array
/// @param array Array of float values
/// @param length Length of the array
/// @return Maximum value index
uint8_t argmax(float* array, uint8_t length) {
    uint8_t max_index = 0;
    float max_value = array[0];
    for (uint8_t i = 1; i < length; ++i) {
        if (array[i] > max_value) {
            max_value = array[i];
            max_index = i;
        }
    }
    return max_index;
}

/// @brief Normalize input data
/// @param array Array of float values to normalize
void normalize_input(float* array) {
    for (uint8_t i = 0; i < 4; i++) {
        array[i] = (array[i] - mean[i]) / std_dev[i];
    }
}

/// @brief Receive task
void receive_task(void){
    // Buffer to hold incoming UART data
    char rx_buffer[256];
    uint32_t rx_buffer_pos = 0; 
    printf("Receiver started\n");

    while (true){
        char c;
        // Read a character from UART, checking if data was received
        if (uart.read(&c, 1) > 0)
        {
            if (c == '\n' || c == '\r')
            {
                if (rx_buffer_pos > 0)
                {
                    rx_buffer[rx_buffer_pos] = '\0';

                    // If command contains Predict or RunSample
                    bool found_command = false;
                    if (strstr(rx_buffer, "RunSample") != NULL)
                    {
                        found_command = true;
                    }
                    else if (strstr(rx_buffer, "Predict") != NULL)
                    {
                        found_command = true;
                    }

                    if (found_command)
                    {
                        // Safely update the shared data
                        data.mutex.lock();
                        strcpy(data.command, rx_buffer);
                        data.mutex.unlock();

                        // Signal the processing task to run
                        data.event_flags.set(0x1);
                    }
                    else
                    {
                        printf("Error()\n");
                    }
                }
                rx_buffer_pos = 0; // Reset buffer
            }
            else
            {
                // Store character in buffer if space allows
                if (rx_buffer_pos < sizeof(rx_buffer) - 1)
                {
                    rx_buffer[rx_buffer_pos++] = c;
                }
            }
        }
    }
}

/// @brief Processing task
void process_task(void)
{
    printf("Processor started\n");
    while (true){
        data.event_flags.wait_all(0x1);

        char local_command[60];
        // Safely copy the shared data
        data.mutex.lock();
        strcpy(local_command, data.command);
        data.mutex.unlock();
        
        // Check which command was received
        if (strstr(local_command, "RunSample") != NULL)
        {
            // Run sample prediction
            float output[3];
            printf("[");
            for (int i = 0; i < 5; i++)
            {
                memset(output, 0, sizeof(output));
                TfLiteStatus status = model.predict(input[i], output);
                if (status != kTfLiteOk)
                {
                    // Handle prediction error
                    printf("RunSample(error,%d)\n", i);
                    continue;
                }
                // use argmax to determine the predicted class
                int predicted_class = argmax(output, 3);
                printf("%d ", predicted_class);
            }
            printf("]\n");
        }
        else if (strstr(local_command, "Predict") != NULL)
        {
            // Parse the four float values from the command
            float v1, v2, v3, v4;
            if (sscanf(local_command, "Predict(%f,%f,%f,%f)", &v1, &v2, &v3, &v4) == 4)
            {
                float input_data[4] = {v1, v2, v3, v4};
                float output[3];
                normalize_input(input_data);
                TfLiteStatus status = model.predict(input_data, output);
                if (status != kTfLiteOk)
                {
                    // Handle prediction error
                    printf("Predict(error,0)\n");
                }
                else
                {
                    // use argmax to determine the predicted class
                    int predicted_class = argmax(output, 3);
                    printf("Predict(okay,%d)\n", predicted_class);
                }
            }
            else
            {
                printf("Predict(error,0)\n");
            }
        }
    }
}

/// @brief Main function
int main(void){
    TfLiteStatus status = model.init();
    if (status != kTfLiteOk) {
        // Handle initialization error
        printf("Model initialization failed\n");
        while (1);
    }

    // Start the receive and process tasks
    Thread receiver_thread;
    Thread process_thread;
    receiver_thread.start(receive_task);
    process_thread.start(process_task);

    while(1) {
        led = !led;
        ThisThread::sleep_for(500ms);
    }

    return 0;
}