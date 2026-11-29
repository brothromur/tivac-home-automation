/*============================================================================
 * relay.c  -  Drives the two relay inputs.
 *
 * Lamp: relay contacts are in PARALLEL with the manual wall switch, so the
 *       lamp is ON if (manual switch ON) OR (relay ON). The board can only
 *       report what it commanded, not whether the lamp is physically lit.
 * Plug: relay is in SERIES with the live wire, relay OFF = no power.
 *
 * Polarity is handled here only (see RELAY_ACTIVE_LOW in config.h), so the
 * rest of the program just says Relay_Set(RELAY_LAMP, true).
 *===========================================================================*/
#include "tm4c123gh6pm.h"
#include "config.h"
#include "relay.h"

static bool s_state[2] = { false, false };

static uint32_t PinOf(Relay_t relay)
{
    return (relay == RELAY_LAMP) ? LAMP_PIN : PLUG_PIN;
}

/* Write the electrical level that means ON / OFF for this module */
static void WritePin(uint32_t pin, bool on)
{
#if RELAY_ACTIVE_LOW
    bool high = !on;          /* ON = 0 V,  OFF = released (open drain)    */
#else
    bool high = on;           /* ON = 3.3 V, OFF = 0 V                     */
#endif
    if (high) {
        GPIO_PORTA_DATA_R |=  pin;
    } else {
        GPIO_PORTA_DATA_R &= ~pin;
    }
}

void Relay_Init(void)
{
    uint32_t pins = LAMP_PIN | PLUG_PIN;

    SYSCTL_RCGCGPIO_R |= (1U << 0);                   /* port A clock      */
    while ((SYSCTL_PRGPIO_R & (1U << 0)) == 0U) { }

    GPIO_PORTA_AFSEL_R &= ~pins;                      /* plain GPIO        */
    GPIO_PORTA_PCTL_R  &= ~0x0000FF00U;               /* PA2, PA3 nibbles  */
    GPIO_PORTA_AMSEL_R &= ~pins;
#if RELAY_ACTIVE_LOW
    GPIO_PORTA_ODR_R   |=  pins;                      /* open drain        */
#else
    GPIO_PORTA_ODR_R   &= ~pins;                      /* push-pull         */
#endif

    /* Put the OFF level in the data register BEFORE making the pins
     * outputs, so the relays do not click ON for a moment at power-up.    */
    WritePin(LAMP_PIN, false);
    WritePin(PLUG_PIN, false);

    GPIO_PORTA_DIR_R   |=  pins;                      /* outputs           */
    GPIO_PORTA_DEN_R   |=  pins;

    s_state[RELAY_LAMP] = false;
    s_state[RELAY_PLUG] = false;
}

void Relay_Set(Relay_t relay, bool on)
{
    WritePin(PinOf(relay), on);
    s_state[relay] = on;
}

bool Relay_Get(Relay_t relay)
{
    return s_state[relay];
}
