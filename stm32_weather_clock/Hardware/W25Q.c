#include "W25Q.h"

static uint8_t W25Q_SPI_SendByte(uint8_t data)
{
    while(SPI_I2S_GetFlagStatus(SPI1, SPI_I2S_FLAG_TXE) == RESET);
    SPI_I2S_SendData(SPI1, data);
    while(SPI_I2S_GetFlagStatus(SPI1, SPI_I2S_FLAG_RXNE) == RESET);
    return SPI_I2S_ReceiveData(SPI1);
}

void W25Q_Init(void)
{
    GPIO_InitTypeDef GPIO_InitStructure;
    SPI_InitTypeDef SPI_InitStructure;

    RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOA | RCC_APB2Periph_SPI1, ENABLE);

    GPIO_InitStructure.GPIO_Pin = W25Q_SCK_PIN | W25Q_MOSI_PIN;
    GPIO_InitStructure.GPIO_Mode = GPIO_Mode_AF_PP;
    GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;
    GPIO_Init(W25Q_SCK_PORT, &GPIO_InitStructure);

    GPIO_InitStructure.GPIO_Pin = W25Q_MISO_PIN;
    GPIO_InitStructure.GPIO_Mode = GPIO_Mode_IN_FLOATING;
    GPIO_Init(W25Q_MISO_PORT, &GPIO_InitStructure);

    GPIO_InitStructure.GPIO_Pin = W25Q_CS_PIN;
    GPIO_InitStructure.GPIO_Mode = GPIO_Mode_Out_PP;
    GPIO_Init(W25Q_CS_PORT, &GPIO_InitStructure);

    W25Q_CS_SET;

    SPI_DeInit(SPI1);

    SPI_InitStructure.SPI_Direction = SPI_Direction_2Lines_FullDuplex;
    SPI_InitStructure.SPI_Mode = SPI_Mode_Master;
    SPI_InitStructure.SPI_DataSize = SPI_DataSize_8b;
    SPI_InitStructure.SPI_CPOL = SPI_CPOL_High;
    SPI_InitStructure.SPI_CPHA = SPI_CPHA_2Edge;
    SPI_InitStructure.SPI_NSS = SPI_NSS_Soft;
    SPI_InitStructure.SPI_BaudRatePrescaler = SPI_BaudRatePrescaler_4;
    SPI_InitStructure.SPI_FirstBit = SPI_FirstBit_MSB;
    SPI_InitStructure.SPI_CRCPolynomial = 7;
    SPI_Init(SPI1, &SPI_InitStructure);

    SPI_Cmd(SPI1, ENABLE);
}

void W25Q_WriteEnable(void)
{
    W25Q_CS_CLR;
    W25Q_SPI_SendByte(W25Q_CMD_WREN);
    W25Q_CS_SET;
}

void W25Q_WriteDisable(void)
{
    W25Q_CS_CLR;
    W25Q_SPI_SendByte(W25Q_CMD_WRDI);
    W25Q_CS_SET;
}

uint16_t W25Q_ReadID(void)
{
    uint16_t id;

    W25Q_CS_CLR;
    W25Q_SPI_SendByte(W25Q_CMD_RDID);
    W25Q_SPI_SendByte(0x00);
    W25Q_SPI_SendByte(0x00);
    W25Q_SPI_SendByte(0x00);
    id = W25Q_SPI_SendByte(0xFF) << 8;
    id |= W25Q_SPI_SendByte(0xFF);
    W25Q_CS_SET;

    return id;
}

uint8_t W25Q_ReadStatusReg(void)
{
    uint8_t status;

    W25Q_CS_CLR;
    W25Q_SPI_SendByte(W25Q_CMD_RDSR);
    status = W25Q_SPI_SendByte(0xFF);
    W25Q_CS_SET;

    return status;
}

void W25Q_WriteStatusReg(uint8_t data)
{
    W25Q_WriteEnable();
    W25Q_CS_CLR;
    W25Q_SPI_SendByte(W25Q_CMD_WRSR);
    W25Q_SPI_SendByte(data);
    W25Q_CS_SET;
}

void W25Q_Read(uint32_t addr, uint8_t *data, uint32_t len)
{
    uint32_t i;

    W25Q_CS_CLR;
    W25Q_SPI_SendByte(W25Q_CMD_READ);
    W25Q_SPI_SendByte((addr >> 16) & 0xFF);
    W25Q_SPI_SendByte((addr >> 8) & 0xFF);
    W25Q_SPI_SendByte(addr & 0xFF);
    for(i = 0; i < len; i++)
    {
        data[i] = W25Q_SPI_SendByte(0xFF);
    }
    W25Q_CS_SET;
}

void W25Q_FastRead(uint32_t addr, uint8_t *data, uint32_t len)
{
    uint32_t i;

    W25Q_CS_CLR;
    W25Q_SPI_SendByte(W25Q_CMD_FAST_READ);
    W25Q_SPI_SendByte((addr >> 16) & 0xFF);
    W25Q_SPI_SendByte((addr >> 8) & 0xFF);
    W25Q_SPI_SendByte(addr & 0xFF);
    W25Q_SPI_SendByte(0xFF);
    for(i = 0; i < len; i++)
    {
        data[i] = W25Q_SPI_SendByte(0xFF);
    }
    W25Q_CS_SET;
}

void W25Q_PageProgram(uint32_t addr, uint8_t *data, uint32_t len)
{
    uint32_t i;

    W25Q_WriteEnable();
    W25Q_CS_CLR;
    W25Q_SPI_SendByte(W25Q_CMD_PP);
    W25Q_SPI_SendByte((addr >> 16) & 0xFF);
    W25Q_SPI_SendByte((addr >> 8) & 0xFF);
    W25Q_SPI_SendByte(addr & 0xFF);
    for(i = 0; i < len; i++)
    {
        W25Q_SPI_SendByte(data[i]);
    }
    W25Q_CS_SET;
    W25Q_WaitBusy();
}

void W25Q_SectorErase(uint32_t addr)
{
    W25Q_WriteEnable();
    W25Q_CS_CLR;
    W25Q_SPI_SendByte(W25Q_CMD_SE);
    W25Q_SPI_SendByte((addr >> 16) & 0xFF);
    W25Q_SPI_SendByte((addr >> 8) & 0xFF);
    W25Q_SPI_SendByte(addr & 0xFF);
    W25Q_CS_SET;
    W25Q_WaitBusy();
}

void W25Q_BlockErase(uint32_t addr)
{
    W25Q_WriteEnable();
    W25Q_CS_CLR;
    W25Q_SPI_SendByte(W25Q_CMD_BE);
    W25Q_SPI_SendByte((addr >> 16) & 0xFF);
    W25Q_SPI_SendByte((addr >> 8) & 0xFF);
    W25Q_SPI_SendByte(addr & 0xFF);
    W25Q_CS_SET;
    W25Q_WaitBusy();
}

void W25Q_ChipErase(void)
{
    W25Q_WriteEnable();
    W25Q_CS_CLR;
    W25Q_SPI_SendByte(W25Q_CMD_CE);
    W25Q_CS_SET;
    W25Q_WaitBusy();
}

void W25Q_WaitBusy(void)
{
    while((W25Q_ReadStatusReg() & 0x01) == 0x01);
}