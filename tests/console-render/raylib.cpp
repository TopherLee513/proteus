#include <SDL_main.h>
#include <raylib.h>
#ifdef TEST_ENGINE_RAYLIB
#include <proteus/raylib.h>
#endif

int main(int argc, char **argv) {
    (void)argc;
    (void)argv;
#ifdef TEST_ENGINE_RAYLIB
    if (!proteus_raylib_version()) return 1;
#endif
    InitWindow(320, 240, "raylib rendering probe");
    if (!IsWindowReady()) return 1;
    BeginDrawing();
    ClearBackground(RAYWHITE);
    DrawRectangle(20, 20, 80, 48, RED);
    EndDrawing();
    CloseWindow();
    return 0;
}
