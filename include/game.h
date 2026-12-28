#ifndef GAME_H
#define GAME_H

#include "types.h"

/* Lifecycle */
void game_init(Game *game);
void game_cleanup(Game *game);
void game_update(Game *game, float delta_time);
void game_set_state(Game *game, GameState new_state);

/* Gameplay actions */
void game_start_new(Game *game, Difficulty difficulty);
bool game_select_cell(Game *game, int row, int col);
bool game_place_number(Game *game, int value);
bool game_erase_cell(Game *game);
bool game_undo_move(Game *game);
void game_restart(Game *game);

/* Pencil / Notes mode actions */
void game_toggle_notes_mode(Game *game);
bool game_toggle_note(Game *game, int value);

/* Audio setting toggle */
void game_toggle_music(Game *game);

/* Persistence actions */
bool game_save(Game *game);
bool game_load(Game *game);

/* Inspection & helpers */
bool game_get_cell(const Game *game, int row, int col, Cell *out_cell);
void game_set_status(Game *game, const char *message, bool is_error, float duration);
const char *game_state_name(GameState state);

#endif /* GAME_H */
