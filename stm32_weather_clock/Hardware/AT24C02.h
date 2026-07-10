#ifndef __AT24C02_H
#define __AT24C02_H

#include "stm32f10x.h"

#define AT24C02_ADDR        0xA0
#define AT24C02_PAGE_SIZE   8
#define AT24C02_MAX_SIZE    256

void AT24C02_Init(void);
void AT24C02_WriteByte(uint8_t addr, uint8_t data);
uint8_t AT24C02_ReadByte(uint8_t addr);
void AT24C02_WritePage(uint8_t addr, uint8_t *data, uint8_t len);
void AT24C02_ReadBuffer(uint8_t addr, uint8_t *data, uint8_t len);

#endif