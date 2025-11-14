#include "mbed.h"
#include "TFModel.h"

/// @brief Sample input data for RunSample command
float input[5][4] = {
    {6.1f, 2.8f, 4.7f, 1.2f},
    {5.7f, 3.8f, 1.7f, 0.3f},
    {7.7f, 2.6f, 6.9f, 2.3f},
    {6.0f, 2.9f, 4.5f, 1.5f},
    {6.8f, 2.8f, 4.8f, 1.4f}};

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

// Hardware
BufferedSerial uart(PA_2, PA_3, 115200);
DigitalOut led(LED1);

/// @brief Receive task
void receive_task(void)
{
    // Buffer to hold incoming UART data
    char rx_buffer[256];
    uint32_t rx_buffer_pos = 0;
    printf("Receiver started\n");

    while (true)
    {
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
    while (true)
    {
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
            uint8_t output;
            printf("[");
            for (int i = 0; i < 5; i++)
            {
                TfLiteStatus status = model.predict(input[i], &output);
                if (status != kTfLiteOk)
                {
                    // Handle prediction error
                    printf("RunSample(error,%d)\n", i);
                    continue;
                }
                printf("%d ", output);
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
                uint8_t output;
                TfLiteStatus status = model.predict(input_data, &output);
                if (status != kTfLiteOk)
                {
                    printf("Predict(error,0)\n");
                }
                else
                {
                    printf("Predict(okay,%d)\n", output);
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
int main(void)
{
    TfLiteStatus status = model.init();
    if (status != kTfLiteOk)
    {
        // Handle initialization error
        printf("Model initialization failed\n");
        while (1);
    }

    // Start the receive and process tasks
    Thread receiver_thread;
    Thread process_thread;
    receiver_thread.start(receive_task);
    process_thread.start(process_task);

    while (1)
{
        led = !led;
        ThisThread::sleep_for(500ms);
    }

    return 0;
}