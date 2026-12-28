/*
 * Phase 5 Interactive Console Verification
 * Adds plain-text Save / Load persistence (fopen/fprintf/fgets/fscanf/fclose)
 * with corruption detection on top of Phases 2-4.
 */

#include <stdio.h>
#include <stdlib.h>
#include <time.h>

#include "game.h"
#include "linked_list.h"
#include "sudoku.h"

#define INPUT_BUF_SIZE 64

/* Prints the 9x9 board with 1-based row/column coordinates and markers. */
static void print_game_board(const Game *game) {
    printf("\n    1  2  3   4  5  6   7  8  9\n");
    printf("  +---------+---------+---------+\n");

    for (int r = 0; r < GRID_SIZE; r++) {
        printf("%d |", r + 1);
        for (int c = 0; c < GRID_SIZE; c++) {
            Cell cell;
            if (!game_get_cell(game, r, c, &cell)) {
                continue;
            }

            char suffix = ' ';
            if (cell.has_conflict) {
                suffix = '!';
            } else if (cell.is_given) {
                suffix = '*';
            }

            if (cell.value == 0) {
                printf(" . ");
            } else {
                printf(" %d%c", cell.value, suffix);
            }

            if ((c + 1) % SUBGRID_SIZE == 0) {
                printf("|");
            }
        }
        printf("\n");

        if ((r + 1) % SUBGRID_SIZE == 0) {
            printf("  +---------+---------+---------+\n");
        }
    }

    printf("Legend: * = given (locked), ! = conflict\n");
    printf("State: %s | Difficulty: %s | Empty: %d | Mistakes: %d/%d | Undo: %d | Saved: %s\n",
           game_state_name(game->state),
           sudoku_difficulty_name(game->difficulty),
           sudoku_count_empty(&game->grid),
           game->mistakes,
           MAX_MISTAKES,
           game->history.count,
           game->has_saved_game ? "Yes" : "No");

    if (game->status_msg[0] != '\0') {
        printf("Status: [%s] %s\n",
               game->status_is_error ? "ERROR" : "OK",
               game->status_msg);
    }
}

static void print_commands(void) {
    printf("\nCommands (row & col are 1..9):\n");
    printf("  p <r> <c> <v>   Place digit v (1..9) at (row r, col c)\n");
    printf("  e <r> <c>       Erase digit at (row r, col c)\n");
    printf("  u               Undo last move (pops linked list head)\n");
    printf("  l               Print undo linked list chain (head -> NULL)\n");
    printf("  i <r> <c>       Inspect cell details (Cell struct)\n");
    printf("  s               Save current game to saves/savegame.txt\n");
    printf("  o               Open/load saved game from saves/savegame.txt\n");
    printf("  r               Restart current puzzle\n");
    printf("  n <1|2|3>       New game (1=Easy, 2=Medium, 3=Hard)\n");
    printf("  h               Show this command list\n");
    printf("  q               Quit\n");
}

static Difficulty parse_difficulty(int choice) {
    switch (choice) {
        case 2:
            return DIFF_MEDIUM;
        case 3:
            return DIFF_HARD;
        default:
            return DIFF_EASY;
    }
}

static void prompt_difficulty(Game *game) {
    char buffer[INPUT_BUF_SIZE];
    int choice = 1;

    game_set_state(game, STATE_DIFFICULTY);
    printf("Select difficulty (1=Easy, 2=Medium, 3=Hard) [default 1]: ");
    if (fgets(buffer, sizeof(buffer), stdin) != NULL) {
        int parsed = 0;
        if (sscanf(buffer, "%d", &parsed) == 1 && parsed >= 1 && parsed <= 3) {
            choice = parsed;
        }
    }

    game_start_new(game, parse_difficulty(choice));
}

int main(void) {
    srand((unsigned int)time(NULL));

    Game game;
    game_init(&game);

    printf("=== Sudoku Phase 5 Interactive Console (Save/Load + Undo) ===\n");
    prompt_difficulty(&game);
    print_commands();

    char line[INPUT_BUF_SIZE];
    while (!game.should_exit) {
        print_game_board(&game);
        printf("\n> ");

        if (fgets(line, sizeof(line), stdin) == NULL) {
            break;
        }

        char cmd = '\0';
        if (sscanf(line, " %c", &cmd) != 1) {
            continue;
        }

        int r = 0;
        int c = 0;
        int v = 0;

        if (cmd == 'q' || cmd == 'Q') {
            game.should_exit = true;
            printf("Exiting console game.\n");
        } else if (cmd == 'h' || cmd == 'H') {
            print_commands();
        } else if (cmd == 'p' || cmd == 'P') {
            if (sscanf(line, " %*c %d %d %d", &r, &c, &v) == 3) {
                if (game_select_cell(&game, r - 1, c - 1)) {
                    game_place_number(&game, v);
                } else {
                    game_set_status(&game, "Row and col must be between 1 and 9.", true, 2.5f);
                }
            } else {
                game_set_status(&game, "Usage: p <row> <col> <value>", true, 2.5f);
            }
        } else if (cmd == 'e' || cmd == 'E') {
            if (sscanf(line, " %*c %d %d", &r, &c) == 2) {
                if (game_select_cell(&game, r - 1, c - 1)) {
                    game_erase_cell(&game);
                } else {
                    game_set_status(&game, "Row and col must be between 1 and 9.", true, 2.5f);
                }
            } else {
                game_set_status(&game, "Usage: e <row> <col>", true, 2.5f);
            }
        } else if (cmd == 'u' || cmd == 'U') {
            game_undo_move(&game);
        } else if (cmd == 'l' || cmd == 'L') {
            history_print(&game.history);
        } else if (cmd == 'i' || cmd == 'I') {
            if (sscanf(line, " %*c %d %d", &r, &c) == 2) {
                Cell cell;
                if (game_get_cell(&game, r - 1, c - 1, &cell)) {
                    char msg[STATUS_MSG_LEN];
                    snprintf(msg, sizeof(msg),
                             "Cell(%d,%d) val=%d given=%s conflict=%s",
                             cell.row + 1, cell.col + 1, cell.value,
                             cell.is_given ? "true" : "false",
                             cell.has_conflict ? "true" : "false");
                    game_set_status(&game, msg, false, 3.0f);
                } else {
                    game_set_status(&game, "Row and col must be between 1 and 9.", true, 2.5f);
                }
            } else {
                game_set_status(&game, "Usage: i <row> <col>", true, 2.5f);
            }
        } else if (cmd == 's' || cmd == 'S') {
            game_save(&game);
        } else if (cmd == 'o' || cmd == 'O') {
            game_load(&game);
        } else if (cmd == 'r' || cmd == 'R') {
            game_restart(&game);
        } else if (cmd == 'n' || cmd == 'N') {
            if (sscanf(line, " %*c %d", &v) == 1 && v >= 1 && v <= 3) {
                game_start_new(&game, parse_difficulty(v));
            } else {
                prompt_difficulty(&game);
            }
        } else {
            game_set_status(&game, "Unknown command. Type 'h' for help.", true, 2.5f);
        }
    }

    /* Free all remaining linked list nodes before exiting */
    game_cleanup(&game);
    return 0;
}
