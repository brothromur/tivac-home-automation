/*============================================================================
 * door.h  -  Magnetic door switch on PA4 (with debouncing)
 *===========================================================================*/
#ifndef DOOR_H
#define DOOR_H

#include <stdint.h>
#include <stdbool.h>

void Door_Init(void);
bool Door_IsOpen(void);                 /* debounced state                 */

/* Call often from the main loop. Returns true exactly once each time the
 * debounced state changes (open -> closed or closed -> open).              */
bool Door_Update(uint32_t nowMs);

#endif
