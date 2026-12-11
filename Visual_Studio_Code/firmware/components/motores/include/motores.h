#pragma once
#include <stdbool.h>
#include <stdint.h>
void motores_init(void);
void motores_us(int us);
void motores_individuales_us(const int us[4]);
