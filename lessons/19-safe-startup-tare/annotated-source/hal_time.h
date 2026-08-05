/*
 * COPIA DIDÁCTICA DE v0.15-remove-arduino-delay
 *
 * Contrato temporal mínimo del proyecto. v0.9 añade una inicialización
 * explícita porque el backend AVR necesita configurar Timer1 antes de que
 * cualquier consumidor consulte el contador. La interfaz no revela si la
 * implementación activa es Arduino, AVR o un fake de pruebas.
 */

#ifndef HAL_TIME_H
#define HAL_TIME_H

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/*
 * Inicializa el backend enlazado. En Arduino es una operación vacía; en AVR
 * configura el periférico. Declarar siempre la operación evita que app.cpp
 * necesite conocer qué backend fue seleccionado por el build.
 */
void hal_time_init(void);


/*
 * Fotografía de un contador modular de 32 bits. No es la hora civil, no tiene
 * por qué empezar en una fecha y terminará desbordando de forma normal.
 */
uint32_t hal_time_millis(void);


/*
 * Espera bloqueante larga medida con el contador de milisegundos público.
 * La implementación común no conoce Timer1: toma una marca inicial mediante
 * hal_time_millis() y sondea hasta que la resta unsigned alcanza el intervalo.
 *
 * El caso cero vuelve inmediatamente. Para cualquier valor distinto de cero,
 * el backend debe estar inicializado y sus interrupciones deben poder avanzar;
 * por eso no se puede llamar desde una ISR ni con la interrupción temporal
 * bloqueada durante toda la operación.
 */
void hal_time_delay_ms(
    uint32_t milliseconds
);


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
