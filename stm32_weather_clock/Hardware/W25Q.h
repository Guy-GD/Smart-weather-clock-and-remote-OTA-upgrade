#ifndef __W25Q_H
#define __W25Q_H

#include "stm32f10x.h"

#define W25Q_CS_PORT        GPIOA
#define W25Q_CS_PIN         GPIO_Pin_4
#define W25Q_SCK_PORT       GPIOA
#define W25Q_SCK_PIN        GPIO_Pin_5
#define W25Q_MISO_PORT      GPIOA
#define W25Q_MISO_PIN       GPIO_Pin_6
#define W25Q_MOSI_PORT      GPIOA
#define W25Q_MOSI_PIN       GPIO_Pin_7

#define W25Q_CS_SET         GPIO_SetBits(W25Q_CS_PORT, W25Q_CS_PIN)
#define W25Q_CS_CLR         GPIO_ResetBits(W25Q_CS_PORT, W25Q_CS_PIN)

#define W25Q_CMD_WREN       0x06
#define W25Q_CMD_WRDI       0x04
#define W25Q_CMD_RDID       0x90
#define W25Q_CMD_RDSR       0x05
#define W25Q_CMD_WRSR       0x01
#define W25Q_CMD_READ       0x03
#define W25Q_CMD_FAST_READ  0x0B
#define W25Q_CMD_PP         0x02
#define W25Q_CMD_SE         0x20
#define W25Q_CMD_BE         0xD8
#define W25Q_CMD_CE         0x60
#define W25Q_CMD_PWD        0xB9
#define W25Q_CMD_RDP        0xAB

void W25Q_Init(void);
void W25Q_WriteEnable(void);
void W25Q_WriteDisable(void);
uint16_t W25Q_ReadID(void);
uint8_t W25Q_ReadStatusReg(void);
void W25Q_WriteStatusReg(uint8_t data);
void W25Q_Read(uint32_t addr, uint8_t *data, uint32_t len);
void W25Q_FastRead(uint32_t addr, uint8_t *data, uint32_t len);
void W25Q_PageProgram(uint32_t addr, uint8_t *data, uint32_t len);
void W25Q_SectorErase(uint32_t addr);
void W25Q_BlockErase(uint32_t addr);
void W25Q_ChipErase(void);
void W25Q_WaitBusy(void);

#endif