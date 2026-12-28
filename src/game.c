#include "game.h"

#include <stdio.h>

#include "file_manager.h"
#include "linked_list.h"
#include "menu.h"
#include "sudoku.h"

/* Returns true if (row, col) is inside the 9x9 grid. */
static bool is_valid_coord(int row, int col) {
    return row >= 0 && row < GRID_SIZE && col >= 0 && col < GRID_SIZE;
}

/* Initializes the Game struct to clean default values. */
void game_init(Game *game) {
    if (game == NULL) {
        return;
    }

    game->state = STATE_MAIN_MENU;
    game->difficulty = DIFF_EASY;
    sudoku_clear(&game->grid);
    history_init(&game->history);
    menu_init(&game->menu);

    game->selected_row = 0;
    game->selected_col = 0;

    game->elapsed_time = 0.0f;
    game->mistakes = 0;
    game->notes_mode = false;
    game->music_enabled = true;
    game->has_saved_game = file_save_exists(SAVE_FILE_PATH);
    game->should_exit = false;

    game->status_msg[0] = '\0';
    game->status_is_error = false;
    game->status_timer = 0.0f;
}

/* Releases dynamically allocated resources (undo linked list). */
void game_cleanup(Game *game) {
    if (game == NULL) {
        return;
    }

    history_clear(&game->history);
}

/* Updates elapsed play time and status message countdown. */
void game_update(Game *game, float delta_time) {
    if (game == NULL || delta_time < 0.0f) {
        return;
    }

    if (game->state == STATE_PLAYING) {
        game->elapsed_time += delta_time;
    }

    if (game->status_timer > 0.0f) {
        game->status_timer -= delta_time;
        if (game->status_timer <= 0.0f) {
            game->status_timer = 0.0f;
            game->status_msg[0] = '\0';
            game->status_is_error = false;
        }
    }
}

/* Transitions the application to a new screen state. */
void game_set_state(Game *game, GameState new_state) {
    if (game == NULL) {
        return;
    }

    game->state = new_state;
}

/* Starts a brand-new Sudoku puzzle for the chosen difficulty. */
void game_start_new(Game *game, Difficulty difficulty) {
    if (game == NULL) {
        return;
    }

    game->difficulty = difficulty;
    sudoku_generate(&game->grid, difficulty);
    history_clear(&game->history);

    game->selected_row = 0;
    game->selected_col = 0;
    game->elapsed_time = 0.0f;
    game->mistakes = 0;
    game->notes_mode = false;

    game_set_state(game, STATE_PLAYING);
    game_set_status(game, "New puzzle started.", false, 2.5f);
}

/* Updates the currently selected cell coordinates (0..8). */
bool game_select_cell(Game *game, int row, int col) {
    if (game == NULL || !is_valid_coord(row, col)) {
        return false;
    }

    game->selected_row = row;
    game->selected_col = col;
    return true;
}

/*
 * Attempts to place 'value' (1..9) into the currently selected cell.
 * Returns true if the board actually changed, false if blocked/ignored.
 */
bool game_place_number(Game *game, int value) {
    if (game == NULL || game->state != STATE_PLAYING) {
        return false;
    }

    if (value < 1 || value > GRID_SIZE) {
        game_set_status(game, "Enter a digit between 1 and 9.", true, 2.5f);
        return false;
    }

    int row = game->selected_row;
    int col = game->selected_col;
    if (!is_valid_coord(row, col)) {
        return false;
    }

    if (sudoku_is_given(&game->grid, row, col)) {
        game_set_status(game, "Given cell cannot be modified.", true, 2.5f);
        return false;
    }

    if (game->grid.current[row][col] == value) {
        game_set_status(game, "Cell already contains that number.", false, 2.0f);
        return false;
    }

    int prev_value = game->grid.current[row][col];
    game->grid.current[row][col] = value;
    sudoku_clear_cell_notes(&game->grid, row, col);
    bool recorded = history_push(&game->history, row, col, prev_value, value);
    sudoku_update_conflicts(&game->grid);

    if (game->grid.conflicts[row][col]) {
        game->mistakes++;
        if (game->mistakes > MAX_MISTAKES) {
            game_set_state(game, STATE_GAME_OVER);
            game_set_status(game, "More than 3 mistakes! Game over.", true, 5.0f);
        } else {
            game_set_status(game, "Conflict! Duplicate in row, column, or 3x3 box.", true, 3.0f);
        }
    } else {
        /* Clear this digit from pencil notes in the same row, column, and 3x3 box */
        sudoku_remove_note_from_peers(&game->grid, row, col, value);

        if (sudoku_is_complete(&game->grid)) {
            game_set_state(game, STATE_VICTORY);
            game_set_status(game, "Puzzle solved! Congratulations!", false, 5.0f);
        } else if (!recorded) {
            game_set_status(game, "Number placed (warning: undo history allocation failed).", true, 3.0f);
        } else {
            game_set_status(game, "Number placed.", false, 1.5f);
        }
    }

    return true;
}

/*
 * Erases the value in the currently selected editable cell.
 * Returns true if the cell changed from non-zero to 0.
 */
bool game_erase_cell(Game *game) {
    if (game == NULL || game->state != STATE_PLAYING) {
        return false;
    }

    int row = game->selected_row;
    int col = game->selected_col;
    if (!is_valid_coord(row, col)) {
        return false;
    }

    if (sudoku_is_given(&game->grid, row, col)) {
        game_set_status(game, "Given cell cannot be erased.", true, 2.5f);
        return false;
    }

    if (game->grid.current[row][col] == 0) {
        /* If the cell is empty, erase any pencil notes inside it */
        bool had_notes = false;
        for (int d = 0; d < GRID_SIZE; d++) {
            if (game->grid.notes[row][col][d]) {
                had_notes = true;
                break;
            }
        }
        if (had_notes) {
            sudoku_clear_cell_notes(&game->grid, row, col);
            game_set_status(game, "Notes cleared.", false, 1.5f);
            return true;
        }
        game_set_status(game, "Cell is already empty.", false, 1.5f);
        return false;
    }

    int prev_value = game->grid.current[row][col];
    game->grid.current[row][col] = 0;
    bool recorded = history_push(&game->history, row, col, prev_value, 0);
    sudoku_update_conflicts(&game->grid);

    if (!recorded) {
        game_set_status(game, "Cell erased (warning: undo history allocation failed).", true, 3.0f);
    } else {
        game_set_status(game, "Cell erased.", false, 1.5f);
    }
    return true;
}

/*
 * Undoes the most recent player move by popping the head node of the
 * undo linked list and restoring its previous value on the board.
 */
bool game_undo_move(Game *game) {
    if (game == NULL || game->state != STATE_PLAYING) {
        return false;
    }

    MoveData last_move;
    if (!history_pop(&game->history, &last_move)) {
        game_set_status(game, "Nothing to undo.", false, 2.0f);
        return false;
    }

    if (is_valid_coord(last_move.row, last_move.col)) {
        game->grid.current[last_move.row][last_move.col] = last_move.prev_value;
        game->selected_row = last_move.row;
        game->selected_col = last_move.col;
    }

    sudoku_update_conflicts(&game->grid);

    char msg[STATUS_MSG_LEN];
    snprintf(msg, sizeof(msg),
             "Undid move at (%d,%d): %d -> %d",
             last_move.row + 1,
             last_move.col + 1,
             last_move.new_value,
             last_move.prev_value);
    game_set_status(game, msg, false, 2.5f);
    return true;
}

/* Resets the active puzzle back to its starting clues and clears session counters. */
void game_restart(Game *game) {
    if (game == NULL) {
        return;
    }

    sudoku_reset_to_initial(&game->grid);
    history_clear(&game->history);
    game->elapsed_time = 0.0f;
    game->mistakes = 0;
    game->notes_mode = false;
    game_set_state(game, STATE_PLAYING);
    game_set_status(game, "Puzzle restarted.", false, 2.5f);
}

/* Toggles pencil / notes mode on or off. */
void game_toggle_notes_mode(Game *game) {
    if (game == NULL) {
        return;
    }

    game->notes_mode = !game->notes_mode;
    if (game->notes_mode) {
        game_set_status(game, "Notes mode ON: press 1-9 to test candidates.", false, 2.5f);
    } else {
        game_set_status(game, "Notes mode OFF: press 1-9 to place digits.", false, 2.0f);
    }
}

/*
 * Toggles a candidate pencil digit (1..9) inside the currently selected empty cell.
 * Does not trigger mistake penalties or undo history entries.
 */
bool game_toggle_note(Game *game, int value) {
    if (game == NULL || game->state != STATE_PLAYING) {
        return false;
    }

    if (value < 1 || value > GRID_SIZE) {
        return false;
    }

    int row = game->selected_row;
    int col = game->selected_col;
    if (!is_valid_coord(row, col)) {
        return false;
    }

    if (sudoku_is_given(&game->grid, row, col)) {
        game_set_status(game, "Cannot add notes to a given cell.", true, 2.0f);
        return false;
    }

    if (game->grid.current[row][col] != 0) {
        game_set_status(game, "Erase the placed digit before adding notes.", true, 2.5f);
        return false;
    }

    int idx = value - 1;
    game->grid.notes[row][col][idx] = !game->grid.notes[row][col][idx];
    return true;
}

/* Toggles calm background music on or off. */
void game_toggle_music(Game *game) {
    if (game == NULL) {
        return;
    }

    game->music_enabled = !game->music_enabled;
    game_set_status(game,
                    game->music_enabled ? "Music turned ON." : "Music turned OFF.",
                    false,
                    1.5f);
}

/* Saves the active game state to SAVE_FILE_PATH. */
bool game_save(Game *game) {
    if (game == NULL) {
        return false;
    }

    if (file_save_game(SAVE_FILE_PATH, game)) {
        game->has_saved_game = true;
        game_set_status(game, "Game saved successfully.", false, 2.5f);
        return true;
    }

    game_set_status(game, "Failed to save game (check 'saves' folder).", true, 3.5f);
    return false;
}

/* Loads a previously saved game from SAVE_FILE_PATH. */
bool game_load(Game *game) {
    if (game == NULL) {
        return false;
    }

    if (file_load_game(SAVE_FILE_PATH, game)) {
        game->selected_row = 0;
        game->selected_col = 0;
        game->notes_mode = false;
        game_set_state(game, STATE_PLAYING);
        game_set_status(game, "Saved game loaded.", false, 2.5f);
        return true;
    }

    game->has_saved_game = file_save_exists(SAVE_FILE_PATH);
    game_set_status(game, "Save file is missing or corrupted.", true, 3.5f);
    return false;
}

/*
 * Fills *out_cell with complete metadata for (row, col).
 * Demonstrates returning structured data through an output pointer.
 */
bool game_get_cell(const Game *game, int row, int col, Cell *out_cell) {
    if (game == NULL || out_cell == NULL || !is_valid_coord(row, col)) {
        return false;
    }

    out_cell->row = row;
    out_cell->col = col;
    out_cell->value = game->grid.current[row][col];
    out_cell->is_given = sudoku_is_given(&game->grid, row, col);
    out_cell->has_conflict = game->grid.conflicts[row][col];
    return true;
}

/* Copies a feedback message safely into game->status_msg. */
void game_set_status(Game *game, const char *message, bool is_error, float duration) {
    if (game == NULL || message == NULL) {
        return;
    }

    snprintf(game->status_msg, STATUS_MSG_LEN, "%s", message);
    game->status_is_error = is_error;
    game->status_timer = duration;
}

/* Returns a human-readable label for a GameState enum value. */
const char *game_state_name(GameState state) {
    switch (state) {
        case STATE_MAIN_MENU:
            return "MAIN_MENU";
        case STATE_DIFFICULTY:
            return "DIFFICULTY";
        case STATE_PLAYING:
            return "PLAYING";
        case STATE_PAUSED:
            return "PAUSED";
        case STATE_VICTORY:
            return "VICTORY";
        case STATE_GAME_OVER:
            return "GAME_OVER";
        default:
            return "UNKNOWN";
    }
}
