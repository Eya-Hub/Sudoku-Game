#ifndef MENU_H
#define MENU_H

#include "types.h"

/* Initializes button layouts and hover state for all screens */
void menu_init(MenuState *menu);

/* Updates hovered button index using current mouse coordinates */
void menu_update_hover(MenuState *menu, GameState state, int mouse_x, int mouse_y);

/* Returns the clicked button's MenuAction, ignoring disabled buttons */
MenuAction menu_get_clicked_action(const MenuState *menu,
                                   GameState state,
                                   int mouse_x,
                                   int mouse_y,
                                   bool has_saved_game,
                                   bool can_undo);

/* Returns pointer to the active screen's button array and its count */
const Button *menu_get_active_buttons(const MenuState *menu, GameState state, int *out_count);

#endif /* MENU_H */
