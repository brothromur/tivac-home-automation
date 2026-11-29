/*============================================================================
 * systick.h  -  1 ms time base
 *===========================================================================*/
#ifndef SYSTICK_H
#define SYSTICK_H

#include <stdint.h>

void     SysTick_Init1ms(void);      /* start a 1 ms periodic interrupt     */
uint32_t Millis(void);               /* ms since reset (wraps at ~49 days)  */
void     DelayMs(uint32_t ms);       /* busy wait (only used at start-up)   */

/* Interrupt handler - name matches the Keil startup file vector table.     */
void SysTick_Handler(void);

#endif
