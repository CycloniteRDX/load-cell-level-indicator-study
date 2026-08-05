/*
 * COPIA DIDÁCTICA DE v0.16-direct-avr-entrypoint
 *
 * Punto de entrada Arduino conservado únicamente como referencia. Este archivo
 * contiene exactamente las mismas sentencias que el antiguo main.cpp: el
 * commit 2e4e426 solo lo renombra. En producción queda excluido y únicamente
 * se compila dentro del entorno nanoatmega328new_arduino.
 *
 * Arduino Core proporciona su propio main(), ejecuta init(), habilita las
 * interrupciones globales y llama una vez a setup() y repetidamente a loop().
 * Estas dos funciones son, por tanto, callbacks del framework y no el punto de
 * entrada que recibe primero el control tras el runtime.
 */

#include <Arduino.h>

#include "app.h"


void setup(void)
{
    app_init();
}


void loop(void)
{
    app_update();
}
