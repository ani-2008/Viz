#define MINIAUDIO_IMPLEMENTATION
#include <SDL2/SDL.h>
#include "../include/miniaudio.h"
#include <stdio.h>

void data_callback(ma_device *pDevice, void *pOutput, const void *pInput, ma_uint32 framecount)
{
	ma_data_source *data_source = (ma_data_source*)pDevice->pUserData;
	if(data_source == NULL) {
		return ;
	}

	ma_data_source_read_pcm_frames(data_source, pOutput, framecount, NULL);

	(void)pInput;
}

int main(int argc, char *argv[]) {

	if(argc < 2) {
		printf("No input file\n");
		return -1;
	}
	
	// Initialize variables
	int width = 1000;
	int height = 600;
	int running = 1, flag = 0;

	ma_device_config device_config;
	ma_device device;
	ma_decoder decoder;
	ma_decoder_config decoder_config;
	ma_result result;

	SDL_Window *window;
	SDL_Renderer *renderer;
	SDL_Event event;
	
	// decoder
	decoder_config = ma_decoder_config_init(ma_format_f32, 2, 0);
	result = ma_decoder_init_file(argv[1], &decoder_config, &decoder);
	if( result != MA_SUCCESS) {
		printf("Failed to initialize decoder\n");
		return -1;
	}

	// Initialize device config
	device_config = ma_device_config_init(ma_device_type_playback);
	device_config.playback.format = ma_format_f32;
	device_config.playback.channels = 2;
	device_config.sampleRate = 0;
	device_config.dataCallback = data_callback;
	device_config.pUserData = &decoder;
	
	if(ma_device_init(NULL, &device_config, &device) != MA_SUCCESS) {
		printf("failed to open playback device\n");
		ma_decoder_uninit(&decoder);
		return -1;
	}

	// Initialize SDL
	if (SDL_Init(SDL_INIT_VIDEO) < 0) {
        return 1;
    }

	// Initialize SDL Window
    window = SDL_CreateWindow(
        "Viz",
        SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED,
        width, height,
        SDL_WINDOW_SHOWN
    );

	// Initialize SDL renderer
	renderer = SDL_CreateRenderer(window, -1, SDL_RENDERER_ACCELERATED);
	
	// play audio 
	if (ma_device_start(&device) != MA_SUCCESS) {
		printf("failed to start playback device\n");
		ma_device_uninit(&device);
		ma_decoder_uninit(&decoder);
		return -1;
	}
	
	printf("Audio playing...\n");
	// main loop
	SDL_SetRenderDrawColor(renderer, 0, 0, 0, 255);
	SDL_Rect rect = {500, 600, 25, 100};
	while(running) {
		while(SDL_PollEvent(&event)) {
			if(event.type == SDL_QUIT) {
				running = 0;
			} else if(event.type == SDL_KEYDOWN) {
				if(event.key.repeat == 0) {
					switch(event.key.keysym.sym) {
						case  SDLK_SPACE:
							if(!flag) {
								ma_device_stop(&device);
								flag = 1;
								break;
							} else {
								ma_device_start(&device);
								flag = 0;
								break;
							}
					}
				}
			}
		}

		rect.h -= 5;
	
		SDL_RenderClear(renderer);
		
		SDL_SetRenderDrawColor(renderer, 255, 0, 0, 255);
		SDL_RenderFillRect(renderer, &rect);
		

		SDL_RenderPresent(renderer);
		SDL_RenderClear(renderer);
		SDL_SetRenderDrawColor(renderer, 0, 0, 0, 255);

		SDL_Delay(50);
	}
	ma_device_uninit(&device);
	ma_decoder_uninit(&decoder);
	SDL_DestroyRenderer(renderer);
	SDL_DestroyWindow(window);
	SDL_Quit();
	
	return 0;
}

