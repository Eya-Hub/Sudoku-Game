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

/* Gameplay rule limits */
#define MAX_MISTAKES 3

/* Buffer size for temporary HUD / console status messages */
#define STATUS_MSG_LEN 128

/* Shared GUI layout constants (used by menu, rendering, and input modules) */
#define WINDOW_WIDTH 900
#define WINDOW_HEIGHT 700
#define CELL_SIZE 60
#define BOARD_SIZE (GRID_SIZE * CELL_SIZE)
#define BOARD_X 50
#define BOARD_Y 90

/* Button counts per screen */
#define MAIN_MENU_BUTTON_COUNT 3
#define DIFF_MENU_BUTTON_COUNT 4
#define HUD_BUTTON_COUNT 5
#define PAUSE_BUTTON_COUNT 4
#define VICTORY_BUTTON_COUNT 3
#define GAME_OVER_BUTTON_COUNT 3

/* High-level application screens */
typedef enum {
    STATE_MAIN_MENU = 0,
    STATE_DIFFICULTY = 1,
    STATE_PLAYING = 2,
    STATE_PAUSED = 3,
    STATE_VICTORY = 4,
    STATE_GAME_OVER = 5
} GameState;

/* Logical actions triggered by clickable UI buttons */
typedef enum {
    ACTION_NONE = 0,
    ACTION_OPEN_DIFFICULTY,
    ACTION_CONTINUE_GAME,
    ACTION_START_EASY,
    ACTION_START_MEDIUM,
    ACTION_START_HARD,
    ACTION_BACK_TO_MENU,
    ACTION_TOGGLE_NOTES,
    ACTION_UNDO,
    ACTION_SAVE,
    ACTION_RESTART,
    ACTION_OPEN_PAUSE,
    ACTION_RESUME,
    ACTION_TOGGLE_MUSIC,
    ACTION_EXIT
} MenuAction;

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

/* Stores the complete Sudoku puzzle state using multidimensional arrays */
typedef struct {
    int initial[GRID_SIZE][GRID_SIZE];                  /* Locked starting clues (0 = empty) */
    int current[GRID_SIZE][GRID_SIZE];                  /* Live board shown to the player */
    int solution[GRID_SIZE][GRID_SIZE];                 /* Valid complete solution */
    bool conflicts[GRID_SIZE][GRID_SIZE];               /* Rule-violation flags for each cell */
    bool notes[GRID_SIZE][GRID_SIZE][GRID_SIZE];        /* Candidate pencil marks [r][c][digit-1] */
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

/* Reusable clickable UI button descriptor (no Raylib dependency) */
typedef struct {
    float x;
    float y;
    float width;
    float height;
    const char *label;
    MenuAction action;
} Button;

/* Holds button layouts and hover tracking for all screens */
typedef struct {
    Button main_buttons[MAIN_MENU_BUTTON_COUNT];
    Button diff_buttons[DIFF_MENU_BUTTON_COUNT];
    Button hud_buttons[HUD_BUTTON_COUNT];
    Button pause_buttons[PAUSE_BUTTON_COUNT];
    Button victory_buttons[VICTORY_BUTTON_COUNT];
    Button game_over_buttons[GAME_OVER_BUTTON_COUNT];
    Button music_button; /* Always-accessible top-right Music ON/OFF toggle */
    int hovered_index;   /* Index in active screen's button array, or -1 */
    bool music_hovered;  /* true when mouse hovers over music_button */
} MenuState;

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
    MenuState menu;

    /* Currently focused cell (0..8) */
    int selected_row;
    int selected_col;

    /* Session statistics & control flags */
    float elapsed_time;
    int mistakes;
    bool notes_mode;    /* true = keyboard 1-9 toggles pencil marks instead of placing */
    bool music_enabled; /* true = calm background music plays */
    bool has_saved_game;
    bool should_exit;

    /* Short-lived feedback message for player actions */
    char status_msg[STATUS_MSG_LEN];
    bool status_is_error;
    float status_timer;
} Game;

#endif /* TYPES_H */
