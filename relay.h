/*============================================================================
 * relay.h  -  Lamp (PA2) and plug (PA3) relays
 *===========================================================================*/
#ifndef RELAY_H
#define RELAY_H

#include <stdbool.h>

typedef enum {
    RELAY_LAMP = 0,
    RELAY_PLUG = 1
} Relay_t;

void Relay_Init(void);                   /* both relays start OFF           */
void Relay_Set(Relay_t relay, bool on);
bool Relay_Get(Relay_t relay);           /* last commanded state            */

#endif
