#include "linked_list.h"

#include <stdio.h>
#include <stdlib.h>

/* Initializes an empty undo history linked list. */
void history_init(MoveHistory *history) {
    if (history == NULL) {
        return;
    }

    history->head = NULL;
    history->count = 0;
}

/*
 * Allocates a new MoveNode on the heap and inserts it at the head (O(1) push).
 * Returns true on success, or false if memory allocation fails.
 */
bool history_push(MoveHistory *history, int row, int col, int prev_value, int new_value) {
    if (history == NULL) {
        return false;
    }

    MoveNode *new_node = (MoveNode *)malloc(sizeof(MoveNode));
    if (new_node == NULL) {
        return false;
    }

    new_node->data.row = row;
    new_node->data.col = col;
    new_node->data.prev_value = prev_value;
    new_node->data.new_value = new_value;

    /* Link the new node ahead of the current head */
    new_node->next = history->head;
    history->head = new_node;
    history->count++;
    return true;
}

/*
 * Removes the most recent MoveNode from the head (O(1) pop), copies its data
 * into *out_move, and releases the node's heap memory with free().
 * Returns false if the list is empty.
 */
bool history_pop(MoveHistory *history, MoveData *out_move) {
    if (history == NULL || history->head == NULL) {
        return false;
    }

    MoveNode *temp = history->head;
    if (out_move != NULL) {
        *out_move = temp->data;
    }

    history->head = temp->next;
    free(temp);
    history->count--;
    return true;
}

/* Returns true if no moves are currently stored in the undo list. */
bool history_is_empty(const MoveHistory *history) {
    return (history == NULL || history->head == NULL);
}

/* Frees every allocated node in the list to prevent memory leaks. */
void history_clear(MoveHistory *history) {
    if (history == NULL) {
        return;
    }

    MoveNode *current = history->head;
    while (current != NULL) {
        /* Save next pointer BEFORE freeing current (avoids use-after-free) */
        MoveNode *next = current->next;
        free(current);
        current = next;
    }

    history->head = NULL;
    history->count = 0;
}

/* Prints all nodes from head (latest move) to NULL (oldest move). */
void history_print(const MoveHistory *history) {
    if (history == NULL || history->head == NULL) {
        printf("Undo list (0 nodes): head -> NULL\n");
        return;
    }

    printf("Undo list (%d node%s):\n  head",
           history->count,
           (history->count == 1) ? "" : "s");

    const MoveNode *current = history->head;
    while (current != NULL) {
        printf(" -> [r%d,c%d: %d->%d]",
               current->data.row + 1,
               current->data.col + 1,
               current->data.prev_value,
               current->data.new_value);
        current = current->next;
    }
    printf(" -> NULL\n");
}
