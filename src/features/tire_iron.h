#ifndef RR95_TIRE_IRON_H
#define RR95_TIRE_IRON_H

#include <stdbool.h>

struct BikerFrame;

/* Makes the drawings with the iron from the riders' drawings the game has just loaded. */
bool rr95_tire_iron_load(void);
/* The drawing to use instead of this one, or NULL: the rider with these colours does not have the iron or is not swinging it. */
const struct BikerFrame *rr95_tire_iron_frame(int sprite, int frame);

#endif
