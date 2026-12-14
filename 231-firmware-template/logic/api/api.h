#pragma once

#include "stdio-text-protocol/stdio-text-protocol.h"

// Выполняет команду, принятую протоколом, и печатает ответ
void api_handle(const command_t *command);