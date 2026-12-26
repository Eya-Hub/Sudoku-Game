#ifndef TYPES_H
#define TYPES_H

#include <stdbool.h>

/* Core board dimensions */
#define GRID_SIZE 9
#define SUBGRID_SIZE 3
#define TOTAL_CELLS (GRID_SIZE * GRID_SIZE)

/* Difficulty clue targets (out of 81 cells) */
#define EASY_CLUES 40
#define MEDIUM_CLUES 32
#define HARD_CLUES 25

/* Difficulty levels available in the game */
typedef enum {
    DIFF_EASY = 0,
    DIFF_MEDIUM = 1,
    DIFF_HARD = 2
} Difficulty;

/* Represents a single logical cell on the Sudoku board */
typedef struct {
    int row;
    int col;
    int value;          /* 0 = empty, 1..9 = placed digit */
    bool is_given;      /* true if part of the initial puzzle (locked) */
    bool has_conflict;  /* true if value duplicates row, col, or 3x3 box */
} Cell;

/* Stores the complete Sudoku puzzle state using 2D arrays */
typedef struct {
    int initial[GRID_SIZE][GRID_SIZE];      /* Locked starting clues (0 = empty) */
    int current[GRID_SIZE][GRID_SIZE];      /* Live board shown to the player */
    int solution[GRID_SIZE][GRID_SIZE];     /* Valid complete solution */
    bool conflicts[GRID_SIZE][GRID_SIZE];   /* Rule-violation flags for each cell */
} SudokuGrid;

#endif /* TYPES_H */
