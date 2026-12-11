#pragma once
#include <stdint.h>

#define DEVICE_NAME "es-cmd-usb"
#define FIRMWARE_VERSION "1.0.0"

#define DEVICE_PROJECT "231-firmware-template"
#define DEVICE_REPO "https://github.com/NikitaKolebaev/es-student"

#ifndef DEVICE_BOARD
#define DEVICE_BOARD "VPO Nikita"
#endif

void device_info(void);
