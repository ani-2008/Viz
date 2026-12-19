#include <SDL2/SDL_render.h>
#define MINIAUDIO_IMPLEMENTATION
#include <SDL2/SDL.h>
#include "../include/miniaudio.h"
#include <stdio.h>
#include <math.h>
#include <string.h>

#define BUFF_SIZE 8192
#define FFT_SIZE 2048
#define NUM_BARS 48
#define PI 3.14159265358979323846

typedef struct {
	float re;
	float img;
} Complex;

float buffer[BUFF_SIZE] = {0.0f};
Complex windowed[FFT_SIZE];
Complex fft_out[FFT_SIZE]; 
volatile int position = 0;

void data_callback(ma_device *pDevice, void *pOutput, const void *pInput, ma_uint32 framecount)
{
	ma_data_source *data_source = (ma_data_source*)pDevice->pUserData;
	if(data_source == NULL) {
		return ;
	}

	ma_data_source_read_pcm_frames(data_source, pOutput, framecount, NULL);
	ma_uint32 channels = pDevice->playback.channels;
	for(ma_uint32 i = 0 ; i < framecount ; i++) {
		float left = ((float*)pOutput)[i*channels];
		float right = ((float*)pOutput)[i*channels+1];
		
		position++;
		position = position % BUFF_SIZE;
		
		buffer[position] = left + right / 2.0;
	}

	(void)pInput;
}

void hann_window()
{
	int position_temp = position;
	int start = ( (position_temp - FFT_SIZE) + BUFF_SIZE ) % BUFF_SIZE;
	for(int i = 0; i < FFT_SIZE; i++) {
		windowed[i].re = buffer[(start + i) % BUFF_SIZE] * ( 0.5 * ( 1 - cos( (2 * PI * i) / (double) FFT_SIZE) ) ) ;
		windowed[i].img = 0;
	}
}

void radix2_fft(Complex *inp, Complex *out, int N)
{
	if(N == 1) {
		out[0] = inp[0];
	} else {
		Complex even[N/2];
		int even_count = 0, odd_count = 0;
		Complex odd[N/2];

		for(int i = 0; i < N; i+=2) {
			even[even_count] = inp[i];
			even_count++;
		}
		for(int i = 1; i < N; i+=2) {
			odd[odd_count] = inp[i];
			odd_count++;
		}
		radix2_fft(even,even, N/2);
		radix2_fft(odd,odd, N/2);
		Complex omega, t;


		for(int k = 0; k < N/2; k++) {
			omega.re = cos(2*PI*k/N);
			omega.img = -sin(2*PI*k/N);
			
			t.re = (omega.re * odd[k].re) - (omega.img * odd[k].img);
			t.img = (omega.re * odd[k].img) + (omega.img * odd[k].re);
			
			out[k].re = even[k].re + t.re;
			out[k].img = even[k].img + t.img;

			out[k+N/2].re = even[k].re - t.re;
			out[k+N/2].img = even[k].img - t.img;
		}
	
	}

	

}

int main(int argc, char *argv[]) {

	if(argc < 2) {
		printf("No input file\n");
		return -1;
	}

	// Initialize variables
	int width = 1240;
	int height = 600;
	int running = 1, paused = 0;
	
	float dB[FFT_SIZE/2] = {0};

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
		printf("[ERROR] Failed to initialize decoder\n");
		return -1;
	}
	printf("[INFO] Decoder initialized sucessfully\n");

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
	printf("[INFO] Playback device configured and initialized \n");

	// Initialize SDL
	if (SDL_Init(SDL_INIT_VIDEO) < 0) {
        return 1;
    }
	printf("[INFO] SDL initialized sucessfully\n");

	// Initialize SDL Window
    window = SDL_CreateWindow(
        "Viz",
        SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED,
        width, height,
        SDL_WINDOW_SHOWN
    );
	printf("[INFO] Window created\n");

	// Initialize SDL renderer
	renderer = SDL_CreateRenderer(window, -1, SDL_RENDERER_ACCELERATED);

	// play audio 
	if (ma_device_start(&device) != MA_SUCCESS) {
		printf("failed to start playback device\n");
		ma_device_uninit(&device);
		ma_decoder_uninit(&decoder);
		return -1;
	}
	printf("[INFO] Playing audio - %s...\n", argv[1]);
	
	// main loop
	SDL_SetRenderDrawColor(renderer, 0, 0, 0, 255);

	int start_bin[NUM_BARS] = {0.0f};
	int end_bin[NUM_BARS] = {0.0f};
	
	for(int b = 0; b < NUM_BARS; b++) {
		float start = roundf(12*powf(1.068,(float)b));
		float end = roundf(12*powf(1.068, (float)(b+1)));
		if(end <= start) { end = start + 1; };
		start_bin[b] = (int)start;
		end_bin[b] = (int)end;
	}
	for(int k = 0; k < NUM_BARS; k++) {
		printf("(%d,%d)\n",start_bin[k],end_bin[k]);
	}
	while(running) {
		while(SDL_PollEvent(&event)) {
			if(event.type == SDL_QUIT) {
				running = 0;
			} else if(event.type == SDL_KEYDOWN) {
				if(event.key.repeat == 0) {
					switch(event.key.keysym.sym) {
						case  SDLK_SPACE:
							if(!paused) {
								ma_device_stop(&device);
								paused = 1;
								memset(buffer,0.0,sizeof(buffer));	
								break;
							} else {
								ma_device_start(&device);
								paused = 0;
								break;
							}
					}
				}
			}
		}

		hann_window();
		radix2_fft(windowed, fft_out, FFT_SIZE);
		
		// convert to dB and normalize it
		for(int i =  1 ; i < FFT_SIZE/2; i++) {
			float real = fft_out[i].re;
			float img = fft_out[i].img;
			float mag = (sqrt( (real * real) + (img * img))) / (float)(FFT_SIZE);
			float db_val = 20 * log10(mag+0.000001);
			db_val += 1.5 * log2(i);
			float normalized = (db_val + 45) / 45;
			if(normalized < 0.0) normalized = 0.0f;
			if(normalized > 1.0) normalized = 1.0f;
			float smoothing = (normalized > dB[i])? 0.5f : 0.15f;

			dB[i] += (normalized - dB[i]) * smoothing;

		}

		SDL_SetRenderDrawColor(renderer,0,0,0,255);
		SDL_RenderClear(renderer);

		for(int b = 0; b < 48; b++) {
			float val = 0;
			SDL_SetRenderDrawColor(renderer, 255, 0, 0, 255);
			for(int i = start_bin[b]; i <= end_bin[b]; i++) {
				if (dB[i] > val) { val = dB[i];}
			}
			int x = (b) * 25 + 20;

			if(val < 0.0) val = 0.0f;
			if(val > 1.0) val = 1.0f;
			
			float height = val * 400 + 2;
			float y = 500-height;
			int width = 20 ;
			SDL_Rect rect = {x,y,width,height};
			SDL_RenderFillRect(renderer, &rect);

		}

		SDL_RenderPresent(renderer);
		SDL_Delay(16);
	}
	printf("[INFO] Exiting\n");
	ma_device_uninit(&device);
	ma_decoder_uninit(&decoder);
	SDL_DestroyRenderer(renderer);
	SDL_DestroyWindow(window);
	SDL_Quit();
	
	return 0;
}

