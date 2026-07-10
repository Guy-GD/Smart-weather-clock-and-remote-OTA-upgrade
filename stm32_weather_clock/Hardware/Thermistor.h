#ifndef __THERMISTOR_H
#define __THERMISTOR_H

#include "stm32f10x.h"

#define THERMISTOR_ADC_CHANNEL    ADC_Channel_0
#define THERMISTOR_ADC_PORT       GPIOA
#define THERMISTOR_ADC_PIN        GPIO_Pin_0

#define THERMISTOR_R_REF          10000
#define THERMISTOR_B_VALUE        3950
#define THERMISTOR_T0             25
#define THERMISTOR_R0             10000

void Thermistor_Init(void);
uint16_t Thermistor_GetADCValue(void);
float Thermistor_GetTemperature(void);

#endif