#ifndef RR95_GARAGE_BRIDGE_H
#define RR95_GARAGE_BRIDGE_H

/* Fills a 640x480 RGB555 frame when the garage supplies this picture. */
int rr95_garage_screen_image(const char *name, void *frame);

/* The picture for the garage entry with the focus, or NULL to leave the picture as it is. */
char *rr95_garage_scene(int control_id);

/* The name of this picture of The Street with the player's bikes added, or the same name when the garage is off. */
char *rr95_garage_street(char *scene);

/* Draws the strip over the menu for these control flags, or returns 0 to leave it to the game. */
int rr95_garage_status(unsigned flags);

#endif
