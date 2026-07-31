/*
 * IMPLEMENTACIÓN REUTILIZABLE DEL PULSADOR CON ANTIRREBOTE
 *
 * El algoritmo opera sobre la instancia cuya dirección recibe. No conoce la
 * acción "tara" y no posee una instancia global propia.
 */

/* pinMode(), digitalRead(), millis(), INPUT_PULLUP, HIGH y LOW. */
#include <Arduino.h>

/* Tipo button_t y firmas públicas que esta unidad implementa. */
#include "button.h"


void button_init(
    /* Dirección de la instancia que se debe rellenar. */
    button_t *button,
    /* Configuración concreta proporcionada por el llamador. */
    uint8_t pin,
    uint32_t debounce_ms
)
{
    /* No se puede escribir mediante un puntero nulo. */
    if (button == nullptr)
    {
        return;
    }

    /* Pull-up interno: pin liberado HIGH; pin unido a masa LOW. */
    pinMode(pin, INPUT_PULLUP);

    /* digitalRead devuelve HIGH o LOW; al convertir a bool quedan true/false. */
    const bool initial_state = digitalRead(pin);

    /* -> accede a un campo del button_t situado en la dirección recibida. */
    button->pin = pin;

    /* Inicializar ambos estados evita inventar una transición al arrancar. */
    button->last_raw_state = initial_state;
    button->stable_state = initial_state;

    /* El temporizador comienza en el instante de inicialización. */
    button->last_change_ms = millis();
    button->debounce_ms = debounce_ms;
}


bool button_was_pressed(button_t *button)
{
    /* En esta función el fallo nulo se comunica con false. */
    if (button == nullptr)
    {
        return false;
    }

    /* Snapshot temporal único para toda la actualización. */
    const uint32_t now = millis();

    /* Lectura eléctrica instantánea, todavía no filtrada. */
    const bool raw_state =
        digitalRead(button->pin);

    /*
     * A raw-state transition restarts the debounce timer.
     */
    if (raw_state != button->last_raw_state)
    {
        /* Memoriza el candidato nuevo y reinicia su periodo de estabilidad. */
        button->last_raw_state = raw_state;
        button->last_change_ms = now;
    }

    /*
     * Accept the new state only after it has remained
     * stable for the configured debounce period.
     */
    /* Resta sin signo: válida incluso cuando millis() desborda. */
    if ((now - button->last_change_ms) >=
        button->debounce_ms)
    {
        if (raw_state != button->stable_state)
        {
            /* Solo aquí el cambio bruto se convierte en estado aceptado. */
            button->stable_state = raw_state;

            /*
             * INPUT_PULLUP:
             *
             * HIGH = released
             * LOW  = pressed
             */
            if (button->stable_state == LOW)
            {
                /* Evento de flanco: true se devuelve una sola actualización. */
                return true;
            }
        }
    }

    /* Sin nueva pulsación estable en esta llamada. */
    return false;
}
