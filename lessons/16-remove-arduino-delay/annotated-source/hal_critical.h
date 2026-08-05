/*
 * COPIA DIDÁCTICA DE v0.10-native-scale-tests (sin cambios desde v0.6)
 *
 * Interfaz para proteger una secuencia frente a interrupciones. La interfaz
 * no menciona SREG ni cli(); esos detalles pertenecen al backend AVR.
 */

#ifndef HAL_CRITICAL_H
#define HAL_CRITICAL_H

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/*
 * uintptr_t es un entero sin signo capaz de transportar una representación
 * del tamaño de un puntero. Aquí funciona como contenedor opaco: quien usa la
 * HAL debe conservarlo y devolverlo sin interpretar su contenido.
 */
typedef uintptr_t hal_critical_state_t;

/* Guarda el estado anterior, deshabilita interrupciones y devuelve la copia. */
hal_critical_state_t hal_critical_enter(void);

/* Restaura exactamente el estado entregado por la llamada de entrada. */
void hal_critical_exit(
    hal_critical_state_t previous_state
);

#ifdef __cplusplus
}
#endif

#endif
