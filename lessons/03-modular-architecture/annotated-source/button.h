/*
 * INTERFAZ PÚBLICA DEL MÓDULO DE PULSADOR
 *
 * A diferencia de scale, este módulo no oculta una única instancia global. El
 * estado de cada pulsador se representa mediante un button_t que crea quien lo
 * utiliza y cuya dirección se pasa a las funciones.
 */

#ifndef BUTTON_H
#define BUTTON_H

/* bool, true y false. */
#include <stdbool.h>
/* uint8_t y uint32_t. */
#include <stdint.h>

/*
 * typedef asigna el nombre button_t al tipo de estructura. La estructura
 * mantiene juntos la configuración y el estado mutable de una instancia.
 */
typedef struct
{
    /* Número de pin de Arduino asociado. */
    uint8_t pin;

    /* Última muestra instantánea y estado ya aceptado tras el debounce. */
    bool last_raw_state;
    bool stable_state;

    /* Instante del último cambio bruto y periodo mínimo de estabilidad. */
    uint32_t last_change_ms;
    uint32_t debounce_ms;
} button_t;


/*
 * Configures the button pin using INPUT_PULLUP
 * and initializes the debounce state.
 */
void button_init(
    /* Puntero a la instancia original que será inicializada. */
    button_t *button,
    uint8_t pin,
    uint32_t debounce_ms
);


/*
 * Returns true once when a valid press is detected.
 *
 * The button is considered pressed when the pin
 * changes from HIGH to LOW and remains stable for
 * the configured debounce period.
 */
/*
 * El puntero no es const porque el algoritmo debe actualizar los campos de
 * estado en cada consulta.
 */
bool button_was_pressed(button_t *button);

#endif
