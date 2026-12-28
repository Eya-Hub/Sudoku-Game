#include "file_manager.h"

#include <stdio.h>
#include <string.h>

#include "linked_list.h"
#include "sudoku.h"

#define LINE_BUF_SIZE 128

/*
 * Reads one line using fgets() and strips trailing '\r' / '\n'.
 * Returns false on EOF or if a line exceeds the buffer length.
 */
static bool read_trimmed_line(FILE *fp, char *buffer, size_t size) {
    if (fgets(buffer, (int)size, fp) == NULL) {
        return false;
    }

    size_t len = strlen(buffer);
    while (len > 0 && (buffer[len - 1] == '\n' || buffer[len - 1] == '\r')) {
        buffer[--len] = '\0';
    }

    return true;
}

/* Writes a 9x9 integer grid as 9 space-separated rows using fprintf(). */
static bool file_write_grid(FILE *fp, const int grid[GRID_SIZE][GRID_SIZE]) {
    for (int r = 0; r < GRID_SIZE; r++) {
        for (int c = 0; c < GRID_SIZE; c++) {
            int written = fprintf(fp, "%d%s",
                                  grid[r][c],
                                  (c < GRID_SIZE - 1) ? " " : "");
            if (written < 0) {
                return false;
            }
        }
        if (fprintf(fp, "\n") < 0) {
            return false;
        }
    }
    return true;
}

/*
 * Reads 9 rows of exactly 9 integers into 'grid'.
 * Uses fgets() + sscanf() to detect missing values, extra trailing junk,
 * or out-of-range numbers.
 */
static bool file_read_grid(FILE *fp, int grid[GRID_SIZE][GRID_SIZE], bool require_nonzero) {
    char line[LINE_BUF_SIZE];
    int min_val = require_nonzero ? 1 : 0;

    for (int r = 0; r < GRID_SIZE; r++) {
        if (!read_trimmed_line(fp, line, sizeof(line))) {
            return false;
        }

        int row_vals[GRID_SIZE];
        char extra = '\0';
        int parsed = sscanf(line,
                            "%d %d %d %d %d %d %d %d %d %c",
                            &row_vals[0], &row_vals[1], &row_vals[2],
                            &row_vals[3], &row_vals[4], &row_vals[5],
                            &row_vals[6], &row_vals[7], &row_vals[8],
                            &extra);

        /* Must parse exactly 9 integers and NO unexpected trailing character */
        if (parsed != GRID_SIZE) {
            return false;
        }

        for (int c = 0; c < GRID_SIZE; c++) {
            if (row_vals[c] < min_val || row_vals[c] > GRID_SIZE) {
                return false;
            }
            grid[r][c] = row_vals[c];
        }
    }

    return true;
}

/* Checks safely whether a save file exists and can be opened for reading. */
bool file_save_exists(const char *filepath) {
    if (filepath == NULL) {
        return false;
    }

    FILE *fp = fopen(filepath, "r");
    if (fp == NULL) {
        return false;
    }

    fclose(fp);
    return true;
}

/*
 * Saves the current Sudoku state to a plain-text file using fopen/fprintf/fclose.
 * Returns true on success, false if opening or writing fails.
 */
bool file_save_game(const char *filepath, const Game *game) {
    if (filepath == NULL || game == NULL) {
        return false;
    }

    FILE *fp = fopen(filepath, "w");
    if (fp == NULL) {
        return false;
    }

    bool ok = true;
    ok = ok && (fprintf(fp, "%s\n", SAVE_FORMAT_HEADER) >= 0);
    ok = ok && (fprintf(fp, "DIFFICULTY %d\n", (int)game->difficulty) >= 0);
    ok = ok && (fprintf(fp, "ELAPSED_TIME %.2f\n", (double)game->elapsed_time) >= 0);
    ok = ok && (fprintf(fp, "MISTAKES %d\n", game->mistakes) >= 0);

    ok = ok && (fprintf(fp, "INITIAL\n") >= 0);
    ok = ok && file_write_grid(fp, game->grid.initial);

    ok = ok && (fprintf(fp, "CURRENT\n") >= 0);
    ok = ok && file_write_grid(fp, game->grid.current);

    ok = ok && (fprintf(fp, "SOLUTION\n") >= 0);
    ok = ok && file_write_grid(fp, game->grid.solution);

    /* Save active pencil notes as "NOTES <count>" followed by "r c d" lines */
    int note_count = 0;
    for (int r = 0; r < GRID_SIZE; r++) {
        for (int c = 0; c < GRID_SIZE; c++) {
            for (int d = 0; d < GRID_SIZE; d++) {
                if (game->grid.notes[r][c][d]) {
                    note_count++;
                }
            }
        }
    }
    ok = ok && (fprintf(fp, "NOTES %d\n", note_count) >= 0);
    for (int r = 0; r < GRID_SIZE && ok; r++) {
        for (int c = 0; c < GRID_SIZE && ok; c++) {
            for (int d = 0; d < GRID_SIZE && ok; d++) {
                if (game->grid.notes[r][c][d]) {
                    ok = ok && (fprintf(fp, "%d %d %d\n", r, c, d + 1) >= 0);
                }
            }
        }
    }

    if (fclose(fp) != 0) {
        ok = false;
    }

    return ok;
}

/*
 * Loads and strictly validates a saved Sudoku game from a plain-text file.
 * Reads into temporary structures first so a corrupted file never overwrites
 * the live game state.
 */
bool file_load_game(const char *filepath, Game *game) {
    if (filepath == NULL || game == NULL) {
        return false;
    }

    FILE *fp = fopen(filepath, "r");
    if (fp == NULL) {
        return false;
    }

    char line[LINE_BUF_SIZE];
    char extra = '\0';
    int difficulty = -1;
    float elapsed_time = -1.0f;
    int mistakes = -1;
    SudokuGrid temp_grid;
    sudoku_clear(&temp_grid);

    bool ok = false;

    do {
        /* 1. Validate format signature (supports both V1 and V2 saves) */
        if (!read_trimmed_line(fp, line, sizeof(line))) {
            break;
        }
        bool is_v2 = (strcmp(line, SAVE_FORMAT_HEADER) == 0);
        bool is_v1 = (strcmp(line, SAVE_FORMAT_HEADER_V1) == 0);
        if (!is_v1 && !is_v2) {
            break;
        }

        /* 2. Parse metadata lines */
        if (!read_trimmed_line(fp, line, sizeof(line)) ||
            sscanf(line, "DIFFICULTY %d %c", &difficulty, &extra) != 1 ||
            difficulty < DIFF_EASY || difficulty > DIFF_HARD) {
            break;
        }

        if (!read_trimmed_line(fp, line, sizeof(line)) ||
            sscanf(line, "ELAPSED_TIME %f %c", &elapsed_time, &extra) != 1 ||
            elapsed_time < 0.0f) {
            break;
        }

        if (!read_trimmed_line(fp, line, sizeof(line)) ||
            sscanf(line, "MISTAKES %d %c", &mistakes, &extra) != 1 ||
            mistakes < 0) {
            break;
        }

        /* 3. Read all three 9x9 sections in order */
        if (!read_trimmed_line(fp, line, sizeof(line)) ||
            strcmp(line, "INITIAL") != 0 ||
            !file_read_grid(fp, temp_grid.initial, false)) {
            break;
        }

        if (!read_trimmed_line(fp, line, sizeof(line)) ||
            strcmp(line, "CURRENT") != 0 ||
            !file_read_grid(fp, temp_grid.current, false)) {
            break;
        }

        if (!read_trimmed_line(fp, line, sizeof(line)) ||
            strcmp(line, "SOLUTION") != 0 ||
            !file_read_grid(fp, temp_grid.solution, true)) {
            break;
        }

        /* 4. Verify initial clues match both current and solution */
        bool clues_consistent = true;
        for (int r = 0; r < GRID_SIZE && clues_consistent; r++) {
            for (int c = 0; c < GRID_SIZE; c++) {
                int clue = temp_grid.initial[r][c];
                if (clue != 0 &&
                    (temp_grid.current[r][c] != clue ||
                     temp_grid.solution[r][c] != clue)) {
                    clues_consistent = false;
                    break;
                }
            }
        }
        if (!clues_consistent) {
            break;
        }

        /* 5. Verify saved solution is actually a valid completed Sudoku board */
        SudokuGrid solution_check;
        sudoku_clear(&solution_check);
        for (int r = 0; r < GRID_SIZE; r++) {
            for (int c = 0; c < GRID_SIZE; c++) {
                solution_check.current[r][c] = temp_grid.solution[r][c];
            }
        }
        if (!sudoku_is_complete(&solution_check)) {
            break;
        }

        /* 6. Read optional V2 pencil notes section */
        if (is_v2) {
            int note_count = -1;
            if (!read_trimmed_line(fp, line, sizeof(line)) ||
                sscanf(line, "NOTES %d %c", &note_count, &extra) != 1 ||
                note_count < 0 || note_count > TOTAL_CELLS * GRID_SIZE) {
                break;
            }

            bool notes_ok = true;
            for (int i = 0; i < note_count; i++) {
                int nr = -1;
                int nc = -1;
                int nd = -1;
                if (!read_trimmed_line(fp, line, sizeof(line)) ||
                    sscanf(line, "%d %d %d %c", &nr, &nc, &nd, &extra) != 3 ||
                    nr < 0 || nr >= GRID_SIZE ||
                    nc < 0 || nc >= GRID_SIZE ||
                    nd < 1 || nd > GRID_SIZE) {
                    notes_ok = false;
                    break;
                }
                if (temp_grid.current[nr][nc] == 0) {
                    temp_grid.notes[nr][nc][nd - 1] = true;
                }
            }
            if (!notes_ok) {
                break;
            }
        }

        ok = true;
    } while (false);

    fclose(fp);

    if (!ok) {
        return false;
    }

    /* All checks passed: commit loaded state atomically */
    history_clear(&game->history);
    game->difficulty = (Difficulty)difficulty;
    game->elapsed_time = elapsed_time;
    game->mistakes = mistakes;
    game->grid = temp_grid;
    sudoku_update_conflicts(&game->grid);
    game->has_saved_game = true;
    return true;
}
