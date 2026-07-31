/*
 * COPIA DIDÁCTICA DE v0.5-custom-hx711-driver
 *
 * Este módulo contiene dos máquinas de estado relacionadas, pero distintas:
 *
 * 1. Estado lógico del nivel:
 *    UNKNOWN, VERY_LOW, LOW, MEDIUM o HIGH.
 *
 * 2. Estado visual del aviso VERY_LOW:
 *    LED bajo encendido o apagado y momento del último cambio.
 *
 * level_indicator_update() decide el nivel a partir del peso y la histéresis.
 * level_indicator_update_visual() hace avanzar el parpadeo a partir de millis().
 * Ninguna de las dos funciones espera con delay(): ambas terminan rápidamente.
 *
 * Los comentarios en castellano son didácticos. Las sentencias ejecutables
 * conservan el comportamiento del tag de producción.
 */

/*
 * Arduino.h declara millis() y los tipos/constantes proporcionados por el core
 * Arduino. En v0.3 este archivo no necesitaba Arduino.h después de extraer la
 * escritura física de pines; v0.4 vuelve a depender de él para consultar el
 * tiempo. Esta dependencia se abstraerá en una lección posterior mediante HAL.
 */
#include <Arduino.h>

/* Umbrales, histéresis y periodo del parpadeo. */
#include "config.h"

/* Capa que posee y escribe los tres pines físicos de los LED. */
#include "indicator_leds.h"

/* Declaraciones públicas de este mismo módulo. */
#include "level_indicator.h"


/*
 * enum crea nombres simbólicos para los estados lógicos. La enumeración se
 * mantiene dentro del .cpp: los otros módulos no pueden depender de sus
 * valores internos y solo ven la interfaz publicada en level_indicator.h.
 */
typedef enum
{
    /* Todavía no existe una medida válida después de iniciar o reiniciar. */
    LEVEL_UNKNOWN,

    /* Menos de 100 g al seleccionar inicialmente; usa aviso intermitente. */
    LEVEL_VERY_LOW,

    /* Nivel bajo ordinario; usa el mismo LED, pero encendido fijo. */
    LEVEL_LOW,

    /* Nivel intermedio. */
    LEVEL_MEDIUM,

    /* Nivel alto. */
    LEVEL_HIGH

} level_state_t;


/*
 * Internal state of the module.
 *
 * static prevents other source files from accessing
 * this variable directly.
 */
/*
 * La variable recuerda el nivel entre llamadas. Sin esta memoria no podría
 * existir histéresis: el resultado dependería solo de la muestra instantánea.
 */
static level_state_t current_level =
    LEVEL_UNKNOWN;

/*
 * Current phase of the VERY_LOW blinking pattern.
 *
 * true  = LOW LED illuminated
 * false = LOW LED off
 */
/*
 * bool expresa dos fases. El nombre describe el estado físico deseado, no el
 * nivel lógico; VERY_LOW sigue activo tanto con true como con false.
 */
static bool very_low_led_on = false;


/*
 * Time at which the VERY_LOW LED last changed state.
 */
/*
 * unsigned long es el tipo que devuelve millis() en esta plataforma. El sufijo
 * UL hace que el literal cero también sea unsigned long.
 */
static unsigned long
    last_very_low_blink_change_ms = 0UL;


/*
 * Applies the physical LED output associated with
 * the current logical level and visual phase.
 */
/*
 * Esta función traduce estado lógico + fase visual a tres salidas booleanas.
 * No decide transiciones y no consulta el tiempo. Al ser static, tiene linkage
 * interno y solo puede llamarse desde esta unidad de traducción.
 */
static void set_level_leds(
    level_state_t level
)
{
    switch (level)
    {
        case LEVEL_VERY_LOW:
            /*
             * Solo la primera salida depende de la fase de parpadeo. Los LED
             * MEDIUM y HIGH permanecen apagados.
             */
            indicator_leds_set(
                very_low_led_on,
                false,
                false
            );
            break;

        case LEVEL_LOW:
            /* LOW comparte LED físico con VERY_LOW, pero lo deja fijo. */
            indicator_leds_set(
                true,
                false,
                false
            );
            break;

        case LEVEL_MEDIUM:
            indicator_leds_set(
                false,
                true,
                false
            );
            break;

        case LEVEL_HIGH:
            indicator_leds_set(
                false,
                false,
                true
            );
            break;

        case LEVEL_UNKNOWN:
        default:
            /* Estado sin medida o valor inesperado: salida segura, todo off. */
            indicator_leds_off();
            break;
    }
}


/*
 * Initializes the visual representation when the
 * logical level changes.
 */
/*
 * No debe llamarse en cada muestra: reiniciar continuamente el instante y la
 * fase impediría que transcurriesen 250 ms y el LED podría quedarse encendido.
 * Por eso level_indicator_update() la invoca solo al entrar en otro nivel.
 */
static void start_level_visual(
    level_state_t level
)
{
    if (level == LEVEL_VERY_LOW)
    {
        /*
         * Begin the warning with the LED illuminated,
         * giving immediate feedback when VERY_LOW
         * becomes active.
         */
        very_low_led_on = true;

        /* millis() toma una fotografía del contador temporal actual. */
        last_very_low_blink_change_ms =
            millis();
    }
    else
    {
        /*
         * Other levels do not use the blinking phase.
         */
        /*
         * Se limpia la fase para que no quede un true antiguo con significado
         * aparente mientras el patrón está inactivo.
         */
        very_low_led_on = false;
    }

    /* La nueva representación aparece inmediatamente al cambiar de nivel. */
    set_level_leds(level);
}


/*
 * Selects a level without hysteresis.
 *
 * This is used only after startup or reset, when there
 * is no previous level from which to apply hysteresis.
 */
/*
 * La histéresis necesita conocer desde qué estado venimos. UNKNOWN no aporta
 * esa información, así que la primera clasificación usa únicamente umbrales.
 */
static level_state_t select_initial_level(
    float weight_grams
)
{
    /* El operador < excluye exactamente 100 g de VERY_LOW. */
    if (weight_grams <
        VERY_LOW_LOW_THRESHOLD_GRAMS)
    {
        return LEVEL_VERY_LOW;
    }

    /* Aquí ya sabemos que weight_grams es al menos 100 g. */
    if (weight_grams <
        LOW_MEDIUM_THRESHOLD_GRAMS)
    {
        return LEVEL_LOW;
    }

    /* Aquí ya sabemos que weight_grams es al menos 500 g. */
    if (weight_grams <
        MEDIUM_HIGH_THRESHOLD_GRAMS)
    {
        return LEVEL_MEDIUM;
    }

    /* 1000 g y cualquier valor superior seleccionan HIGH. */
    return LEVEL_HIGH;
}


void level_indicator_init(void)
{
    /* La inicialización reutiliza la única operación de reinicio del módulo. */
    level_indicator_reset();
}


void level_indicator_reset(void)
{
    /* Invalida la clasificación anterior. */
    current_level =
        LEVEL_UNKNOWN;

    /* Deja preparada una fase conocida. */
    very_low_led_on = false;

    /*
     * El valor temporal no se usa mientras el nivel sea UNKNOWN, pero se
     * inicializa igualmente para que todo el estado posea un valor definido.
     */
    last_very_low_blink_change_ms =
        millis();

    /* UNKNOWN apaga físicamente las tres salidas. */
    set_level_leds(current_level);
}


void level_indicator_update(
    float weight_grams
)
{
    /*
     * There is no previous state after startup or reset.
     * Select the initial level without hysteresis.
     */
    if (current_level == LEVEL_UNKNOWN)
    {
        current_level =
            select_initial_level(weight_grams);

        /* También inicia correctamente el parpadeo si entra en VERY_LOW. */
        start_level_visual(current_level);
        return;
    }

    /*
     * const impide modificar accidentalmente la fotografía del estado previo.
     * Se usa después para saber si hay que reiniciar la representación visual.
     */
    const level_state_t previous_level =
        current_level;

    /*
     * Cada case describe las transiciones permitidas desde un estado concreto.
     * El orden de las condiciones comprueba primero los saltos más extremos.
     */
    switch (current_level)
    {
        case LEVEL_VERY_LOW:

            /*
             * Allow direct jumps to any higher level
             * when a significant load is added.
             */
            /* 1000 + 20 = 1020 g: salto directo hasta HIGH. */
            if (weight_grams >=
                (MEDIUM_HIGH_THRESHOLD_GRAMS +
                 LEVEL_HYSTERESIS_GRAMS))
            {
                current_level =
                    LEVEL_HIGH;
            }
            /* 500 + 20 = 520 g: salto directo hasta MEDIUM. */
            else if (weight_grams >=
                     (LOW_MEDIUM_THRESHOLD_GRAMS +
                      LEVEL_HYSTERESIS_GRAMS))
            {
                current_level =
                    LEVEL_MEDIUM;
            }
            /* 100 + 20 = 120 g: transición ordinaria a LOW. */
            else if (weight_grams >=
                     (VERY_LOW_LOW_THRESHOLD_GRAMS +
                      LEVEL_HYSTERESIS_GRAMS))
            {
                current_level =
                    LEVEL_LOW;
            }

            /* Entre los límites anteriores se conserva VERY_LOW. */
            break;

        case LEVEL_LOW:

            /*
             * Allow a direct jump from LOW to HIGH.
             */
            if (weight_grams >=
                (MEDIUM_HIGH_THRESHOLD_GRAMS +
                 LEVEL_HYSTERESIS_GRAMS))
            {
                current_level =
                    LEVEL_HIGH;
            }
            else if (weight_grams >=
                     (LOW_MEDIUM_THRESHOLD_GRAMS +
                      LEVEL_HYSTERESIS_GRAMS))
            {
                current_level =
                    LEVEL_MEDIUM;
            }
            /* 100 - 20 = 80 g: solo entonces vuelve a VERY_LOW. */
            else if (weight_grams <=
                     (VERY_LOW_LOW_THRESHOLD_GRAMS -
                      LEVEL_HYSTERESIS_GRAMS))
            {
                current_level =
                    LEVEL_VERY_LOW;
            }

            /* Entre 80 y 520 g se conserva LOW. */
            break;

        case LEVEL_MEDIUM:

            if (weight_grams >=
                (MEDIUM_HIGH_THRESHOLD_GRAMS +
                 LEVEL_HYSTERESIS_GRAMS))
            {
                current_level =
                    LEVEL_HIGH;
            }
            else if (weight_grams <=
                     (VERY_LOW_LOW_THRESHOLD_GRAMS -
                      LEVEL_HYSTERESIS_GRAMS))
            {
                /*
                 * Allow a direct jump from MEDIUM
                 * to VERY_LOW.
                 */
                current_level =
                    LEVEL_VERY_LOW;
            }
            else if (weight_grams <=
                     (LOW_MEDIUM_THRESHOLD_GRAMS -
                      LEVEL_HYSTERESIS_GRAMS))
            {
                current_level =
                    LEVEL_LOW;
            }

            break;

        case LEVEL_HIGH:

            /*
             * Allow direct jumps to lower levels when
             * most or all of the load is removed.
             */
            if (weight_grams <=
                (VERY_LOW_LOW_THRESHOLD_GRAMS -
                 LEVEL_HYSTERESIS_GRAMS))
            {
                current_level =
                    LEVEL_VERY_LOW;
            }
            else if (weight_grams <=
                     (LOW_MEDIUM_THRESHOLD_GRAMS -
                      LEVEL_HYSTERESIS_GRAMS))
            {
                current_level =
                    LEVEL_LOW;
            }
            else if (weight_grams <=
                     (MEDIUM_HIGH_THRESHOLD_GRAMS -
                      LEVEL_HYSTERESIS_GRAMS))
            {
                current_level =
                    LEVEL_MEDIUM;
            }

            break;

        case LEVEL_UNKNOWN:
        default:

            /*
             * Recover safely from an unexpected state.
             */
            level_indicator_reset();
            return;
    }

    /*
    * Restart the visual representation only when the
    * logical state actually changes.
    */
    if (current_level != previous_level)
    {
        start_level_visual(current_level);
    }
}

void level_indicator_update_visual(void)
{
    /*
     * Only VERY_LOW has a time-dependent pattern.
     */
    if (current_level != LEVEL_VERY_LOW)
    {
        /* Retorno temprano: los estados fijos no requieren trabajo periódico. */
        return;
    }

    /* Una sola lectura evita comparar instantes obtenidos en momentos distintos. */
    const unsigned long now = millis();

    /*
     * Unsigned subtraction remains correct when
     * millis() eventually overflows.
     */
    /*
     * Si todavía no han pasado 250 ms se devuelve el control. No se espera. El
     * resto de app_update() puede seguir midiendo, leyendo botones e imprimiendo.
     */
    if ((now - last_very_low_blink_change_ms) <
        VERY_LOW_BLINK_PERIOD_MS)
    {
        return;
    }

    /*
     * Se usa now, no last + periodo. Si la aplicación llega tarde, se omiten
     * cambios atrasados y el patrón se reanuda desde el instante real actual.
     */
    last_very_low_blink_change_ms = now;

    /* ! invierte la fase: true pasa a false y false pasa a true. */
    very_low_led_on =
        !very_low_led_on;

    /* Solo ahora se produce una escritura física nueva en los LED. */
    set_level_leds(current_level);
}

const char *level_indicator_get_state_name(void)
{
    /* Traduce el estado privado a texto para la consola. */
    switch (current_level)
    {
        case LEVEL_VERY_LOW:
            return "VERY_LOW";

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
