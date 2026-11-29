/*============================================================================
 * alarm.h  -  Temperature limit and alarm state
 *===========================================================================*/
#ifndef ALARM_H
#define ALARM_H

#include <stdint.h>
#include <stdbool.h>

void    Alarm_Init(int32_t limitC);
void    Alarm_SetLimit(int32_t limitC);
int32_t Alarm_GetLimit(void);
bool    Alarm_IsActive(void);

/* Compare a temperature (0.1 degC units) with the limit.
 * Returns true only when the alarm state CHANGES, so the caller knows it
 * has to send ALARM:1 or ALARM:0.                                          */
bool    Alarm_Update(int32_t tempTenthsC);

#endif
