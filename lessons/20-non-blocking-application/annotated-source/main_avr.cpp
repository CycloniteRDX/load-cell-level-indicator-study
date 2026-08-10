/*
 * COPIA DIDÁCTICA DE v0.16-direct-avr-entrypoint
 *
 * Punto de entrada activo del firmware de producción. Es un archivo C++ porque
 * app.h declara funciones implementadas en C++, aunque main() conserva la
 * firma normal int main(void).
 *
 * El runtime de AVR-GCC/AVR-LibC ya ha preparado el stack, .data y .bss antes
 * de llegar aquí. Este archivo no sustituye el vector de reset ni el CRT: solo
 * sustituye el main() de Arduino y sus callbacks setup()/loop().
 */

#include <avr/interrupt.h>

#include "app.h"


int main(void)
{
    /*
     * The project millisecond timebase and USART
     * reception are interrupt-driven.
     *
     * Global interrupts must be enabled before
     * app_init(), because app_init() eventually calls
     * hal_time_delay_ms() during the startup sequence.
     */
    /*
     * sei() es una macro de <avr/interrupt.h>. Emite la instrucción AVR SEI,
     * que pone a 1 el bit I de SREG. No habilita por sí sola cada periférico:
     * Timer1 y USART0 activan además sus bits OCIE1A y RXCIE0 en sus init().
     *
     * El orden es decisivo. app_init() termina ejecutando una espera de 3000 ms
     * basada en un contador incrementado por TIMER1_COMPA_vect. Sin interrupción
     * global, ese contador no avanzaría y el arranque quedaría bloqueado.
     */
    sei();

    /*
     * Initialize the complete application exactly once,
     * replacing the role previously performed by the
     * Arduino setup() function.
     */
    /*
     * app_init() conserva exactamente la inicialización de la etapa anterior.
     * El cambio de entry point no desplaza responsabilidades de GPIO, tiempo,
     * consola, báscula o almacenamiento a main_avr.cpp.
     */
    app_init();

    /*
     * Embedded firmware has no operating system to
     * return to. Execute application iterations forever,
     * replacing the repeated Arduino loop() calls.
     */
    /*
     * true es el literal booleano de C++. Por eso no hace falta incluir
     * <stdbool.h>. El bucle no añade pausa ni scheduler: en cada iteración llama
     * a app_update(), igual que el Core llamaba repetidamente a loop().
     *
     * main() declara int por convenio del runtime, pero esta ruta nunca llega a
     * un return. Si saliese, AVR-LibC entraría en su tratamiento de exit(); no
     * existe un sistema operativo al que devolver el control útil.
     */
    while (true)
    {
        app_update();
    }
}
