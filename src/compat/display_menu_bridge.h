#ifndef RR95_DISPLAY_MENU_BRIDGE_H
#define RR95_DISPLAY_MENU_BRIDGE_H

#include <stdint.h>

struct MenuControl;
struct MenuControl *rr95_display_menu_control(void *window);
struct MenuControl *rr95_display_input_controls(void);
int rr95_display_menu_pad_blocked(struct MenuControl *control);
int rr95_display_menu_key(struct MenuControl *control, uint32_t message, uintptr_t key);
int rr95_display_menu_mouse(struct MenuControl *control, uint32_t message, uintptr_t buttons, intptr_t position);
enum { RR95_CD_HELP_FORMAT = 0x40000000 };
unsigned rr95_display_menu_help_format(struct MenuControl *control);
int rr95_display_menu_draw_help(void *window, unsigned format);
void rr95_display_menu_refresh_cd_help(void);
int rr95_display_menu_draw_text(void *window, void *context, uint32_t color, char *text);
void rr95_display_menu_prepare(int screen);
int rr95_sound_mix_open(struct MenuControl *control);
typedef struct RR95MixColumns { int track_right, value_left, value_right, mute_left; } RR95MixColumns;
RR95MixColumns rr95_sound_mix_columns(int mute_width);
char *rr95_display_menu_text(uint32_t id);
char *rr95_display_menu_heading(uint32_t id);
/* Text for ids outside the game's string table; heading: for the big title rather than the entry itself. */
extern char *(*rr95_menu_text_hook)(uint32_t id, int heading);
/* Draws the whole help panel for this help id itself, or returns 0 to leave it to the game. The id is 0 for text that
 * is not a help text, such as a price in the showroom. */
extern int (*rr95_menu_help_hook)(void *window, uint32_t help_id);
/* Called before a menu screen opens. */
extern void (*rr95_menu_prepare_hook)(int screen);
void *rr95_display_locale_loaded(uint32_t locale, void *module);

#endif
