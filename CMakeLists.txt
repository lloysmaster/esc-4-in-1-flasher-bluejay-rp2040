# == DO NOT EDIT THE FOLLOWING LINES for the Raspberry Pi Pico VS Code Extension to work ==
if(WIN32)
    set(USERHOME $ENV{USERPROFILE})
else()
    set(USERHOME $ENV{HOME})
endif()
set(sdkVersion 2.3.1)
set(toolchainVersion 15_2_Rel1)
set(picotoolVersion 2.3.1)
set(picoVscode ${USERHOME}/.pico-sdk/cmake/pico-vscode.cmake)
if (EXISTS ${picoVscode})
    include(${picoVscode})
endif()
# ====================================================================================
set(PICO_BOARD pico CACHE STRING "Board type")

cmake_minimum_required(VERSION 3.13)

include(pico_sdk_import.cmake)
project(esc4in1_programmer C CXX ASM)
set(CMAKE_C_STANDARD 11)

if(PICO_SDK_VERSION_STRING VERSION_LESS "2.0.0")
    message(FATAL_ERROR "Se necesita pico-sdk 2.0.0 o superior")
endif()

pico_sdk_init()

add_executable(esc4in1_programmer
    src/main.c
    src/msp.c
    src/four_way.c
    src/blheli_boot.c
    src/esc_bus.c
    src/hal_pico.c
)
target_include_directories(esc4in1_programmer PRIVATE ${CMAKE_CURRENT_LIST_DIR} src)

# Permite elegir pines sin editar config.h: cmake -DMOTOR1_PIN=10 ...
# (cmake recuerda estos valores en la carpeta build)
foreach(opt MOTOR_COUNT MOTOR1_PIN MOTOR2_PIN MOTOR3_PIN MOTOR4_PIN LED_PIN)
    if(DEFINED ${opt})
        target_compile_definitions(esc4in1_programmer PRIVATE ${opt}=${${opt}})
    endif()
endforeach()

target_link_libraries(esc4in1_programmer pico_stdlib pico_multicore pico_unique_id hardware_gpio)
pico_enable_stdio_usb(esc4in1_programmer 1)
pico_enable_stdio_uart(esc4in1_programmer 0)
pico_add_extra_outputs(esc4in1_programmer)
