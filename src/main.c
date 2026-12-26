/*
 * Phase 1 Verification: Minimal Raylib Test Window
 * Verifies that C11, CMake, Ninja, GCC (MSYS2 UCRT64), and Raylib
 * compile, link, and run cleanly on Windows 11.
 */

#include "raylib.h"

int main(void) {
    const int screenWidth = 800;
    const int screenHeight = 450;

    InitWindow(screenWidth, screenHeight, "Sudoku - Environment Test");
    SetTargetFPS(60);

    while (!WindowShouldClose()) {
        BeginDrawing();
        ClearBackground(RAYWHITE);

        DrawText("Raylib + CMake + MSYS2 Setup Works!", 150, 180, 26, DARKGREEN);
        DrawText("Press ESC or close this window to exit.", 185, 230, 20, DARKGRAY);

        EndDrawing();
    }

    CloseWindow();
    return 0;
}
