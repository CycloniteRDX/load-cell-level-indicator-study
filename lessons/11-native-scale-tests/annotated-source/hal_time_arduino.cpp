/*
 * COPIA DIDÁCTICA DE v0.10-native-scale-tests
 *
 * Backend temporal anterior, conservado como referencia pero excluido del
 * build del Nano. Sigue siendo una implementación completa del contrato y
 * muestra por qué una misma llamada de inicialización puede hacer trabajo en
 * un backend y ser una operación vacía en otro.
 */

#include <Arduino.h>

#include "hal_time.h"


extern "C" void hal_time_init(void)
{
    /*
     * El runtime Arduino prepara Timer0 y sus servicios temporales antes de
     * llamar a setup(). Este backend no posee ningún periférico adicional que
     * deba configurar, por lo que cumplir el contrato significa no hacer nada.
     */
}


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
