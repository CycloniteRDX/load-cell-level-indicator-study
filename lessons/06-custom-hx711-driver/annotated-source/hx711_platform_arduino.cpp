/*
 * COPIA DIDÁCTICA DE v0.5-custom-hx711-driver
 *
 * Adaptador de plataforma. Este archivo es el único punto de la nueva capa
 * HX711 que conoce simultáneamente Arduino y el registro AVR SREG.
 */

/* pinMode, digitalRead, digitalWrite, millis y delayMicroseconds. */
#include <Arduino.h>

/* SREG y cli(). */
#include <avr/interrupt.h>

/* Contrato interno que implementa este archivo. */
#include "hx711_platform.h"

/*
 * Cada definición lleva extern "C" para que su nombre enlazado coincida con
 * el esperado por hx711_driver.c. El cuerpo puede estar compilado como C++ y
 * seguir ofreciendo una interfaz C.
 */
extern "C" void hx711_platform_configure_input(uint8_t pin)
{
    pinMode(pin, INPUT);
}

extern "C" void hx711_platform_configure_output(uint8_t pin)
{
    pinMode(pin, OUTPUT);
}

extern "C" bool hx711_platform_read_pin(uint8_t pin)
{
    /* Convierte la convención HIGH/LOW de Arduino a bool. */
    return digitalRead(pin) == HIGH;
}

extern "C" void hx711_platform_write_pin(uint8_t pin, bool level)
{
    /* El operador ternario traduce bool a las constantes de Arduino. */
    digitalWrite(pin, level ? HIGH : LOW);
}

extern "C" uint32_t hx711_platform_millis(void)
{
    return millis();
}

extern "C" void hx711_platform_delay_us(uint16_t microseconds)
{
    delayMicroseconds(microseconds);
}

extern "C" hx711_platform_critical_state_t
hx711_platform_enter_critical(void)
{
    /*
     * SREG contiene, entre otros flags, el bit global I de interrupciones.
     * Se fotografía antes de cli(); así una llamada realizada con las
     * interrupciones ya deshabilitadas no las activará accidentalmente al
     * terminar.
     */
    const uint8_t previous_state = SREG;

    /* Clear Global Interrupt Enable: comienza la región crítica. */
    cli();

    /* Ensancha el byte al tipo opaco publicado por la plataforma. */
    return (hx711_platform_critical_state_t)previous_state;
}

extern "C" void hx711_platform_exit_critical(
    hx711_platform_critical_state_t previous_state
)
{
    /* Restaura todos los bits de SREG tal como estaban al entrar. */
    SREG = (uint8_t)previous_state;
}
