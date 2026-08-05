/*
 * COPIA DIDÁCTICA DE v0.10-native-scale-tests (sin cambios desde v0.6)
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
