#define SDL_MAIN_HANDLED
#define MINIAUDIO_IMPLEMENTATION
#include <SDL2/SDL.h>
#include "../include/miniaudio.h"
#include <stdio.h>

int main(int argc, char *argv[]) {
	(void)argc;
	SDL_SetMainReady();
	ma_result result;
	ma_engine engine;
	ma_sound sound;

	result = ma_engine_init(NULL, &engine);
	if (result != MA_SUCCESS) {
		printf("Failed to initialize engine\n");
		return -1;
	}

	result = ma_sound_init_from_file(&engine, argv[1], 0, NULL, NULL, &sound);
	if(result != MA_SUCCESS) {
		printf("Failed to load music file\n");
		ma_engine_uninit(&engine);
		return -1;
	}
	if (SDL_Init(SDL_INIT_VIDEO) < 0) {
        return 1;
    }

    SDL_Window* window = SDL_CreateWindow(
        "Viz",
        SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED,
        800, 600,
        SDL_WINDOW_SHOWN
    );

	SDL_Renderer *renderer = SDL_CreateRenderer(window, -1, SDL_RENDERER_ACCELERATED);
	
	int running = 1;
	SDL_Event event;
	int flag = 0;
    
	while(running) {
		while(SDL_PollEvent(&event)) {
			if(event.type == SDL_QUIT) {
				running = 0;
			} else if(event.type == SDL_KEYDOWN) {
				if(event.key.repeat == 0) {
					switch(event.key.keysym.sym) {
						case  SDLK_SPACE:
							if(flag) {
								ma_sound_stop(&sound);
								flag = 0;
								break;
							} else {
								ma_sound_start(&sound);
								flag = 1;
								break;
							}
					}
				}
			}
		}
	}
	ma_sound_uninit(&sound);
	ma_engine_uninit(&engine);
	SDL_DestroyRenderer(renderer);
    SDL_DestroyWindow(window);
    SDL_Quit();
    return 0;
}

