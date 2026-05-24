/*
 * Neopixel.h
 *
 *  Created on: 5/05/2026
 *      Author: Diego
 */

#ifndef INC_NEOPIXEL_H_
#define INC_NEOPIXEL_H_

#include "main.h"
#include "math.h"

//Numero de LED´s
#define numPixels 16

//valores de ancho de pulso del 1 y 0
#define CCR_0 32
#define CCR_1 64
//Colocar timer y canal usado
extern TIM_HandleTypeDef htim1;
//Timer utilizado
#define neoPixel_timer htim1
#define neoPixel_canal TIM_CHANNEL_1

//funcion para aplicar brillo con funcion gamma
#define GAMMA_CORRECTION 2.2f					//valor de correcion gamma adaptada al ojo humano
#define GAMMA 2.2f								//valor de correcion gamma
#define MAX_BRIGHTNESS 255						//brillo maximo

//funciones
void setPixelColor(uint16_t n, uint8_t r, uint8_t g, uint8_t b);
void setBrightness(uint8_t b);
void pixelShow(void);
void pixelClear(void);

uint8_t Gamma_correction(uint8_t color, float brillo);

#endif /* INC_NEOPIXEL_H_ */
