/*
 * Sudoku Game (C11 + Raylib)
 * Minimal entry point: initializes subsystems, runs the main loop,
 * and cleans up heap memory (linked list) and window resources on exit.
 */

#include <stdlib.h>
#include <time.h>

#include "audio.h"
#include "game.h"
#include "input.h"
#include "rendering.h"
#include "raylib.h"

int main(void) {
    srand((unsigned int)time(NULL));

    Game game;
    game_init(&game);

    render_init_window(WINDOW_WIDTH, WINDOW_HEIGHT, "Sudoku - C & Raylib");
    audio_init();

    while (!WindowShouldClose() && !game.should_exit) {
        input_process(&game);
        audio_set_enabled(game.music_enabled);
        audio_update();
        game_update(&game, GetFrameTime());
        render_frame(&game);
    }

    audio_cleanup();
    render_close_window();
    game_cleanup(&game);
    return 0;
}
