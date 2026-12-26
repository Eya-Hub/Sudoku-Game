#ifndef LINKED_LIST_H
#define LINKED_LIST_H

#include "types.h"

/* Singly linked list operations for the LIFO undo stack */
void history_init(MoveHistory *history);
bool history_push(MoveHistory *history, int row, int col, int prev_value, int new_value);
bool history_pop(MoveHistory *history, MoveData *out_move);
bool history_is_empty(const MoveHistory *history);
void history_clear(MoveHistory *history);

/* Console debug helper: prints the linked list chain from head to NULL */
void history_print(const MoveHistory *history);

#endif /* LINKED_LIST_H */
