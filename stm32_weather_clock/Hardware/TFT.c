#include "TFT.h"
#include "Delay.h"

static void LCD_WriteByte(uint8_t data)
{
    uint8_t i;
    for(i = 0; i < 8; i++)
    {
        LCD_SCL_CLR;
        if(data & 0x80)
        {
            LCD_SDA_SET;
        }
        else
        {
            LCD_SDA_CLR;
        }
        LCD_SCL_SET;
        data <<= 1;
    }
}

void LCD_WriteCommand(uint8_t cmd)
{
    LCD_CS_CLR;
    LCD_DC_CLR;
    LCD_WriteByte(cmd);
    LCD_CS_SET;
}

void LCD_WriteData(uint8_t data)
{
    LCD_CS_CLR;
    LCD_DC_SET;
    LCD_WriteByte(data);
    LCD_CS_SET;
}

void ST7735_INITIAL()
{
    GPIO_InitTypeDef GPIO_InitStructure;

    RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOB, ENABLE);

    GPIO_InitStructure.GPIO_Pin = LCD_SCL | LCD_SDA | LCD_RES | LCD_DC | LCD_CS | LCD_BLK;
    GPIO_InitStructure.GPIO_Mode = GPIO_Mode_Out_PP;
    GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;
    GPIO_Init(GPIOB, &GPIO_InitStructure);

    LCD_BLK_SET;

    LCD_RES_SET;
    Delay_ms(1);
    LCD_RES_CLR;
    Delay_ms(1);
    LCD_RES_SET;
    Delay_ms(120);

    LCD_WriteCommand(0x11);
    Delay_ms(120);

    LCD_WriteCommand(0xB1);
    LCD_WriteData(0x05);
    LCD_WriteData(0x3C);
    LCD_WriteData(0x3C);
    LCD_WriteCommand(0xB2);
    LCD_WriteData(0x05);
    LCD_WriteData(0x3C);
    LCD_WriteData(0x3C);
    LCD_WriteCommand(0xB3);
    LCD_WriteData(0x05);
    LCD_WriteData(0x3C);
    LCD_WriteData(0x3C);
    LCD_WriteData(0x05);
    LCD_WriteData(0x3C);
    LCD_WriteData(0x3C);

    LCD_WriteCommand(0xB4);
    LCD_WriteData(0x03);

    LCD_WriteCommand(0xC0);
    LCD_WriteData(0x28);
    LCD_WriteData(0x08);
    LCD_WriteData(0x04);
    LCD_WriteCommand(0xC1);
    LCD_WriteData(0xC0);
    LCD_WriteCommand(0xC2);
    LCD_WriteData(0x0D);
    LCD_WriteData(0x00);
    LCD_WriteCommand(0xC3);
    LCD_WriteData(0x8D);
    LCD_WriteData(0x2A);
    LCD_WriteCommand(0xC4);
    LCD_WriteData(0x8D);
    LCD_WriteData(0xEE);

    LCD_WriteCommand(0xC5);
    LCD_WriteData(0x1A);

    LCD_WriteCommand(0x36);
    LCD_WriteData(0xC0);

    LCD_WriteCommand(0xE0);
    LCD_WriteData(0x04);
    LCD_WriteData(0x22);
    LCD_WriteData(0x07);
    LCD_WriteData(0x0A);
    LCD_WriteData(0x2E);
    LCD_WriteData(0x30);
    LCD_WriteData(0x25);
    LCD_WriteData(0x2A);
    LCD_WriteData(0x28);
    LCD_WriteData(0x26);
    LCD_WriteData(0x2E);
    LCD_WriteData(0x3A);
    LCD_WriteData(0x00);
    LCD_WriteData(0x01);
    LCD_WriteData(0x03);
    LCD_WriteData(0x13);
    LCD_WriteCommand(0xE1);
    LCD_WriteData(0x04);
    LCD_WriteData(0x16);
    LCD_WriteData(0x06);
    LCD_WriteData(0x0D);
    LCD_WriteData(0x2D);
    LCD_WriteData(0x26);
    LCD_WriteData(0x23);
    LCD_WriteData(0x27);
    LCD_WriteData(0x27);
    LCD_WriteData(0x25);
    LCD_WriteData(0x2D);
    LCD_WriteData(0x3B);
    LCD_WriteData(0x00);
    LCD_WriteData(0x01);
    LCD_WriteData(0x04);
    LCD_WriteData(0x13);

    LCD_WriteCommand(0x3A);
    LCD_WriteData(0x05);
    LCD_WriteCommand(0x29);
}

void LCDTurnOnDisplay(void)
{
    LCD_WriteCommand(0x29);
}

void LCDTurnOffDisplay(void)
{
    LCD_WriteCommand(0x28);
}

void LCDTurnOnPartial(void)
{
    LCD_WriteCommand(0x30);
    LCD_WriteData(0x00);
    LCD_WriteData(0x00);
    LCD_WriteData(0x00);
    LCD_WriteData(0x7F);
    LCD_WriteCommand(0x12);
}

void LCDTurnOffPartial(void)
{
    LCD_WriteCommand(0x13);
}

void LCDTurnOnIdle(void)
{
    LCD_WriteCommand(0x39);
}

void LCDTurnOffIdle(void)
{
    LCD_WriteCommand(0x38);
}

void LCDSleepInMode(void)
{
    LCD_WriteCommand(0x10);
    Delay_ms(120);
}

void LCDSleepOutMode(void)
{
    LCD_WriteCommand(0x11);
    Delay_ms(120);
}