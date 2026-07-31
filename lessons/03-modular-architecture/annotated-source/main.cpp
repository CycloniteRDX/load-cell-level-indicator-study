/*
 * FUENTE ANOTADA DE ESTUDIO
 *
 * Referencia exacta: v0.2-structured-bogde, src/main.cpp.
 * Las sentencias ejecutables son las del tag de producción. Los comentarios
 * añadidos explican el papel de este archivo después de la refactorización.
 *
 * main.cpp ya no conoce el HX711, el pulsador, los umbrales ni los LED. Actúa
 * como adaptador entre los dos puntos de entrada que espera Arduino y los dos
 * puntos de entrada que ofrece nuestra aplicación.
 */

/*
 * Arduino.h declara setup/loop dentro del entorno Arduino y hace visibles los
 * tipos y API básicos del framework. Este archivo no llama directamente a una
 * función Arduino, pero forma parte de un programa compilado con ese framework.
 */
#include <Arduino.h>

/*
 * app.h es la interfaz pública del módulo de aplicación. La inclusión permite
 * que el compilador conozca las firmas de app_init() y app_update(). No inserta
 * el cuerpo de app.cpp ni ejecuta ese archivo.
 */
#include "app.h"


/*
 * setup() es llamado una vez por el main interno del core Arduino después de
 * la inicialización básica del microcontrolador.
 *
 * void antes del nombre: la función no devuelve un valor.
 * void entre paréntesis: la función no recibe parámetros.
 */
void setup(void)
{
    /* Delega toda la secuencia de arranque a la capa de aplicación. */
    app_init();
}


/*
 * loop() es llamado repetidamente por el core Arduino. Cada llamada ejecuta
 * una iteración cooperativa de la aplicación.
 */
void loop(void)
{
    /* No existe un bucle while aquí porque Arduino ya repite loop(). */
    app_update();
}
