#ifndef RR95_BIKE_BILL_H
#define RR95_BIKE_BILL_H

#include <stdbool.h>
#include <stdint.h>

enum { RR95_BILL_SCREEN = 33 };                 /* MENU_SCREEN_RESULT_MESSAGE; no header has it beside screen 36 */

/* "Bikes Sold to Cover Costs": what the result message shows when spare bikes paid for repairs or a fine.
 * rr95_bike_bill_pay in owned_bikes_bridge.h does the selling. */
void rr95_bike_bill_startup(void);
void rr95_bike_bill_prepare(void);
char *rr95_bike_bill_text(uint32_t id);
bool rr95_bike_bill_draw(void *window, uint32_t help_id);

#endif