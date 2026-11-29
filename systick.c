/*============================================================================
 * systick.c  -  SysTick timer fires every 1 ms and counts milliseconds.
 *
 * The main loop uses Millis() to schedule work without blocking:
 *      if ((Millis() - last) >= 1000) { ... }
 * Unsigned subtraction keeps working even when the counter wraps around.
 *===========================================================================*/
#include "tm4c123gh6pm.h"
#include "config.h"
#include "systick.h"

#define STCTRL_ENABLE   0x00000001U
#define STCTRL_INTEN    0x00000002U
#define STCTRL_CLKSRC   0x00000004U   /* use system clock                   */

static volatile uint32_t s_ms = 0;

void SysTick_Init1ms(void)
{
    NVIC_ST_CTRL_R    = 0;                              /* stop while setup */
    NVIC_ST_RELOAD_R  = (SYS_CLOCK_HZ / 1000U) - 1U;    /* 80000-1 -> 1 ms  */
    NVIC_ST_CURRENT_R = 0;                              /* clear counter    */
    /* Priority 2 (bits 31:29 of SYS_PRI3). UART1 gets 1 (more urgent).    */
    NVIC_SYS_PRI3_R   = (NVIC_SYS_PRI3_R & 0x1FFFFFFFU) | (2U << 29);
    NVIC_ST_CTRL_R    = STCTRL_ENABLE | STCTRL_INTEN | STCTRL_CLKSRC;
}

void SysTick_Handler(void)
{
    s_ms++;
}

uint32_t Millis(void)
{
    return s_ms;          /* 32-bit read is atomic on Cortex-M4            */
}

void DelayMs(uint32_t ms)
{
    uint32_t start = Millis();
    while ((Millis() - start) < ms) { }
}
