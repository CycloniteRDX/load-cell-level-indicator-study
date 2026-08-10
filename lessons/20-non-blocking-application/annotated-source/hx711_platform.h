/*
 * COPIA DIDÁCTICA DE v0.10-native-scale-tests (sin cambios desde v0.6)
 *
 * Puerto interno que necesita la lógica del protocolo HX711. El driver C no
 * llama directamente a GPIO, tiempo ni control de interrupciones concretos.
 * Conoce estas operaciones específicas de su propio protocolo;
 * hx711_platform.c las traduce ahora a la HAL general del proyecto.
 */

#ifndef HX711_PLATFORM_H
#define HX711_PLATFORM_H

#include <stdbool.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/*
 * uintptr_t es un entero sin signo capaz de guardar un valor del tamaño de
 * un puntero. Aquí se usa como contenedor opaco del estado crítico; en AVR
 * realmente transporta el byte SREG, pero el driver no necesita saberlo.
 */
typedef uintptr_t hx711_platform_critical_state_t;

/* Configuración y acceso digital a los dos pines. */
void hx711_platform_configure_input(uint8_t pin);

void hx711_platform_configure_output(uint8_t pin);

bool hx711_platform_read_pin(uint8_t pin);

void hx711_platform_write_pin(uint8_t pin, bool level);

/* Base temporal en milisegundos para el timeout finito. */
uint32_t hx711_platform_millis(void);

/* Pausa corta necesaria para formar pulsos de reloj legibles por el HX711. */
void hx711_platform_delay_us(uint16_t microseconds);

/*
 * La entrada devuelve el estado anterior, no solo "interrupciones off".
 * Así la salida puede restaurar exactamente el contexto del llamador.
 */
hx711_platform_critical_state_t
hx711_platform_enter_critical(void);

void hx711_platform_exit_critical(
    hx711_platform_critical_state_t previous_state
);

#ifdef __cplusplus
}
#endif

#endif
