/*============================================================================
 * door.c  -  Reads the reed switch and removes contact bounce.
 *
 * A mechanical / reed contact "bounces": for a few ms it switches on and
 * off many times. Without debouncing the app would get a burst of
 * DOOR:OPEN / DOOR:CLOSED and the door log would fill with junk.
 *
 * Method: sample every DOOR_SAMPLE_MS. The raw reading must stay the same
 * for DOOR_DEBOUNCE_MS before we accept it as the new state.
 *===========================================================================*/
#include "tm4c123gh6pm.h"
#include "config.h"
#include "door.h"

static bool     s_stableOpen;       /* accepted (debounced) state           */
static bool     s_lastRawOpen;      /* last raw sample                      */
static uint32_t s_rawSinceMs;       /* when the raw value last changed      */
static uint32_t s_lastSampleMs;

static bool ReadRawOpen(void)
{
    uint32_t level = ((GPIO_PORTA_DATA_R & DOOR_PIN) != 0U) ? 1U : 0U;
    return (level == (uint32_t)DOOR_OPEN_LEVEL);
}

void Door_Init(void)
{
    volatile uint32_t settle;

    SYSCTL_RCGCGPIO_R |= (1U << 0);                   /* port A clock      */
    while ((SYSCTL_PRGPIO_R & (1U << 0)) == 0U) { }

    GPIO_PORTA_AFSEL_R &= ~DOOR_PIN;
    GPIO_PORTA_PCTL_R  &= ~0x000F0000U;               /* PA4 nibble        */
    GPIO_PORTA_AMSEL_R &= ~DOOR_PIN;
    GPIO_PORTA_DIR_R   &= ~DOOR_PIN;                  /* input             */
    GPIO_PORTA_PUR_R   |=  DOOR_PIN;                  /* internal pull-up  */
    GPIO_PORTA_DEN_R   |=  DOOR_PIN;

    for (settle = 0; settle < 1000U; settle++) { }    /* let pull-up settle*/

    s_stableOpen   = ReadRawOpen();
    s_lastRawOpen  = s_stableOpen;
    s_rawSinceMs   = 0;
    s_lastSampleMs = 0;
}

bool Door_IsOpen(void)
{
    return s_stableOpen;
}

bool Door_Update(uint32_t nowMs)
{
    bool raw;

    if ((nowMs - s_lastSampleMs) < DOOR_SAMPLE_MS) {
        return false;                                 /* not time yet      */
    }
    s_lastSampleMs = nowMs;

    raw = ReadRawOpen();
    if (raw != s_lastRawOpen) {                       /* still bouncing    */
        s_lastRawOpen = raw;
        s_rawSinceMs  = nowMs;
        return false;
    }

    if ((raw != s_stableOpen) &&
        ((nowMs - s_rawSinceMs) >= DOOR_DEBOUNCE_MS)) {
        s_stableOpen = raw;                           /* accept new state  */
        return true;
    }
    return false;
}
