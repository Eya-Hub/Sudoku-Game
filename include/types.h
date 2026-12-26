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

/* Buffer size for temporary HUD / console status messages */
#define STATUS_MSG_LEN 128

/* High-level application screens */
typedef enum {
    STATE_MAIN_MENU = 0,
    STATE_DIFFICULTY = 1,
    STATE_PLAYING = 2,
    STATE_PAUSED = 3,
    STATE_VICTORY = 4
} GameState;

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

/* Plain payload describing a single editable player move */
typedef struct {
    int row;
    int col;
    int prev_value;
    int new_value;
} MoveData;

/* Self-referential node of the singly linked list (undo stack) */
typedef struct MoveNode {
    MoveData data;
    struct MoveNode *next;
} MoveNode;

/* Singly linked list wrapper acting as a LIFO undo stack */
typedef struct {
    MoveNode *head;     /* Points to the most recent move (NULL when empty) */
    int count;          /* Number of nodes currently allocated on the heap */
} MoveHistory;

/*
 * Root game context structure.
 * Passed by pointer (Game * / const Game *) across modules so functions
 * share and update the single source of truth without copying large arrays.
 */
typedef struct {
    GameState state;
    Difficulty difficulty;
    SudokuGrid grid;
    MoveHistory history;

    /* Currently focused cell (0..8) */
    int selected_row;
    int selected_col;

    /* Session statistics & control flags */
    float elapsed_time;
    int mistakes;
    bool has_saved_game;
    bool should_exit;

    /* Short-lived feedback message for player actions */
    char status_msg[STATUS_MSG_LEN];
    bool status_is_error;
    float status_timer;
} Game;

#endif /* TYPES_H */
