/*============================================================================
 * uart1.h  -  UART1 (PB0 = Rx, PB1 = Tx) driver for the HC-05
 *===========================================================================*/
#ifndef UART1_H
#define UART1_H

#include <stdint.h>
#include <stdbool.h>

void UART1_Init(uint32_t baud);

/* Transmit (blocking - one char takes ~1 ms at 9600 baud) */
void UART1_SendChar(char c);
void UART1_SendString(const char *s);
void UART1_SendLine(const char *s);       /* sends s followed by "\n"      */

/* Receive (non-blocking). Returns true when a complete, non-empty line
 * (without '\r' / '\n') has been copied into 'line'.                       */
bool UART1_ReadLine(char *line, uint32_t maxLen);

/* Interrupt handler - name matches the Keil startup file vector table.     */
void UART1_Handler(void);

#endif
