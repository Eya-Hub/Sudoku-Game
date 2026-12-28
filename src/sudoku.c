#include "sudoku.h"

#include <stdio.h>
#include <stdlib.h>

/* Shuffles an integer array in place using the Fisher-Yates algorithm. */
static void shuffle_array(int *arr, int length) {
    for (int i = length - 1; i > 0; i--) {
        int j = rand() % (i + 1);
        int temp = arr[i];
        arr[i] = arr[j];
        arr[j] = temp;
    }
}

/* Returns true if (row, col) is inside the 9x9 board. */
static bool is_in_bounds(int row, int col) {
    return row >= 0 && row < GRID_SIZE && col >= 0 && col < GRID_SIZE;
}

/*
 * Returns true if the non-zero value at (row, col) appears more than once
 * in its row, column, or 3x3 subgrid.
 */
static bool cell_has_duplicate(const int board[GRID_SIZE][GRID_SIZE], int row, int col) {
    int value = board[row][col];
    if (value == 0) {
        return false;
    }

    /* Check row and column */
    for (int i = 0; i < GRID_SIZE; i++) {
        if (i != col && board[row][i] == value) {
            return true;
        }
        if (i != row && board[i][col] == value) {
            return true;
        }
    }

    /* Check 3x3 subgrid */
    int box_start_row = (row / SUBGRID_SIZE) * SUBGRID_SIZE;
    int box_start_col = (col / SUBGRID_SIZE) * SUBGRID_SIZE;
    for (int r = box_start_row; r < box_start_row + SUBGRID_SIZE; r++) {
        for (int c = box_start_col; c < box_start_col + SUBGRID_SIZE; c++) {
            if ((r != row || c != col) && board[r][c] == value) {
                return true;
            }
        }
    }

    return false;
}

/* Resets all grid arrays, conflict flags, and pencil notes to zero/false. */
void sudoku_clear(SudokuGrid *grid) {
    if (grid == NULL) {
        return;
    }

    for (int r = 0; r < GRID_SIZE; r++) {
        for (int c = 0; c < GRID_SIZE; c++) {
            grid->initial[r][c] = 0;
            grid->current[r][c] = 0;
            grid->solution[r][c] = 0;
            grid->conflicts[r][c] = false;
            for (int d = 0; d < GRID_SIZE; d++) {
                grid->notes[r][c][d] = false;
            }
        }
    }
}

/*
 * Checks whether placing 'value' (1..9) into an empty cell (row, col)
 * obeys all three Sudoku uniqueness rules.
 */
bool sudoku_is_valid_placement(const int board[GRID_SIZE][GRID_SIZE], int row, int col, int value) {
    if (board == NULL || !is_in_bounds(row, col) || value < 1 || value > GRID_SIZE) {
        return false;
    }

    /* Check row and column */
    for (int i = 0; i < GRID_SIZE; i++) {
        if (board[row][i] == value || board[i][col] == value) {
            return false;
        }
    }

    /* Check 3x3 subgrid */
    int box_start_row = (row / SUBGRID_SIZE) * SUBGRID_SIZE;
    int box_start_col = (col / SUBGRID_SIZE) * SUBGRID_SIZE;
    for (int r = box_start_row; r < box_start_row + SUBGRID_SIZE; r++) {
        for (int c = box_start_col; c < box_start_col + SUBGRID_SIZE; c++) {
            if (board[r][c] == value) {
                return false;
            }
        }
    }

    return true;
}

/*
 * Recursively fills 'board' using backtracking with shuffled candidate
 * digits so every run produces a different valid solved Sudoku grid.
 */
bool sudoku_fill_solved(int board[GRID_SIZE][GRID_SIZE]) {
    if (board == NULL) {
        return false;
    }

    for (int r = 0; r < GRID_SIZE; r++) {
        for (int c = 0; c < GRID_SIZE; c++) {
            if (board[r][c] == 0) {
                int digits[GRID_SIZE] = {1, 2, 3, 4, 5, 6, 7, 8, 9};
                shuffle_array(digits, GRID_SIZE);

                for (int i = 0; i < GRID_SIZE; i++) {
                    int candidate = digits[i];
                    if (sudoku_is_valid_placement(board, r, c, candidate)) {
                        board[r][c] = candidate;

                        if (sudoku_fill_solved(board)) {
                            return true;
                        }

                        /* Backtrack: undo choice if it led to a dead end */
                        board[r][c] = 0;
                    }
                }

                return false;
            }
        }
    }

    /* Every cell is filled validly */
    return true;
}

/*
 * Removes exactly 'cells_to_remove' distinct cells from 'board' by
 * shuffling an array of all 81 cell indices (0..80).
 */
void sudoku_remove_cells(int board[GRID_SIZE][GRID_SIZE], int cells_to_remove) {
    if (board == NULL) {
        return;
    }

    if (cells_to_remove < 0) {
        cells_to_remove = 0;
    }
    if (cells_to_remove > TOTAL_CELLS) {
        cells_to_remove = TOTAL_CELLS;
    }

    int positions[TOTAL_CELLS];
    for (int i = 0; i < TOTAL_CELLS; i++) {
        positions[i] = i;
    }
    shuffle_array(positions, TOTAL_CELLS);

    for (int i = 0; i < cells_to_remove; i++) {
        int r = positions[i] / GRID_SIZE;
        int c = positions[i] % GRID_SIZE;
        board[r][c] = 0;
    }
}

/* Generates a complete solution, masks cells for the chosen difficulty, and resets current. */
void sudoku_generate(SudokuGrid *grid, Difficulty difficulty) {
    if (grid == NULL) {
        return;
    }

    sudoku_clear(grid);

    /* 1. Build a valid complete 9x9 solution */
    sudoku_fill_solved(grid->solution);

    /* 2. Copy solution into initial and remove cells based on difficulty */
    for (int r = 0; r < GRID_SIZE; r++) {
        for (int c = 0; c < GRID_SIZE; c++) {
            grid->initial[r][c] = grid->solution[r][c];
        }
    }
    sudoku_remove_cells(grid->initial, sudoku_get_cells_to_remove(difficulty));

    /* 3. Start current board as a copy of initial clues */
    sudoku_reset_to_initial(grid);
}

/* Restores current[] from initial[] and clears all conflict flags and notes. */
void sudoku_reset_to_initial(SudokuGrid *grid) {
    if (grid == NULL) {
        return;
    }

    for (int r = 0; r < GRID_SIZE; r++) {
        for (int c = 0; c < GRID_SIZE; c++) {
            grid->current[r][c] = grid->initial[r][c];
            grid->conflicts[r][c] = false;
            for (int d = 0; d < GRID_SIZE; d++) {
                grid->notes[r][c][d] = false;
            }
        }
    }
}

/* Clears all pencil notes inside a single cell. */
void sudoku_clear_cell_notes(SudokuGrid *grid, int row, int col) {
    if (grid == NULL || !is_in_bounds(row, col)) {
        return;
    }

    for (int d = 0; d < GRID_SIZE; d++) {
        grid->notes[row][col][d] = false;
    }
}

/* Removes a placed digit's pencil mark from its row, column, and 3x3 subgrid. */
void sudoku_remove_note_from_peers(SudokuGrid *grid, int row, int col, int value) {
    if (grid == NULL || !is_in_bounds(row, col) || value < 1 || value > GRID_SIZE) {
        return;
    }

    int idx = value - 1;

    for (int i = 0; i < GRID_SIZE; i++) {
        grid->notes[row][i][idx] = false;
        grid->notes[i][col][idx] = false;
    }

    int box_start_row = (row / SUBGRID_SIZE) * SUBGRID_SIZE;
    int box_start_col = (col / SUBGRID_SIZE) * SUBGRID_SIZE;
    for (int r = box_start_row; r < box_start_row + SUBGRID_SIZE; r++) {
        for (int c = box_start_col; c < box_start_col + SUBGRID_SIZE; c++) {
            grid->notes[r][c][idx] = false;
        }
    }
}

/* Recomputes conflict flags for all 81 cells in grid->current. */
void sudoku_update_conflicts(SudokuGrid *grid) {
    if (grid == NULL) {
        return;
    }

    for (int r = 0; r < GRID_SIZE; r++) {
        for (int c = 0; c < GRID_SIZE; c++) {
            grid->conflicts[r][c] = cell_has_duplicate(grid->current, r, c);
        }
    }
}

/* Returns true if (row, col) is a locked starting clue. */
bool sudoku_is_given(const SudokuGrid *grid, int row, int col) {
    if (grid == NULL || !is_in_bounds(row, col)) {
        return false;
    }

    return grid->initial[row][col] != 0;
}

/* Returns true if all 81 cells hold 1..9 with zero rule conflicts. */
bool sudoku_is_complete(const SudokuGrid *grid) {
    if (grid == NULL) {
        return false;
    }

    for (int r = 0; r < GRID_SIZE; r++) {
        for (int c = 0; c < GRID_SIZE; c++) {
            int value = grid->current[r][c];
            if (value < 1 || value > GRID_SIZE) {
                return false;
            }
            if (cell_has_duplicate(grid->current, r, c)) {
                return false;
            }
        }
    }

    return true;
}

/* Counts how many cells in grid->current are still empty (0). */
int sudoku_count_empty(const SudokuGrid *grid) {
    if (grid == NULL) {
        return TOTAL_CELLS;
    }

    int empty = 0;
    for (int r = 0; r < GRID_SIZE; r++) {
        for (int c = 0; c < GRID_SIZE; c++) {
            if (grid->current[r][c] == 0) {
                empty++;
            }
        }
    }

    return empty;
}

/* Maps a Difficulty enum value to the number of cells to remove. */
int sudoku_get_cells_to_remove(Difficulty difficulty) {
    switch (difficulty) {
        case DIFF_EASY:
            return TOTAL_CELLS - EASY_CLUES;     /* 41 removed, 40 clues */
        case DIFF_MEDIUM:
            return TOTAL_CELLS - MEDIUM_CLUES;   /* 49 removed, 32 clues */
        case DIFF_HARD:
            return TOTAL_CELLS - HARD_CLUES;     /* 56 removed, 25 clues */
        default:
            return TOTAL_CELLS - EASY_CLUES;
    }
}

/* Returns a readable label for the given difficulty. */
const char *sudoku_difficulty_name(Difficulty difficulty) {
    switch (difficulty) {
        case DIFF_EASY:
            return "Easy";
        case DIFF_MEDIUM:
            return "Medium";
        case DIFF_HARD:
            return "Hard";
        default:
            return "Unknown";
    }
}

/*
 * Prints a 9x9 board to the console with 3x3 borders.
 * Empty cells show '.', and conflicting cells (if provided) show '!'.
 */
void sudoku_print_board(const int board[GRID_SIZE][GRID_SIZE],
                        const bool conflicts[GRID_SIZE][GRID_SIZE]) {
    if (board == NULL) {
        return;
    }

    printf("+---------+---------+---------+\n");
    for (int r = 0; r < GRID_SIZE; r++) {
        printf("|");
        for (int c = 0; c < GRID_SIZE; c++) {
            int val = board[r][c];
            char mark = (conflicts != NULL && conflicts[r][c]) ? '!' : ' ';
            if (val == 0) {
                printf(" . ");
            } else {
                printf(" %d%c", val, mark);
            }

            if ((c + 1) % SUBGRID_SIZE == 0) {
                printf("|");
            }
        }
        printf("\n");

        if ((r + 1) % SUBGRID_SIZE == 0) {
            printf("+---------+---------+---------+\n");
        }
    }
}
