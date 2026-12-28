#include "rendering.h"

#include <stdio.h>

#include "linked_list.h"
#include "menu.h"
#include "raylib.h"
#include "sudoku.h"

/* Color palette */
static const Color COL_BG           = {244, 246, 250, 255};
static const Color COL_SURFACE      = {255, 255, 255, 255};
static const Color COL_LINE_THIN    = {203, 213, 225, 255};
static const Color COL_LINE_BOLD    = {30, 41, 59, 255};
static const Color COL_TEXT_DARK    = {15, 23, 42, 255};
static const Color COL_TEXT_MUTED   = {100, 116, 139, 255};
static const Color COL_PLAYER       = {29, 78, 216, 255};
static const Color COL_CONFLICT_BG  = {254, 226, 226, 255};
static const Color COL_CONFLICT_TXT = {220, 38, 38, 255};
static const Color COL_SEL_BG       = {191, 219, 254, 255};
static const Color COL_SEL_BORDER   = {37, 99, 235, 255};
static const Color COL_PEER_BG      = {232, 240, 254, 255};
static const Color COL_SAME_NUM_BG  = {212, 228, 252, 255};
static const Color COL_BTN_DEFAULT  = {37, 99, 235, 255};
static const Color COL_BTN_HOVER    = {29, 78, 216, 255};
static const Color COL_BTN_DISABLED = {203, 213, 225, 255};
static const Color COL_NOTES_ACTIVE = {13, 148, 136, 255};
static const Color COL_NOTES_HOVER  = {15, 118, 110, 255};
static const Color COL_NOTE_TEXT    = {71, 85, 105, 255};
static const Color COL_OVERLAY      = {15, 23, 42, 165};
static const Color COL_SUCCESS      = {22, 163, 74, 255};

/* Draws text horizontally centered inside a given X range. */
static void draw_centered_text(const char *text, int center_x, int y, int font_size, Color color) {
    int width = MeasureText(text, font_size);
    DrawText(text, center_x - width / 2, y, font_size, color);
}

/* Formats elapsed seconds into MM:SS. */
static void format_time(float seconds, char *buffer, size_t size) {
    if (seconds < 0.0f) {
        seconds = 0.0f;
    }
    int total = (int)seconds;
    int mins = total / 60;
    int secs = total % 60;
    snprintf(buffer, size, "%02d:%02d", mins, secs);
}

/* Opens the Raylib desktop window and locks target frame rate. */
void render_init_window(int width, int height, const char *title) {
    InitWindow(width, height, title);
    SetExitKey(KEY_NULL);   /* Use Exit button or window X, not accidental ESC */
    SetTargetFPS(60);
}

/* Closes the Raylib window and releases GPU resources. */
void render_close_window(void) {
    CloseWindow();
}

/* Draws a rounded button with hover and disabled visual states. */
void render_button(const Button *button, bool hovered, bool disabled) {
    if (button == NULL) {
        return;
    }

    Rectangle rect = {button->x, button->y, button->width, button->height};
    Color bg = disabled ? COL_BTN_DISABLED : (hovered ? COL_BTN_HOVER : COL_BTN_DEFAULT);
    Color fg = disabled ? COL_TEXT_MUTED : WHITE;

    DrawRectangleRounded(rect, 0.2f, 8, bg);

    if (!disabled) {
        DrawRectangleRoundedLinesEx(rect, 0.2f, 8, hovered ? 2.0f : 1.0f, COL_LINE_BOLD);
    }

    int font_size = 20;
    int text_w = MeasureText(button->label, font_size);
    int text_x = (int)(button->x + (button->width - (float)text_w) / 2.0f);
    int text_y = (int)(button->y + (button->height - (float)font_size) / 2.0f);
    DrawText(button->label, text_x, text_y, font_size, fg);
}

/* Draws the optional temporary status banner at the bottom or menu. */
static void draw_status_banner(const Game *game, int center_x, int y, int width) {
    if (game->status_msg[0] == '\0') {
        return;
    }

    Rectangle bar = {(float)(center_x - width / 2), (float)y, (float)width, 36.0f};
    Color bg = game->status_is_error ? COL_CONFLICT_BG : (Color){220, 252, 231, 255};
    Color fg = game->status_is_error ? COL_CONFLICT_TXT : COL_SUCCESS;

    DrawRectangleRounded(bar, 0.25f, 8, bg);
    DrawRectangleRoundedLinesEx(bar, 0.25f, 8, 1.0f, fg);
    draw_centered_text(game->status_msg, center_x, y + 9, 18, fg);
}

/* Renders the Main Menu screen. */
void render_main_menu(const Game *game) {
    int center_x = WINDOW_WIDTH / 2;

    /* Decorative subtle header band */
    DrawRectangle(0, 0, WINDOW_WIDTH, 10, COL_BTN_DEFAULT);

    draw_centered_text("SUDOKU", center_x, 120, 68, COL_LINE_BOLD);
    draw_centered_text("C11 & Raylib Academic Mini Project", center_x, 200, 20, COL_TEXT_MUTED);

    for (int i = 0; i < MAIN_MENU_BUTTON_COUNT; i++) {
        const Button *btn = &game->menu.main_buttons[i];
        bool disabled = (btn->action == ACTION_CONTINUE_GAME && !game->has_saved_game);
        bool hovered = (game->menu.hovered_index == i && !disabled);
        render_button(btn, hovered, disabled);
    }

    if (!game->has_saved_game) {
        draw_centered_text("No saved game found yet.", center_x, 515, 16, COL_TEXT_MUTED);
    }

    draw_status_banner(game, center_x, 555, 520);
}

/* Renders the Difficulty Selection screen. */
void render_difficulty_menu(const Game *game) {
    int center_x = WINDOW_WIDTH / 2;
    DrawRectangle(0, 0, WINDOW_WIDTH, 10, COL_BTN_DEFAULT);

    draw_centered_text("SELECT DIFFICULTY", center_x, 105, 38, COL_LINE_BOLD);
    draw_centered_text("Choose the number of starting clues", center_x, 155, 18, COL_TEXT_MUTED);

    for (int i = 0; i < DIFF_MENU_BUTTON_COUNT; i++) {
        const Button *btn = &game->menu.diff_buttons[i];
        bool hovered = (game->menu.hovered_index == i);
        render_button(btn, hovered, false);
    }
}

/* Renders the 9x9 Sudoku board with cell highlights, digits, and bold 3x3 borders. */
void render_grid(const Game *game) {
    int sel_r = game->selected_row;
    int sel_c = game->selected_col;
    int sel_val = game->grid.current[sel_r][sel_c];
    int sel_box_r = sel_r / SUBGRID_SIZE;
    int sel_box_c = sel_c / SUBGRID_SIZE;

    /* Draw base white board shadow and surface */
    DrawRectangle(BOARD_X + 4, BOARD_Y + 4, BOARD_SIZE, BOARD_SIZE, (Color){203, 213, 225, 140});
    DrawRectangle(BOARD_X, BOARD_Y, BOARD_SIZE, BOARD_SIZE, COL_SURFACE);

    /* Draw cell backgrounds and digits */
    for (int r = 0; r < GRID_SIZE; r++) {
        for (int c = 0; c < GRID_SIZE; c++) {
            int x = BOARD_X + c * CELL_SIZE;
            int y = BOARD_Y + r * CELL_SIZE;
            int value = game->grid.current[r][c];
            bool is_given = sudoku_is_given(&game->grid, r, c);
            bool has_conflict = game->grid.conflicts[r][c];
            bool is_selected = (r == sel_r && c == sel_c);
            bool is_peer = (r == sel_r || c == sel_c ||
                            (r / SUBGRID_SIZE == sel_box_r && c / SUBGRID_SIZE == sel_box_c));
            bool same_digit = (sel_val != 0 && value == sel_val && !is_selected);

            if (has_conflict) {
                DrawRectangle(x, y, CELL_SIZE, CELL_SIZE, COL_CONFLICT_BG);
            } else if (is_selected) {
                DrawRectangle(x, y, CELL_SIZE, CELL_SIZE, COL_SEL_BG);
            } else if (same_digit) {
                DrawRectangle(x, y, CELL_SIZE, CELL_SIZE, COL_SAME_NUM_BG);
            } else if (is_peer) {
                DrawRectangle(x, y, CELL_SIZE, CELL_SIZE, COL_PEER_BG);
            }

            if (value != 0) {
                char digit_str[2] = {(char)('0' + value), '\0'};
                int font_size = 32;
                int tw = MeasureText(digit_str, font_size);
                Color text_col = has_conflict ? COL_CONFLICT_TXT
                                              : (is_given ? COL_TEXT_DARK : COL_PLAYER);
                DrawText(digit_str,
                         x + (CELL_SIZE - tw) / 2,
                         y + (CELL_SIZE - font_size) / 2 + 1,
                         font_size,
                         text_col);
            } else {
                /* Render pencil notes in a neat 3x3 mini-grid inside empty cells */
                int sub_size = CELL_SIZE / SUBGRID_SIZE;
                for (int d = 0; d < GRID_SIZE; d++) {
                    if (!game->grid.notes[r][c][d]) {
                        continue;
                    }
                    int nr = d / SUBGRID_SIZE;
                    int nc = d % SUBGRID_SIZE;
                    char note_str[2] = {(char)('1' + d), '\0'};
                    int nf = 13;
                    int nw = MeasureText(note_str, nf);
                    Color note_col = (sel_val != 0 && (d + 1) == sel_val)
                                     ? COL_PLAYER
                                     : COL_NOTE_TEXT;
                    DrawText(note_str,
                             x + nc * sub_size + (sub_size - nw) / 2,
                             y + nr * sub_size + (sub_size - nf) / 2,
                             nf,
                             note_col);
                }
            }
        }
    }

    /* Draw thin cell grid lines */
    for (int i = 0; i <= GRID_SIZE; i++) {
        if (i % SUBGRID_SIZE == 0) {
            continue;
        }
        int offset = i * CELL_SIZE;
        DrawLine(BOARD_X + offset, BOARD_Y, BOARD_X + offset, BOARD_Y + BOARD_SIZE, COL_LINE_THIN);
        DrawLine(BOARD_X, BOARD_Y + offset, BOARD_X + BOARD_SIZE, BOARD_Y + offset, COL_LINE_THIN);
    }

    /* Draw bold 3x3 subgrid and outer border lines */
    for (int i = 0; i <= GRID_SIZE; i += SUBGRID_SIZE) {
        int offset = i * CELL_SIZE;
        DrawLineEx((Vector2){(float)(BOARD_X + offset), (float)BOARD_Y},
                   (Vector2){(float)(BOARD_X + offset), (float)(BOARD_Y + BOARD_SIZE)},
                   3.0f, COL_LINE_BOLD);
        DrawLineEx((Vector2){(float)BOARD_X, (float)(BOARD_Y + offset)},
                   (Vector2){(float)(BOARD_X + BOARD_SIZE), (float)(BOARD_Y + offset)},
                   3.0f, COL_LINE_BOLD);
    }

    /* Crisp focus outline around the currently selected cell */
    Rectangle sel_rect = {
        (float)(BOARD_X + sel_c * CELL_SIZE + 1),
        (float)(BOARD_Y + sel_r * CELL_SIZE + 1),
        (float)(CELL_SIZE - 2),
        (float)(CELL_SIZE - 2)
    };
    DrawRectangleLinesEx(sel_rect, 3.0f, COL_SEL_BORDER);
}

/* Renders the right-hand HUD stats card and action buttons. */
void render_hud(const Game *game) {
    Rectangle card = {620.0f, 90.0f, 235.0f, 196.0f};
    DrawRectangleRounded(card, 0.08f, 8, COL_SURFACE);
    DrawRectangleRoundedLinesEx(card, 0.08f, 8, 1.5f, COL_LINE_THIN);

    char time_buf[16];
    format_time(game->elapsed_time, time_buf, sizeof(time_buf));

    char empty_buf[32];
    snprintf(empty_buf, sizeof(empty_buf), "Empty: %d", sudoku_count_empty(&game->grid));

    char mistake_buf[32];
    snprintf(mistake_buf, sizeof(mistake_buf), "Mistakes: %d / %d", game->mistakes, MAX_MISTAKES);

    char undo_buf[32];
    snprintf(undo_buf, sizeof(undo_buf), "Undo steps: %d", game->history.count);

    char diff_buf[32];
    snprintf(diff_buf, sizeof(diff_buf), "Level: %s", sudoku_difficulty_name(game->difficulty));

    DrawText(diff_buf, 640, 108, 22, COL_LINE_BOLD);
    DrawText(TextFormat("Time: %s", time_buf), 640, 144, 20, COL_PLAYER);
    DrawText(empty_buf, 640, 178, 19, COL_TEXT_DARK);
    DrawText(mistake_buf, 640, 210, 19, (game->mistakes > 0) ? COL_CONFLICT_TXT : COL_TEXT_DARK);
    DrawText(undo_buf, 640, 242, 19, COL_TEXT_MUTED);

    /* Action buttons */
    bool can_undo = !history_is_empty(&game->history);
    for (int i = 0; i < HUD_BUTTON_COUNT; i++) {
        const Button *btn = &game->menu.hud_buttons[i];
        bool disabled = (btn->action == ACTION_UNDO && !can_undo);
        bool hovered = (game->menu.hovered_index == i && !disabled && game->state == STATE_PLAYING);

        if (btn->action == ACTION_TOGGLE_NOTES && game->notes_mode) {
            /* Highlight Notes button in teal while active */
            Rectangle rect = {btn->x, btn->y, btn->width, btn->height};
            DrawRectangleRounded(rect, 0.2f, 8, hovered ? COL_NOTES_HOVER : COL_NOTES_ACTIVE);
            DrawRectangleRoundedLinesEx(rect, 0.2f, 8, hovered ? 2.0f : 1.5f, COL_LINE_BOLD);

            const char *active_label = "Notes: ON";
            int font_size = 20;
            int text_w = MeasureText(active_label, font_size);
            int text_x = (int)(btn->x + (btn->width - (float)text_w) / 2.0f);
            int text_y = (int)(btn->y + (btn->height - (float)font_size) / 2.0f);
            DrawText(active_label, text_x, text_y, font_size, WHITE);
        } else {
            render_button(btn, hovered, disabled);
        }
    }

    /* Compact control legend under HUD buttons */
    DrawText("Click cell / buttons", 635, 574, 15, COL_TEXT_MUTED);
    DrawText("Keys: 1-9 Fill | Del Erase", 635, 598, 15, COL_TEXT_MUTED);
}

/* Renders the complete Gameplay screen (header + board + HUD + status bar). */
void render_gameplay(const Game *game) {
    DrawRectangle(0, 0, WINDOW_WIDTH, 8, COL_BTN_DEFAULT);
    DrawText("SUDOKU", BOARD_X, 28, 34, COL_LINE_BOLD);
    DrawText("Dark = Given clue   |   Blue = Your entry   |   Red = Conflict",
             220, 40, 17, COL_TEXT_MUTED);

    render_grid(game);
    render_hud(game);

    draw_status_banner(game, WINDOW_WIDTH / 2, 648, 805);
}

/* Renders the Pause modal overlay over the live board. */
void render_pause_overlay(const Game *game) {
    render_gameplay(game);
    DrawRectangle(0, 0, WINDOW_WIDTH, WINDOW_HEIGHT, COL_OVERLAY);

    Rectangle modal = {280.0f, 140.0f, 340.0f, 370.0f};
    DrawRectangleRounded(modal, 0.08f, 10, COL_SURFACE);
    DrawRectangleRoundedLinesEx(modal, 0.08f, 10, 2.0f, COL_LINE_BOLD);

    draw_centered_text("PAUSED", WINDOW_WIDTH / 2, 175, 36, COL_LINE_BOLD);

    for (int i = 0; i < PAUSE_BUTTON_COUNT; i++) {
        const Button *btn = &game->menu.pause_buttons[i];
        bool hovered = (game->menu.hovered_index == i);
        render_button(btn, hovered, false);
    }

    /* Show save confirmation/error cleanly above the pause backdrop */
    draw_status_banner(game, WINDOW_WIDTH / 2, 545, 420);
}

/* Renders the Victory celebration modal over the completed board. */
void render_victory_screen(const Game *game) {
    render_gameplay(game);
    DrawRectangle(0, 0, WINDOW_WIDTH, WINDOW_HEIGHT, COL_OVERLAY);

    Rectangle modal = {250.0f, 120.0f, 400.0f, 430.0f};
    DrawRectangleRounded(modal, 0.08f, 10, COL_SURFACE);
    DrawRectangleRoundedLinesEx(modal, 0.08f, 10, 2.5f, COL_SUCCESS);

    draw_centered_text("PUZZLE SOLVED!", WINDOW_WIDTH / 2, 158, 36, COL_SUCCESS);

    char time_buf[16];
    format_time(game->elapsed_time, time_buf, sizeof(time_buf));

    char summary[64];
    snprintf(summary, sizeof(summary), "Difficulty: %s", sudoku_difficulty_name(game->difficulty));
    draw_centered_text(summary, WINDOW_WIDTH / 2, 222, 21, COL_TEXT_DARK);

    snprintf(summary, sizeof(summary), "Time: %s", time_buf);
    draw_centered_text(summary, WINDOW_WIDTH / 2, 256, 21, COL_PLAYER);

    snprintf(summary, sizeof(summary), "Mistakes: %d", game->mistakes);
    draw_centered_text(summary, WINDOW_WIDTH / 2, 290, 21, COL_TEXT_MUTED);

    for (int i = 0; i < VICTORY_BUTTON_COUNT; i++) {
        const Button *btn = &game->menu.victory_buttons[i];
        bool hovered = (game->menu.hovered_index == i);
        render_button(btn, hovered, false);
    }
}

/* Renders the Game Over modal when the player exceeds MAX_MISTAKES. */
void render_game_over_screen(const Game *game) {
    render_gameplay(game);
    DrawRectangle(0, 0, WINDOW_WIDTH, WINDOW_HEIGHT, COL_OVERLAY);

    Rectangle modal = {250.0f, 120.0f, 400.0f, 430.0f};
    DrawRectangleRounded(modal, 0.08f, 10, COL_SURFACE);
    DrawRectangleRoundedLinesEx(modal, 0.08f, 10, 2.5f, COL_CONFLICT_TXT);

    draw_centered_text("GAME OVER", WINDOW_WIDTH / 2, 155, 38, COL_CONFLICT_TXT);
    draw_centered_text("You made more than 3 mistakes.", WINDOW_WIDTH / 2, 205, 19, COL_TEXT_MUTED);

    char time_buf[16];
    format_time(game->elapsed_time, time_buf, sizeof(time_buf));

    char summary[64];
    snprintf(summary, sizeof(summary), "Difficulty: %s", sudoku_difficulty_name(game->difficulty));
    draw_centered_text(summary, WINDOW_WIDTH / 2, 245, 20, COL_TEXT_DARK);

    snprintf(summary, sizeof(summary), "Time: %s", time_buf);
    draw_centered_text(summary, WINDOW_WIDTH / 2, 275, 20, COL_PLAYER);

    snprintf(summary, sizeof(summary), "Mistakes: %d (limit: %d)", game->mistakes, MAX_MISTAKES);
    draw_centered_text(summary, WINDOW_WIDTH / 2, 305, 20, COL_CONFLICT_TXT);

    for (int i = 0; i < GAME_OVER_BUTTON_COUNT; i++) {
        const Button *btn = &game->menu.game_over_buttons[i];
        bool hovered = (game->menu.hovered_index == i);
        render_button(btn, hovered, false);
    }
}

/* Renders the always-available top-right Music ON/OFF toggle button. */
static void render_music_toggle(const Game *game) {
    const Button *btn = &game->menu.music_button;
    Rectangle rect = {btn->x, btn->y, btn->width, btn->height};
    Color bg = game->music_enabled
               ? (game->menu.music_hovered ? COL_NOTES_HOVER : COL_NOTES_ACTIVE)
               : (game->menu.music_hovered ? (Color){148, 163, 184, 255} : COL_BTN_DISABLED);
    Color fg = game->music_enabled ? WHITE : COL_LINE_BOLD;
    const char *label = game->music_enabled ? "Music: ON" : "Music: OFF";

    DrawRectangleRounded(rect, 0.35f, 8, bg);
    DrawRectangleRoundedLinesEx(rect, 0.35f, 8, game->menu.music_hovered ? 2.0f : 1.0f, COL_LINE_BOLD);

    int font_size = 16;
    int tw = MeasureText(label, font_size);
    DrawText(label,
             (int)(btn->x + (btn->width - (float)tw) / 2.0f),
             (int)(btn->y + (btn->height - (float)font_size) / 2.0f),
             font_size,
             fg);
}

/* Main per-frame dispatcher called from the game loop. */
void render_frame(const Game *game) {
    if (game == NULL) {
        return;
    }

    BeginDrawing();
    ClearBackground(COL_BG);

    switch (game->state) {
        case STATE_MAIN_MENU:
            render_main_menu(game);
            break;
        case STATE_DIFFICULTY:
            render_difficulty_menu(game);
            break;
        case STATE_PLAYING:
            render_gameplay(game);
            break;
        case STATE_PAUSED:
            render_pause_overlay(game);
            break;
        case STATE_VICTORY:
            render_victory_screen(game);
            break;
        case STATE_GAME_OVER:
            render_game_over_screen(game);
            break;
        default:
            break;
    }

    /* Draw Music ON/OFF button on top of every screen so it's always clickable */
    render_music_toggle(game);

    EndDrawing();
}
