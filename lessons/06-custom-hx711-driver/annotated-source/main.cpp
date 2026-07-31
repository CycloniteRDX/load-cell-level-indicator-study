/*
 * COPIA DIDÁCTICA DE v0.5-custom-hx711-driver
 *
 * Adaptador entre el ciclo de vida del framework Arduino y la aplicación. No
 * contiene lógica específica de calibración.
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
