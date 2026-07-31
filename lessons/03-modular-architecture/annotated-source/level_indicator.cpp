/*
 * IMPLEMENTACIÓN DEL INDICADOR DE NIVEL
 *
 * Este módulo posee la máquina de estados, la histéresis y las salidas LED. La
 * enumeración y current_level son privados: app solo entrega masa y consulta un
 * nombre textual.
 */

/* pinMode(), digitalWrite(), OUTPUT, HIGH y LOW. */
#include <Arduino.h>

/* Pines, umbrales e histéresis. */
#include "config.h"
/* Declaraciones públicas implementadas por este archivo. */
#include "level_indicator.h"


/*
 * typedef enum crea un tipo con cuatro valores simbólicos. Al permanecer en el
 * .cpp, ningún consumidor puede acoplarse directamente a sus enumeradores.
 */
typedef enum
{
    LEVEL_UNKNOWN,
    LEVEL_LOW,
    LEVEL_MEDIUM,
    LEVEL_HIGH
} level_state_t;


/*
 * Internal state of the module.
 *
 * static prevents other source files from accessing
 * this variable directly.
 */
/*
 * Vive durante toda la ejecución y recuerda el estado entre medidas. static
 * impide que otro archivo use directamente el nombre current_level.
 */
static level_state_t current_level = LEVEL_UNKNOWN;


static void set_level_leds(level_state_t level)
{
    /*
     * Turn off all LEDs first.
     */
    /* La secuencia evita dejar encendidos dos niveles de forma permanente. */
    digitalWrite(LOW_LEVEL_LED_PIN, LOW);
    digitalWrite(MEDIUM_LEVEL_LED_PIN, LOW);
    digitalWrite(HIGH_LEVEL_LED_PIN, LOW);

    /*
     * Turn on only the LED associated with the level.
     */
    /* switch selecciona exactamente el LED asociado al estado recibido. */
    switch (level)
    {
        case LEVEL_LOW:
            digitalWrite(LOW_LEVEL_LED_PIN, HIGH);
            break;

        case LEVEL_MEDIUM:
            digitalWrite(MEDIUM_LEVEL_LED_PIN, HIGH);
            break;

        case LEVEL_HIGH:
            digitalWrite(HIGH_LEVEL_LED_PIN, HIGH);
            break;

        case LEVEL_UNKNOWN:
        default:
            /*
             * All LEDs remain off.
             */
            break;
    }
}


void level_indicator_init(void)
{
    /* El propio módulo configura el hardware que posee. */
    pinMode(LOW_LEVEL_LED_PIN, OUTPUT);
    pinMode(MEDIUM_LEVEL_LED_PIN, OUTPUT);
    pinMode(HIGH_LEVEL_LED_PIN, OUTPUT);

    /* Reutiliza el mismo camino seguro empleado después de una tara. */
    level_indicator_reset();
}


void level_indicator_reset(void)
{
    /* Sin medida válida no debe suponerse LOW aunque la variable masa sea cero. */
    current_level = LEVEL_UNKNOWN;
    set_level_leds(current_level);
}


void level_indicator_update(float weight_grams)
{
    /*
     * There is no previous state after startup or reset.
     * Select the initial level without hysteresis.
     */
    if (current_level == LEVEL_UNKNOWN)
    {
        if (weight_grams < LOW_MEDIUM_THRESHOLD_GRAMS)
        {
            current_level = LEVEL_LOW;
        }
        else if (weight_grams < MEDIUM_HIGH_THRESHOLD_GRAMS)
        {
            current_level = LEVEL_MEDIUM;
        }
        else
        {
            current_level = LEVEL_HIGH;
        }

        /* La primera medida clasifica directamente y materializa la salida. */
        set_level_leds(current_level);
        return;
    }

    /*
     * En actualizaciones posteriores la decisión depende de masa y estado
     * previo. Esa memoria es precisamente la que implementa la histéresis.
     */
    switch (current_level)
    {
        case LEVEL_LOW:

            /*
             * Allow a direct jump from LOW to HIGH when
             * the weight changes significantly.
             */
            if (weight_grams >=
                (MEDIUM_HIGH_THRESHOLD_GRAMS +
                 LEVEL_HYSTERESIS_GRAMS))
            {
                current_level = LEVEL_HIGH;
            }
            else if (weight_grams >=
                     (LOW_MEDIUM_THRESHOLD_GRAMS +
                      LEVEL_HYSTERESIS_GRAMS))
            {
                current_level = LEVEL_MEDIUM;
            }

            break;

        case LEVEL_MEDIUM:

            if (weight_grams <=
                (LOW_MEDIUM_THRESHOLD_GRAMS -
                 LEVEL_HYSTERESIS_GRAMS))
            {
                current_level = LEVEL_LOW;
            }
            else if (weight_grams >=
                     (MEDIUM_HIGH_THRESHOLD_GRAMS +
                      LEVEL_HYSTERESIS_GRAMS))
            {
                current_level = LEVEL_HIGH;
            }

            break;

        case LEVEL_HIGH:

            /*
             * Allow a direct jump from HIGH to LOW when
             * most of the load is removed.
             */
            if (weight_grams <=
                (LOW_MEDIUM_THRESHOLD_GRAMS -
                 LEVEL_HYSTERESIS_GRAMS))
            {
                current_level = LEVEL_LOW;
            }
            else if (weight_grams <=
                     (MEDIUM_HIGH_THRESHOLD_GRAMS -
                      LEVEL_HYSTERESIS_GRAMS))
            {
                current_level = LEVEL_MEDIUM;
            }

            break;

        case LEVEL_UNKNOWN:
        default:
            /*
             * Recover safely from an unexpected state.
             */
            /* Recuperación defensiva ante un valor no contemplado. */
            level_indicator_reset();
            return;
    }

    /* Refleja en hardware el estado resultante, haya cambiado o no. */
    set_level_leds(current_level);
}


const char *level_indicator_get_state_name(void)
{
    /*
     * Cada return entrega un puntero al primer carácter de un literal. const
     * impide que el llamador lo modifique a través del tipo declarado.
     */
    switch (current_level)
    {
        case LEVEL_LOW:
            return "LOW";

        case LEVEL_MEDIUM:
            return "MEDIUM";

        case LEVEL_HIGH:
            return "HIGH";

        case LEVEL_UNKNOWN:
        default:
            return "UNKNOWN";
    }
}
