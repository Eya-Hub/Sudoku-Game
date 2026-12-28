#ifndef SUDOKU_H
#define SUDOKU_H

#include "types.h"

/* Grid initialization & generation */
void sudoku_clear(SudokuGrid *grid);
void sudoku_generate(SudokuGrid *grid, Difficulty difficulty);
bool sudoku_fill_solved(int board[GRID_SIZE][GRID_SIZE]);
void sudoku_remove_cells(int board[GRID_SIZE][GRID_SIZE], int cells_to_remove);
void sudoku_reset_to_initial(SudokuGrid *grid);

/* Pencil note helpers */
void sudoku_clear_cell_notes(SudokuGrid *grid, int row, int col);
void sudoku_remove_note_from_peers(SudokuGrid *grid, int row, int col, int value);

/* Validation & inspection */
bool sudoku_is_valid_placement(const int board[GRID_SIZE][GRID_SIZE], int row, int col, int value);
void sudoku_update_conflicts(SudokuGrid *grid);
bool sudoku_is_given(const SudokuGrid *grid, int row, int col);
bool sudoku_is_complete(const SudokuGrid *grid);
int sudoku_count_empty(const SudokuGrid *grid);

/* Difficulty helpers */
int sudoku_get_cells_to_remove(Difficulty difficulty);
const char *sudoku_difficulty_name(Difficulty difficulty);

/* Console display helper (used during Phases 2-5 testing) */
void sudoku_print_board(const int board[GRID_SIZE][GRID_SIZE],
                        const bool conflicts[GRID_SIZE][GRID_SIZE]);

#endif /* SUDOKU_H */
