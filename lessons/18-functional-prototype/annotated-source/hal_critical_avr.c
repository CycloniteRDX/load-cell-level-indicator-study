/*
 * COPIA DIDÁCTICA DE v0.10-native-scale-tests (sin cambios desde v0.6)
 *
 * Backend AVR de las regiones críticas. A diferencia de GPIO y tiempo, aquí
 * no existe un backend Arduino temporal: la operación depende directamente
 * del registro de estado y de las instrucciones del ATmega328P.
 */

/* cli() deshabilita globalmente las interrupciones. */
#include <avr/interrupt.h>

/* SREG es el registro de estado de la CPU AVR. */
#include <avr/io.h>

#include "hal_critical.h"

hal_critical_state_t hal_critical_enter(void)
{
    /*
     * Se lee SREG antes de ejecutar cli(). El bit I recuerda si las
     * interrupciones ya estaban deshabilitadas; también se conservan los
     * demás flags para restaurar la fotografía completa.
     */
    const uint8_t previous_state = SREG;

    /* Comienza la región crítica. */
    cli();

    /* Ensancha el byte al contenedor opaco que publica la HAL. */
    return (hal_critical_state_t)previous_state;
}

void hal_critical_exit(
    hal_critical_state_t previous_state
)
{
    /*
     * Restaurar la copia es distinto de ejecutar sei(): si el llamador entró
     * con interrupciones apagadas, deben continuar apagadas al salir.
     */
    SREG = (uint8_t)previous_state;
}
