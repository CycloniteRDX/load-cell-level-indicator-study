/*
 * COPIA DIDÁCTICA DE v0.7-native-unit-tests (sin cambios desde v0.6)
 *
 * Contrato temporal mínimo del proyecto. Contiene solo las dos operaciones
 * que ya necesita el firmware: observar milisegundos transcurridos y formar
 * pausas muy cortas en microsegundos para el protocolo del HX711.
 */

#ifndef HAL_TIME_H
#define HAL_TIME_H

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/*
 * Fotografía de un contador modular de 32 bits. No es la hora civil, no tiene
 * por qué empezar en una fecha y terminará desbordando de forma normal.
 */
uint32_t hal_time_millis(void);

/*
 * Espera bloqueante corta. uint16_t limita el argumento a 0..65535; la
 * operación está destinada a temporización de protocolo, no a tareas largas.
 */
void hal_time_delay_us(
    uint16_t microseconds
);

#ifdef __cplusplus
}
#endif

#endif
