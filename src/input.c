#include "input.h"

#include <stddef.h>

#include "file_manager.h"
#include "game.h"
#include "linked_list.h"
#include "menu.h"
#include "raylib.h"

/* Maps a top-row or numpad digit key press to 1..9 (returns 0 if none pressed). */
static int read_digit_key(void) {
    for (int d = 1; d <= GRID_SIZE; d++) {
        if (IsKeyPressed(KEY_ZERO + d) || IsKeyPressed(KEY_KP_0 + d)) {
            return d;
        }
    }
    return 0;
}

/* Returns true if the player pressed an erase key (0, Backspace, or Delete). */
static bool is_erase_key_pressed(void) {
    return IsKeyPressed(KEY_ZERO) ||
           IsKeyPressed(KEY_KP_0) ||
           IsKeyPressed(KEY_BACKSPACE) ||
           IsKeyPressed(KEY_DELETE);
}

/* Executes the logical action triggered by clicking a UI button. */
static void dispatch_action(Game *game, MenuAction action) {
    switch (action) {
        case ACTION_OPEN_DIFFICULTY:
            game_set_state(game, STATE_DIFFICULTY);
            break;
        case ACTION_CONTINUE_GAME:
            game_load(game);
            break;
        case ACTION_START_EASY:
            game_start_new(game, DIFF_EASY);
            break;
        case ACTION_START_MEDIUM:
            game_start_new(game, DIFF_MEDIUM);
            break;
        case ACTION_START_HARD:
            game_start_new(game, DIFF_HARD);
            break;
        case ACTION_BACK_TO_MENU:
            game->has_saved_game = file_save_exists(SAVE_FILE_PATH);
            game->status_msg[0] = '\0';
            game->status_timer = 0.0f;
            game_set_state(game, STATE_MAIN_MENU);
            break;
        case ACTION_TOGGLE_NOTES:
            game_toggle_notes_mode(game);
            break;
        case ACTION_UNDO:
            game_undo_move(game);
            break;
        case ACTION_SAVE:
            game_save(game);
            break;
        case ACTION_RESTART:
            game_restart(game);
            break;
        case ACTION_OPEN_PAUSE:
            game_set_state(game, STATE_PAUSED);
            break;
        case ACTION_RESUME:
            game_set_state(game, STATE_PLAYING);
            break;
        case ACTION_TOGGLE_MUSIC:
            game_toggle_music(game);
            break;
        case ACTION_EXIT:
            game->should_exit = true;
            break;
        case ACTION_NONE:
        default:
            break;
    }
}

/*
 * Converts pixel coordinates (mouse_x, mouse_y) to grid indices (0..8).
 * Returns false if the click fell outside the 9x9 board rectangle.
 */
bool input_screen_to_cell(int mouse_x, int mouse_y, int *out_row, int *out_col) {
    if (out_row == NULL || out_col == NULL) {
        return false;
    }

    if (mouse_x < BOARD_X || mouse_x >= BOARD_X + BOARD_SIZE ||
        mouse_y < BOARD_Y || mouse_y >= BOARD_Y + BOARD_SIZE) {
        return false;
    }

    int row = (mouse_y - BOARD_Y) / CELL_SIZE;
    int col = (mouse_x - BOARD_X) / CELL_SIZE;

    if (row < 0 || row >= GRID_SIZE || col < 0 || col >= GRID_SIZE) {
        return false;
    }

    *out_row = row;
    *out_col = col;
    return true;
}

/* Handles mouse clicks on Main Menu, Difficulty, Pause, and Victory screens. */
void input_handle_menu(Game *game) {
    if (game == NULL) {
        return;
    }

    if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) {
        Vector2 mouse = GetMousePosition();
        bool can_undo = !history_is_empty(&game->history);
        MenuAction action = menu_get_clicked_action(&game->menu,
                                                    game->state,
                                                    (int)mouse.x,
                                                    (int)mouse.y,
                                                    game->has_saved_game,
                                                    can_undo);
        dispatch_action(game, action);
    }
}

/*
 * Handles mouse clicks (cell selection + HUD buttons) and keyboard digit
 * entry (1-9 to fill, 0/Backspace/Delete to erase) during active gameplay.
 */
void input_handle_gameplay(Game *game) {
    if (game == NULL) {
        return;
    }

    /* 1. Mouse clicks: select a board cell OR click a HUD action button */
    if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) {
        Vector2 mouse = GetMousePosition();
        int row = 0;
        int col = 0;

        if (input_screen_to_cell((int)mouse.x, (int)mouse.y, &row, &col)) {
            game_select_cell(game, row, col);
        } else {
            bool can_undo = !history_is_empty(&game->history);
            MenuAction action = menu_get_clicked_action(&game->menu,
                                                        game->state,
                                                        (int)mouse.x,
                                                        (int)mouse.y,
                                                        game->has_saved_game,
                                                        can_undo);
            dispatch_action(game, action);
        }
    }

    /* 2. Keyboard: enter/erase numbers (or toggle pencil notes in Notes mode) */
    int digit = read_digit_key();
    if (digit != 0) {
        if (game->notes_mode) {
            game_toggle_note(game, digit);
        } else {
            game_place_number(game, digit);
        }
    } else if (is_erase_key_pressed()) {
        game_erase_cell(game);
    }
}

/* Updates button hover state and routes input to the active screen handler. */
void input_process(Game *game) {
    if (game == NULL) {
        return;
    }

    Vector2 mouse = GetMousePosition();
    menu_update_hover(&game->menu, game->state, (int)mouse.x, (int)mouse.y);

    if (game->state == STATE_PLAYING) {
        input_handle_gameplay(game);
    } else {
        input_handle_menu(game);
    }
}
