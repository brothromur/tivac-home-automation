/*============================================================================
 * clock.c  -  System clock = 80 MHz using the PLL
 *
 * Why set the clock ourselves?  Keil's SystemInit() may leave the chip at
 * 50 MHz, CCS leaves it at 16 MHz. The UART baud rate and the 1 ms SysTick
 * both depend on the clock, so we force a known value (SYS_CLOCK_HZ).
 *
 * PLL = 400 MHz.  With DIV400 = 1:  SysClk = 400 MHz / (SYSDIV2LSB + 1)
 *                                  80 MHz = 400 / (4 + 1)
 *===========================================================================*/
#include "tm4c123gh6pm.h"
#include "clock.h"

#define RCC2_USERCC2    0x80000000U   /* use RCC2 instead of RCC            */
#define RCC2_DIV400     0x40000000U   /* divide 400 MHz PLL directly        */
#define RCC2_SYSDIV2_M  0x1FC00000U   /* SYSDIV2 + SYSDIV2LSB field         */
#define RCC2_PWRDN2     0x00002000U   /* PLL power down                     */
#define RCC2_BYPASS2    0x00000800U   /* bypass PLL                         */
#define RCC2_OSCSRC2_M  0x00000070U   /* oscillator source                  */
#define RCC_XTAL_M      0x000007C0U   /* crystal value field                */
#define RCC_XTAL_16MHZ  0x00000540U   /* 16 MHz crystal                     */
#define RIS_PLLLRIS     0x00000040U   /* PLL locked flag                    */

void Clock_Init80MHz(void)
{
    /* 1) Use RCC2 and bypass the PLL while we configure it */
    SYSCTL_RCC2_R |= RCC2_USERCC2;
    SYSCTL_RCC2_R |= RCC2_BYPASS2;

    /* 2) Tell the PLL the crystal is 16 MHz, select main oscillator */
    SYSCTL_RCC_R   = (SYSCTL_RCC_R & ~RCC_XTAL_M) | RCC_XTAL_16MHZ;
    SYSCTL_RCC2_R &= ~RCC2_OSCSRC2_M;          /* OSCSRC2 = 0 -> main osc  */

    /* 3) Power the PLL up */
    SYSCTL_RCC2_R &= ~RCC2_PWRDN2;

    /* 4) Divider: 400 MHz / 5 = 80 MHz */
    SYSCTL_RCC2_R |= RCC2_DIV400;
    SYSCTL_RCC2_R  = (SYSCTL_RCC2_R & ~RCC2_SYSDIV2_M) | (4U << 22);

    /* 5) Wait for the PLL to lock, then stop bypassing it */
    while ((SYSCTL_RIS_R & RIS_PLLLRIS) == 0U) { }
    SYSCTL_RCC2_R &= ~RCC2_BYPASS2;
}
