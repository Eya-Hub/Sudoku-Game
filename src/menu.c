#include "menu.h"

#include <stddef.h>

/* Helper to test whether point (px, py) lies inside a Button rectangle. */
static bool point_in_button(const Button *button, int px, int py) {
    return px >= (int)button->x &&
           px <= (int)(button->x + button->width) &&
           py >= (int)button->y &&
           py <= (int)(button->y + button->height);
}

/* Returns true if a specific button action is currently disabled. */
static bool is_action_disabled(MenuAction action, bool has_saved_game, bool can_undo) {
    if (action == ACTION_CONTINUE_GAME && !has_saved_game) {
        return true;
    }
    if (action == ACTION_UNDO && !can_undo) {
        return true;
    }
    return false;
}

/* Initializes button positions, labels, and actions for every screen. */
void menu_init(MenuState *menu) {
    if (menu == NULL) {
        return;
    }

    menu->hovered_index = -1;
    menu->music_hovered = false;

    /* Always-visible top-right Music toggle button */
    menu->music_button = (Button){730.0f, 22.0f, 125.0f, 38.0f, "Music: ON", ACTION_TOGGLE_MUSIC};

    /* Main Menu buttons (centered in 900x700 window) */
    menu->main_buttons[0] = (Button){310.0f, 290.0f, 280.0f, 56.0f, "New Game", ACTION_OPEN_DIFFICULTY};
    menu->main_buttons[1] = (Button){310.0f, 366.0f, 280.0f, 56.0f, "Continue Saved Game", ACTION_CONTINUE_GAME};
    menu->main_buttons[2] = (Button){310.0f, 442.0f, 280.0f, 56.0f, "Exit", ACTION_EXIT};

    /* Difficulty Selection buttons */
    menu->diff_buttons[0] = (Button){290.0f, 210.0f, 320.0f, 60.0f, "Easy  (40 clues)", ACTION_START_EASY};
    menu->diff_buttons[1] = (Button){290.0f, 288.0f, 320.0f, 60.0f, "Medium  (32 clues)", ACTION_START_MEDIUM};
    menu->diff_buttons[2] = (Button){290.0f, 366.0f, 320.0f, 60.0f, "Hard  (25 clues)", ACTION_START_HARD};
    menu->diff_buttons[3] = (Button){350.0f, 470.0f, 200.0f, 48.0f, "Back", ACTION_BACK_TO_MENU};

    /* Gameplay side HUD panel buttons */
    menu->hud_buttons[0] = (Button){635.0f, 304.0f, 205.0f, 42.0f, "Notes: OFF", ACTION_TOGGLE_NOTES};
    menu->hud_buttons[1] = (Button){635.0f, 356.0f, 205.0f, 42.0f, "Undo", ACTION_UNDO};
    menu->hud_buttons[2] = (Button){635.0f, 408.0f, 205.0f, 42.0f, "Save", ACTION_SAVE};
    menu->hud_buttons[3] = (Button){635.0f, 460.0f, 205.0f, 42.0f, "Restart", ACTION_RESTART};
    menu->hud_buttons[4] = (Button){635.0f, 512.0f, 205.0f, 42.0f, "Menu", ACTION_OPEN_PAUSE};

    /* Pause overlay buttons */
    menu->pause_buttons[0] = (Button){325.0f, 240.0f, 250.0f, 50.0f, "Resume", ACTION_RESUME};
    menu->pause_buttons[1] = (Button){325.0f, 304.0f, 250.0f, 50.0f, "Save Game", ACTION_SAVE};
    menu->pause_buttons[2] = (Button){325.0f, 368.0f, 250.0f, 50.0f, "Main Menu", ACTION_BACK_TO_MENU};
    menu->pause_buttons[3] = (Button){325.0f, 432.0f, 250.0f, 50.0f, "Exit", ACTION_EXIT};

    /* Victory screen buttons */
    menu->victory_buttons[0] = (Button){320.0f, 345.0f, 260.0f, 50.0f, "New Game", ACTION_OPEN_DIFFICULTY};
    menu->victory_buttons[1] = (Button){320.0f, 409.0f, 260.0f, 50.0f, "Main Menu", ACTION_BACK_TO_MENU};
    menu->victory_buttons[2] = (Button){320.0f, 473.0f, 260.0f, 50.0f, "Exit", ACTION_EXIT};

    /* Game Over screen buttons */
    menu->game_over_buttons[0] = (Button){320.0f, 345.0f, 260.0f, 50.0f, "Restart Puzzle", ACTION_RESTART};
    menu->game_over_buttons[1] = (Button){320.0f, 409.0f, 260.0f, 50.0f, "New Game", ACTION_OPEN_DIFFICULTY};
    menu->game_over_buttons[2] = (Button){320.0f, 473.0f, 260.0f, 50.0f, "Main Menu", ACTION_BACK_TO_MENU};
}

/* Returns the button array and count belonging to the specified screen. */
const Button *menu_get_active_buttons(const MenuState *menu, GameState state, int *out_count) {
    if (menu == NULL || out_count == NULL) {
        return NULL;
    }

    switch (state) {
        case STATE_MAIN_MENU:
            *out_count = MAIN_MENU_BUTTON_COUNT;
            return menu->main_buttons;
        case STATE_DIFFICULTY:
            *out_count = DIFF_MENU_BUTTON_COUNT;
            return menu->diff_buttons;
        case STATE_PLAYING:
            *out_count = HUD_BUTTON_COUNT;
            return menu->hud_buttons;
        case STATE_PAUSED:
            *out_count = PAUSE_BUTTON_COUNT;
            return menu->pause_buttons;
        case STATE_VICTORY:
            *out_count = VICTORY_BUTTON_COUNT;
            return menu->victory_buttons;
        case STATE_GAME_OVER:
            *out_count = GAME_OVER_BUTTON_COUNT;
            return menu->game_over_buttons;
        default:
            *out_count = 0;
            return NULL;
    }
}

/* Updates which button index the mouse cursor is currently hovering over. */
void menu_update_hover(MenuState *menu, GameState state, int mouse_x, int mouse_y) {
    if (menu == NULL) {
        return;
    }

    int count = 0;
    const Button *buttons = menu_get_active_buttons(menu, state, &count);
    menu->hovered_index = -1;
    menu->music_hovered = point_in_button(&menu->music_button, mouse_x, mouse_y);

    if (menu->music_hovered) {
        return;
    }

    if (buttons == NULL) {
        return;
    }

    for (int i = 0; i < count; i++) {
        if (point_in_button(&buttons[i], mouse_x, mouse_y)) {
            menu->hovered_index = i;
            break;
        }
    }
}

/* Returns the logical MenuAction if a valid enabled button was clicked. */
MenuAction menu_get_clicked_action(const MenuState *menu,
                                   GameState state,
                                   int mouse_x,
                                   int mouse_y,
                                   bool has_saved_game,
                                   bool can_undo) {
    if (menu == NULL) {
        return ACTION_NONE;
    }

    /* Check global Music ON/OFF button first on every screen */
    if (point_in_button(&menu->music_button, mouse_x, mouse_y)) {
        return ACTION_TOGGLE_MUSIC;
    }

    int count = 0;
    const Button *buttons = menu_get_active_buttons(menu, state, &count);
    if (buttons == NULL) {
        return ACTION_NONE;
    }

    for (int i = 0; i < count; i++) {
        if (point_in_button(&buttons[i], mouse_x, mouse_y)) {
            if (is_action_disabled(buttons[i].action, has_saved_game, can_undo)) {
                return ACTION_NONE;
            }
            return buttons[i].action;
        }
    }

    return ACTION_NONE;
}
