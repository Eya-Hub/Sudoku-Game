#ifndef FILE_MANAGER_H
#define FILE_MANAGER_H

#include "types.h"

/* Default relative save file path (inside project's saves/ directory) */
#define SAVE_FILE_PATH "saves/savegame.txt"
#define SAVE_FORMAT_HEADER "SUDOKU_SAVE_V2"
#define SAVE_FORMAT_HEADER_V1 "SUDOKU_SAVE_V1"

/* Persistence API */
bool file_save_exists(const char *filepath);
bool file_save_game(const char *filepath, const Game *game);
bool file_load_game(const char *filepath, Game *game);

#endif /* FILE_MANAGER_H */
