/*
 * COPIA DIDÁCTICA DE v0.10-native-scale-tests (sin cambios desde v0.6)
 *
 * Backend provisional de GPIO. Implementa el contrato general de hal_gpio.h
 * traduciendo cada operación a Arduino. Solo esta unidad necesita conocer
 * pinMode(), digitalRead(), digitalWrite(), HIGH, LOW y los modos Arduino.
 */

#include <Arduino.h>

#include "hal_gpio.h"

/*
 * El archivo se compila como C++, pero cada definición ofrece linkage C para
 * coincidir con las declaraciones encerradas por extern "C" en la cabecera.
 */
extern "C" void hal_gpio_configure_input(
    hal_gpio_pin_t pin
)
{
    /* Traduce la operación abstracta al modo INPUT de Arduino. */
    pinMode(pin, INPUT);
}

extern "C" void hal_gpio_configure_input_pullup(
    hal_gpio_pin_t pin
)
{
    /* En ATmega328P, INPUT_PULLUP habilita la resistencia interna. */
    pinMode(pin, INPUT_PULLUP);
}

extern "C" void hal_gpio_configure_output(
    hal_gpio_pin_t pin
)
{
    pinMode(pin, OUTPUT);
}

extern "C" bool hal_gpio_read(
    hal_gpio_pin_t pin
)
{
    /* Normaliza la constante HIGH a un bool independiente de Arduino. */
    return digitalRead(pin) == HIGH;
}

extern "C" void hal_gpio_write(
    hal_gpio_pin_t pin,
    bool level
)
{
    /* El ternario traduce true/false a HIGH/LOW en la frontera del backend. */
    digitalWrite(pin, level ? HIGH : LOW);
}
