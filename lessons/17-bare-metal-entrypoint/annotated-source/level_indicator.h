/*
 * COPIA DIDÁCTICA DE v0.10-native-scale-tests (sin cambios desde v0.6)
 *
 * Interfaz lógica de UNKNOWN, VERY_LOW, LOW, MEDIUM y HIGH. Mantiene privada la
 * enumeración, pero publica por separado la actualización del nivel y la del
 * efecto visual dependiente del tiempo.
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
 * Updates time-dependent visual effects of the
 * current level.
 *
 * This must be called repeatedly from the application
 * loop so that VERY_LOW can blink without blocking.
 */
/*
 * La función no recibe el tiempo: la implementación consulta millis(). Es un
 * contrato de polling cooperativo; si app deja de llamarla, el parpadeo se
 * detiene aunque el estado lógico continúe siendo VERY_LOW.
 */
void level_indicator_update_visual(void);

/*
 * Returns a textual representation of the current level.
 *
 * Possible results:
 * "UNKNOWN", "VERY_LOW", "LOW", "MEDIUM" or "HIGH".
 */
const char *level_indicator_get_state_name(void);

#endif
