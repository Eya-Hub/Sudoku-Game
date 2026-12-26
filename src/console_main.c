/*
 * Phase 2 Console Verification Harness
 * Tests pure standard-C Sudoku generation, difficulty clue counts,
 * rule validation, conflict detection, and reset without Raylib.
 */

#include <stdio.h>
#include <stdlib.h>
#include <time.h>

#include "sudoku.h"

static void run_difficulty_test(Difficulty difficulty) {
    SudokuGrid grid;
    sudoku_generate(&grid, difficulty);

    int empty = sudoku_count_empty(&grid);
    int clues = TOTAL_CELLS - empty;
    int expected_clues = TOTAL_CELLS - sudoku_get_cells_to_remove(difficulty);

    printf("\n=== %s Puzzle (clues: %d, expected: %d, empty: %d) ===\n",
           sudoku_difficulty_name(difficulty), clues, expected_clues, empty);
    sudoku_print_board(grid.current, grid.conflicts);

    /* Verify solution board has zero empty cells and zero duplicates */
    SudokuGrid solution_check = grid;
    for (int r = 0; r < GRID_SIZE; r++) {
        for (int c = 0; c < GRID_SIZE; c++) {
            solution_check.current[r][c] = grid.solution[r][c];
        }
    }
    sudoku_update_conflicts(&solution_check);
    printf("Solution valid & complete? %s\n",
           sudoku_is_complete(&solution_check) ? "PASS" : "FAIL");
    printf("Unsolved puzzle complete?  %s (expected: NO)\n",
           sudoku_is_complete(&grid) ? "FAIL (YES)" : "PASS (NO)");
}

static void run_conflict_and_reset_test(void) {
    SudokuGrid grid;
    sudoku_generate(&grid, DIFF_EASY);

    /* Pick the first empty cell and deliberately copy another value from the same row */
    int target_row = -1;
    int target_col = -1;
    int duplicate_val = 0;

    for (int r = 0; r < GRID_SIZE && target_row == -1; r++) {
        for (int c = 0; c < GRID_SIZE; c++) {
            if (!sudoku_is_given(&grid, r, c)) {
                /* Find a non-zero digit already in the same row */
                for (int k = 0; k < GRID_SIZE; k++) {
                    if (grid.current[r][k] != 0) {
                        target_row = r;
                        target_col = c;
                        duplicate_val = grid.current[r][k];
                        break;
                    }
                }
                if (target_row != -1) {
                    break;
                }
            }
        }
    }

    printf("\n=== Conflict Detection & Reset Test ===\n");
    if (target_row != -1) {
        printf("Inserting duplicate %d at (row=%d, col=%d)...\n",
               duplicate_val, target_row, target_col);
        grid.current[target_row][target_col] = duplicate_val;
        sudoku_update_conflicts(&grid);

        printf("Conflict flagged on inserted cell? %s\n",
               grid.conflicts[target_row][target_col] ? "PASS" : "FAIL");
        sudoku_print_board(grid.current, grid.conflicts);

        /* Test reset restores clean initial board */
        sudoku_reset_to_initial(&grid);
        printf("After reset -> cell value is %d (expected: 0), conflict: %s\n",
               grid.current[target_row][target_col],
               grid.conflicts[target_row][target_col] ? "FAIL (true)" : "PASS (false)");
    } else {
        printf("SKIP: Could not find an empty cell with a row peer.\n");
    }
}

int main(void) {
    /* Seed random number generator once at program startup */
    srand((unsigned int)time(NULL));

    printf("=== Sudoku Phase 2 Logic Verification ===\n");

    run_difficulty_test(DIFF_EASY);
    run_difficulty_test(DIFF_MEDIUM);
    run_difficulty_test(DIFF_HARD);
    run_conflict_and_reset_test();

    printf("\nPhase 2 tests finished.\n");
    return 0;
}
