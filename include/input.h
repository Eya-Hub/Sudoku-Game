#ifndef INPUT_H
#define INPUT_H

#include "types.h"

/* Dispatches mouse and keyboard input based on the active GameState */
void input_process(Game *game);

/* Screen-specific input handlers */
void input_handle_menu(Game *game);
void input_handle_gameplay(Game *game);

/* Converts screen pixel coordinates into board (row, col) via output pointers */
bool input_screen_to_cell(int mouse_x, int mouse_y, int *out_row, int *out_col);

#endif /* INPUT_H */
