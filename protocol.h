/*============================================================================
 * protocol.h  -  The text protocol between the app and the board
 *
 *  App -> board            Board -> app
 *  LAMP:1 / LAMP:0         TEMP:27.5            (every second)
 *  PLUG:1 / PLUG:0         DOOR:OPEN / CLOSED   (on every change)
 *  LIMIT:<whole number>    ALARM:1 / ALARM:0    (on every change)
 *  STATUS?                 ACK:<command>        (confirms a command)
 *===========================================================================*/
#ifndef PROTOCOL_H
#define PROTOCOL_H

#include <stdint.h>

/* Executes one received line (already stripped of '\r' / '\n'). */
void Protocol_HandleLine(char *line);

/* Messages the board sends on its own */
void Protocol_SendTemp(int32_t tempTenthsC);
void Protocol_SendDoor(void);
void Protocol_SendAlarm(void);
void Protocol_SendStatus(void);

/* Last measured temperature, used by STATUS? and by LIMIT (re-check)      */
void    Protocol_SetLastTemp(int32_t tempTenthsC);
int32_t Protocol_GetLastTemp(void);

#endif
