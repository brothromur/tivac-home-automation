/*============================================================================
 * alarm.c  -  ALARM = 1 when temperature  > limit
 *             ALARM = 0 when temperature <= limit   (exactly as in the spec)
 *
 * The limit is a whole number of degC, the temperature is in tenths, so we
 * compare  temp_tenths > limit * 10.   Example: limit 30, temp 30.0 -> 0,
 * temp 30.1 -> 1.
 *===========================================================================*/
#include "alarm.h"

static int32_t s_limitC = 30;
static bool    s_active = false;

void Alarm_Init(int32_t limitC)
{
    s_limitC = limitC;
    s_active = false;
}

void Alarm_SetLimit(int32_t limitC)
{
    s_limitC = limitC;
}

int32_t Alarm_GetLimit(void)
{
    return s_limitC;
}

bool Alarm_IsActive(void)
{
    return s_active;
}

bool Alarm_Update(int32_t tempTenthsC)
{
    bool above = (tempTenthsC > (s_limitC * 10));

    if (above != s_active) {
        s_active = above;
        return true;
    }
    return false;
}
