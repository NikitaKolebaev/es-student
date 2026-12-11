#pragma once
#include <stdint.h>

#define DEVICE_NAME "es-cmd-usb"
#define FIRMWARE_VERSION "1.0.0"

#define DEVICE_PROJECT "231-firmware-template"
#define DEVICE_REPO "https://github.com/NikitaKolebaev/es-student"

#ifndef DEVICE_BOARD
#define DEVICE_BOARD "VPO Nikita"
#endif

// 16 шестнадцатеричных цифр и нулевой символ
#define DEVICE_SERIAL_SIZE 17

typedef struct {
    const char *board;                 // тип платы
    char serial[DEVICE_SERIAL_SIZE];   // серийный номер платы
    uint32_t manufacturer;             // CHIP_ID: производитель
    uint32_t part;                     // CHIP_ID: изделие
    uint32_t revision;                 // CHIP_ID: ревизия
    const char *sdk_version;           // версия Pico SDK
} device_info_t;

// Заполняет info сведениями о плате и кристалле. Ничего не печатает.
void device_get_info(device_info_t *info);