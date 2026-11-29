/*============================================================================
 * temp_sensor.c  -  LM35 temperature with ADC0, sample sequencer 3.
 *
 * LM35 output = 10 mV per degC  (25 degC -> 250 mV)
 * ADC: 12 bits, 0..3.3 V -> 0..4095
 *
 *     mV     = raw * 3300 / 4095
 *     degC   = mV / 10
 *  => tenths of degC = mV          (because 1 mV = 0.1 degC)
 *
 * So Temp_ReadTenthsC() = raw * 3300 / 4095 (rounded). We keep everything in
 * integers (tenths) - no floating point needed, and the text "27.5" is
 * produced later by protocol.c.
 *
 * Noise: the LM35 signal is small (a few hundred mV) and the wires are long,
 * so we use 64x hardware averaging AND average TEMP_SW_AVERAGE conversions.
 *===========================================================================*/
#include "tm4c123gh6pm.h"
#include "config.h"
#include "temp_sensor.h"

#define SS3_BIT         (1U << 3)
#define SSCTL_IE0       0x04U       /* raise RIS flag at end of sample 0    */
#define SSCTL_END0      0x02U       /* sample 0 is the last one             */
#define ADC_SAC_64X     0x06U       /* hardware averaging, 64 samples       */

void Temp_Init(void)
{
    /* 1) Clocks: ADC0 and GPIO port E */
    SYSCTL_RCGCADC_R  |= (1U << 0);
    SYSCTL_RCGCGPIO_R |= (1U << 4);
    while ((SYSCTL_PRGPIO_R & (1U << 4)) == 0U) { }
    while ((SYSCTL_PRADC_R  & (1U << 0)) == 0U) { }

    /* 2) PE3 as analog input (AIN0) */
    GPIO_PORTE_DIR_R   &= ~LM35_PIN;
    GPIO_PORTE_AFSEL_R |=  LM35_PIN;
    GPIO_PORTE_DEN_R   &= ~LM35_PIN;     /* digital OFF                    */
    GPIO_PORTE_AMSEL_R |=  LM35_PIN;     /* analog ON                      */

    /* 3) ADC0, sequencer 3 (1 sample), software triggered, channel AIN0 */
    ADC0_PC_R     = 0x01U;               /* 125 ksps is plenty             */
    ADC0_ACTSS_R &= ~SS3_BIT;            /* disable SS3 while configuring  */
    ADC0_EMUX_R  &= ~0x0000F000U;        /* SS3 trigger = processor (PSSI) */
    ADC0_SSMUX3_R = 0U;                  /* input = AIN0 (PE3)             */
    ADC0_SSCTL3_R = SSCTL_IE0 | SSCTL_END0;
    ADC0_IM_R    &= ~SS3_BIT;            /* polling, no interrupt          */
    ADC0_SAC_R    = ADC_SAC_64X;
    ADC0_ACTSS_R |=  SS3_BIT;            /* enable SS3                     */
}

uint32_t Temp_ReadRaw(void)
{
    uint32_t value;

    ADC0_PSSI_R = SS3_BIT;                         /* start conversion     */
    while ((ADC0_RIS_R & SS3_BIT) == 0U) { }       /* wait until done      */
    value = ADC0_SSFIFO3_R & 0x0FFFU;              /* 12-bit result        */
    ADC0_ISC_R = SS3_BIT;                          /* clear done flag      */
    return value;
}

int32_t Temp_ReadTenthsC(void)
{
    uint32_t sum = 0;
    uint32_t i;
    uint32_t raw;

    for (i = 0; i < TEMP_SW_AVERAGE; i++) {
        sum += Temp_ReadRaw();
    }
    raw = (sum + (TEMP_SW_AVERAGE / 2U)) / TEMP_SW_AVERAGE;

    /* tenths of degC = millivolts (rounded) */
    return (int32_t)((raw * ADC_VREF_MV + (ADC_MAX_COUNT / 2U)) / ADC_MAX_COUNT);
}
