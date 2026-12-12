#include <SDL_main.h>
#include <raylib.h>

int main(int argc, char **argv) {
    (void)argc;
    (void)argv;
    InitWindow(320, 240, "raylib rendering probe");
    if (!IsWindowReady()) return 1;
    BeginDrawing();
    ClearBackground(RAYWHITE);
    DrawRectangle(20, 20, 80, 48, RED);
    EndDrawing();
    CloseWindow();
    return 0;
}
