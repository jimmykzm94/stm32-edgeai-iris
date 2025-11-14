# STM32 Edge AI on Iris dataset

## Description
This demonstrates running a TensorFlow Lite Micro model for the Iris dataset on
an STM32 NUCLEO-F446RE board and includes a macOS SwiftUI app for sending/receiving
features and visualizing predictions. It contains:

- `stm32_mbed_tflite_iris` - microcontroller firmware with TensorFlow Lite Micro (TF-Lite Micro) and optional
	CMSIS-NN optimized kernels for Cortex-M4
- `train/iris_tensorflow.ipynb` training notebook used to train, export the model & parameters and samples to run inference
- `app/IrisPrediction` - SwiftUI host app that communicates with the board over serial

This project is served as a reference for building and deploying tiny ML models on STM32
devices and integrating them with a macOS host application for data collection and
visualization.

## Tools that I used...
- Python 3.12.8 (run as virtual env)
- VS Code (PlatformIO & C/C++ extensions, Jupyter notebook)
- STM32 NUCLEO-F446RE board
- XCode
- Docker

## TF Lite Micro
Repo: https://github.com/tensorflow/tflite-micro

There are currently no official documents available for this setup, aside from various online tutorials used to get started.

This repository has only a main branch to get me started and it lacks structured version control for releases. Since the architecture may change frequently, cloning and building directly on the host system or a virtual machine is not ideal. Instead, the build process is done inside a Docker container.

To build for the NUCLEO-F446RE, run the following command inside the container:

```sh
make -f tensorflow/lite/micro/tools/make/Makefile \
TARGET=cortex_m_generic \
TARGET_ARCH=cortex-m4+fp \
OPTIMIZED_KERNEL_DIR=cmsis_nn \
microlite
```

After the build completes, the generated files can be copied from the container to the host machine using `docker cp CONTAINER_NAME:DIR HOST_DIR`.

eg. `docker cp tflite_build:/app/tflite-micro/tflm_tree lib/tflm_tree`

Update `platform.ini` to include TFLM library paths.

**Notes:** Please ensure that floating-point support is enabled in PlatformIO Mbed project to use the stdio library for floating-point operations.

The complete docker setup for TFLM is done separately, here:
https://github.com/jimmykzm94/docker-playground/tree/main/6%20tflite%20build

## Demo
Inferencing from console:
![IrisPredictionConsole.png](IrisPredictionConsole.png)

Inferencing from desktop app:
![IrisPredictionApp.png](IrisPredictionApp.png)

## Keywords
![C/C++](https://img.shields.io/badge/Language-C\/C++-blue)
![python](https://img.shields.io/badge/Language-python-306998)
![swift](https://img.shields.io/badge/Language-swift-red)
![Docker](https://img.shields.io/badge/Container-Docker-1D63ED)
![PlatformIO](https://shields.io/badge/PlatformIO-E37B0D?style=flat&logo=platformio&logoColor=white)
![Mbed](https://shields.io/badge/Arm-Mbed-0091BD)
![Jupyter](https://img.shields.io/badge/Jupyter%20Notebook-F37626?style=flat-square&logo=jupyter&logoColor=white)
![Tensorflow](https://img.shields.io/badge/TensorFlow-FF6F00?style=plastic&logo=tensorflow&logoColor=white)
![sklearn](https://img.shields.io/badge/scikit--learn-F7931E?style=flat-square&logo=scikit-learn&logoColor=white)
![MachineLearning](https://img.shields.io/badge/MachineLearning-green)
![EdgeAI](https://img.shields.io/badge/EdgeAI-green)