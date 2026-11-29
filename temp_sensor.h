/*============================================================================
 * temp_sensor.h  -  LM35 on PE3 / AIN0 through ADC0
 *===========================================================================*/
#ifndef TEMP_SENSOR_H
#define TEMP_SENSOR_H

#include <stdint.h>

void     Temp_Init(void);
uint32_t Temp_ReadRaw(void);          /* one ADC conversion, 0..4095        */
int32_t  Temp_ReadTenthsC(void);      /* temperature in 0.1 degC (275=27.5) */

#endif
