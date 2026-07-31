/*
 * COPIA DIDÁCTICA DE v0.7-native-unit-tests (sin cambios desde v0.6)
 *
 * Backend temporal provisional. La interfaz superior ya no depende de
 * Arduino, aunque esta implementación todavía delega en el Arduino Core.
 */

#include <Arduino.h>

#include "hal_time.h"

extern "C" uint32_t hal_time_millis(void)
{
    /* millis() se convierte al tipo explícito prometido por la HAL. */
    return millis();
}

extern "C" void hal_time_delay_us(
    uint16_t microseconds
)
{
    /* La espera sigue siendo bloqueante; la HAL no cambia esa semántica. */
    delayMicroseconds(microseconds);
}
