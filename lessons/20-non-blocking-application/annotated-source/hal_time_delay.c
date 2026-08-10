/*
 * COPIA DIDÁCTICA DE v0.15-remove-arduino-delay
 *
 * Este archivo implementa una política temporal común, no un backend físico.
 * No contiene registros AVR ni funciones Arduino: solo consume el contrato
 * hal_time_millis(). En producción ese símbolo procede de hal_time_avr.c; en
 * native_time_delay lo proporciona fake_hal_time.c.
 *
 * La espera sigue siendo ocupada. La CPU ejecuta el while repetidamente y no
 * vuelve al superloop hasta alcanzar el intervalo. Las interrupciones globales
 * permanecen habilitadas, requisito esencial para que la ISR de Timer1 aumente
 * el contador observado.
 */
#include <stdint.h>

#include "hal_time.h"


void hal_time_delay_ms(
    uint32_t milliseconds
)
{
    /*
     * Avoid reading the time source when no delay was
     * requested.
     */
    if (milliseconds == 0UL)
    {
        return;
    }

    const uint32_t start_time =
        hal_time_millis();

    /*
     * Unsigned subtraction keeps the elapsed-time
     * comparison correct when the 32-bit millisecond
     * counter wraps from UINT32_MAX to zero.
     *
     * The function intentionally remains a blocking
     * busy wait. It does not disable interrupts, so the
     * active timer backend can continue advancing the
     * millisecond counter.
     */
    while (
        (uint32_t)(
            hal_time_millis() -
            start_time
        ) < milliseconds
    )
    {
        /*
         * Busy wait.
         */
    }
}
