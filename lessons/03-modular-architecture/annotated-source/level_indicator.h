/*
 * INTERFAZ PÚBLICA DEL INDICADOR DE NIVEL
 *
 * La enumeración y el estado actual no aparecen aquí: son detalles privados de
 * level_indicator.cpp. Los consumidores solo pueden iniciar, reiniciar,
 * actualizar y consultar el nombre del estado.
 */

#ifndef LEVEL_INDICATOR_H
#define LEVEL_INDICATOR_H

/*
 * Configures the LED pins and leaves the indicator
 * in the unknown state.
 */
void level_indicator_init(void);

/*
 * Clears the current level and turns off all LEDs.
 */
void level_indicator_reset(void);

/*
 * Updates the current level using the measured weight
 * and the configured hysteresis.
 */
void level_indicator_update(float weight_grams);

/*
 * Returns a textual representation of the current level.
 *
 * Possible results:
 * "UNKNOWN", "LOW", "MEDIUM" or "HIGH".
 */
const char *level_indicator_get_state_name(void);

/*
 * El tipo de retorno es puntero a char constante. La función entrega la
 * dirección del primer carácter de un literal que el llamador no debe cambiar.
 */

#endif
