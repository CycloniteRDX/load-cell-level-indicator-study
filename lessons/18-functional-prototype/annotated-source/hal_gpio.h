/*
 * COPIA DIDÁCTICA DE v0.10-native-scale-tests (sin cambios desde v0.6)
 *
 * Contrato público de la HAL de GPIO. Este archivo describe qué operaciones
 * digitales puede pedir el firmware, pero no cómo se implementan. No incluye
 * Arduino.h ni registros AVR: esa independencia es precisamente la frontera.
 */

#ifndef HAL_GPIO_H
#define HAL_GPIO_H

/* bool, true y false para consumidores compilados como C. */
#include <stdbool.h>

/* uint8_t, usado como representación inicial del identificador de pin. */
#include <stdint.h>

/*
 * Un compilador C++ define __cplusplus. Al solicitar linkage C evitamos que
 * el name mangling de C++ cambie los símbolos que también usarán módulos C.
 */
#ifdef __cplusplus
extern "C" {
#endif

/*
 * Alias semántico: hoy el pin cabe en 8 bits, pero los módulos expresan que
 * están pasando un identificador GPIO de la HAL y no un entero cualquiera.
 * typedef no crea un tipo nominal totalmente distinto; crea otro nombre para
 * uint8_t.
 */
typedef uint8_t hal_gpio_pin_t;

/* Configura una entrada digital sin solicitar pull-up interno. */
void hal_gpio_configure_input(
    hal_gpio_pin_t pin
);

/* Configura una entrada digital con resistencia pull-up interna. */
void hal_gpio_configure_input_pullup(
    hal_gpio_pin_t pin
);

/* Configura una salida digital. */
void hal_gpio_configure_output(
    hal_gpio_pin_t pin
);

/*
 * Devuelve el nivel lógico, no una constante Arduino ni el valor bruto de un
 * registro. true significa nivel alto y false nivel bajo.
 */
bool hal_gpio_read(
    hal_gpio_pin_t pin
);

/* Escribe un nivel lógico sobre una salida previamente configurada. */
void hal_gpio_write(
    hal_gpio_pin_t pin,
    bool level
);

#ifdef __cplusplus
}
#endif

#endif
