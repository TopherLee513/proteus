#include <SDL.h>

#include <stdio.h>

static void draw_renderer(SDL_Renderer *renderer, Uint32 frame) {
    Uint8 red = (Uint8)(24 + (frame % 160));
    SDL_SetRenderDrawColor(renderer, red, 72, 132, 255);
    SDL_RenderClear(renderer);
    SDL_RenderPresent(renderer);
}

static void draw_surface(SDL_Window *window, Uint32 frame) {
    SDL_Surface *surface = SDL_GetWindowSurface(window);
    Uint8 red = (Uint8)(24 + (frame % 160));
    if (!surface) return;
    SDL_FillRect(surface, NULL,
        SDL_MapRGB(surface->format, red, 72, 132));
    SDL_UpdateWindowSurface(window);
}

int main(int argc, char **argv) {
    SDL_Window *window;
    SDL_Renderer *renderer = NULL;
    SDL_RendererInfo renderer_info;
    SDL_Event event;
    Uint32 frame = 0;
    int running = 1;
    int max_frames = 0;

    if (argc == 3 && SDL_strcmp(argv[1], "--frames") == 0) {
        max_frames = SDL_atoi(argv[2]);
        if (max_frames < 1) {
            fprintf(stderr, "--frames needs a positive integer\n");
            return 2;
        }
    } else if (argc != 1) {
        fprintf(stderr, "Usage: %s [--frames count]\n", argv[0]);
        return 2;
    }

    if (SDL_Init(SDL_INIT_VIDEO | SDL_INIT_EVENTS) != 0) {
        fprintf(stderr, "SDL_Init failed: %s\n", SDL_GetError());
        return 1;
    }
    window = SDL_CreateWindow("Proteus SDL2 Window",
        SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED, 640, 360,
        SDL_WINDOW_SHOWN);
    if (!window) {
        fprintf(stderr, "SDL_CreateWindow failed: %s\n", SDL_GetError());
        SDL_Quit();
        return 1;
    }

    /* SDL_Renderer is preferred. Window surfaces provide a simple fallback for
       ports that expose windows but do not implement SDL_Renderer. */
    renderer = SDL_CreateRenderer(window, -1,
        SDL_RENDERER_ACCELERATED | SDL_RENDERER_PRESENTVSYNC);
    if (!renderer) renderer = SDL_CreateRenderer(window, -1, SDL_RENDERER_SOFTWARE);
    if (renderer) {
        if (SDL_GetRendererInfo(renderer, &renderer_info) == 0)
            printf("SDL2 window using renderer: %s\n", renderer_info.name);
        else
            printf("SDL2 window using renderer\n");
    } else if (SDL_GetWindowSurface(window)) {
        printf("SDL2 window using window surface fallback\n");
    } else {
        fprintf(stderr, "No renderer or window surface available: %s\n", SDL_GetError());
        SDL_DestroyWindow(window);
        SDL_Quit();
        return 1;
    }

    while (running) {
        while (SDL_PollEvent(&event)) {
            if (event.type == SDL_QUIT) running = 0;
            if (event.type == SDL_KEYDOWN && event.key.keysym.sym == SDLK_ESCAPE)
                running = 0;
        }
        if (renderer) draw_renderer(renderer, frame);
        else draw_surface(window, frame);
        ++frame;
        if (max_frames && (int)frame >= max_frames) running = 0;
        SDL_Delay(16);
    }

    if (renderer) SDL_DestroyRenderer(renderer);
    SDL_DestroyWindow(window);
    SDL_Quit();
    return 0;
}
