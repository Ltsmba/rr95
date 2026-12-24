#ifndef RR95_GARAGE_H
#define RR95_GARAGE_H

#include <stdbool.h>
#include <stdint.h>

/* Text ids outside the game's own string table. */
enum { RR95_GARAGE_LABEL = 0x474100, RR95_GARAGE_HELP, RR95_GARAGE_HEADING,
       RR95_GARAGE_SLOT = 0x474110, RR95_GARAGE_SLOT_HELP = 0x474120, RR95_GARAGE_LEAVE_HELP = 0x474130 };

bool rr95_garage_startup(void);
bool rr95_garage_picture(const char *name, uint32_t *frame);

#endif
