#ifndef RENDERING_H
#define RENDERING_H

#include "types.h"

/* Window lifecycle */
void render_init_window(int width, int height, const char *title);
void render_close_window(void);

/* Main per-frame entry point */
void render_frame(const Game *game);

/* Individual screen renderers */
void render_main_menu(const Game *game);
void render_difficulty_menu(const Game *game);
void render_gameplay(const Game *game);
void render_grid(const Game *game);
void render_hud(const Game *game);
void render_pause_overlay(const Game *game);
void render_victory_screen(const Game *game);
void render_game_over_screen(const Game *game);

/* Reusable UI button helper */
void render_button(const Button *button, bool hovered, bool disabled);

#endif /* RENDERING_H */
