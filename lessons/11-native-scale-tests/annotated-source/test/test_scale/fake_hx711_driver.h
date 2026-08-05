/*
 * COPIA DIDÁCTICA DE v0.10-native-scale-tests
 *
 * Interfaz de control y observación del fake del driver HX711. La primera
 * mitad permite preparar el escenario; la segunda permite preguntar qué hizo
 * scale.cpp. Las funciones hx711_* no aparecen aquí porque ya están declaradas
 * por la cabecera pública real hx711_driver.h.
 */

#ifndef TEST_SCALE_FAKE_HX711_DRIVER_H
#define TEST_SCALE_FAKE_HX711_DRIVER_H

#include <stdbool.h>
#include <stdint.h>

#include "hx711_driver.h"

#ifdef __cplusplus
extern "C" {
#endif

/* Devuelve todo el fake a un estado conocido antes de cada test. */
void fake_hx711_driver_reset(void);

/* Estímulos configurables para inicialización, espera y disponibilidad. */
void fake_hx711_driver_set_init_status(
    hx711_status_t status
);

void fake_hx711_driver_set_wait_ready_status(
    hx711_status_t status
);

void fake_hx711_driver_set_ready(
    bool ready
);

/* Añade a la cola una respuesta de hx711_read_raw(). */
bool fake_hx711_driver_push_reading(
    hx711_status_t status,
    int32_t raw_value
);

/* Contadores usados como spies para comprobar colaboración y cortocircuitos. */
uint32_t fake_hx711_driver_get_init_call_count(void);
uint32_t fake_hx711_driver_get_wait_ready_call_count(void);
uint32_t fake_hx711_driver_get_is_ready_call_count(void);
uint32_t fake_hx711_driver_get_read_raw_call_count(void);

/* Últimos argumentos recibidos por la inicialización y la espera. */
uint8_t fake_hx711_driver_get_last_data_pin(void);
uint8_t fake_hx711_driver_get_last_clock_pin(void);
uint32_t fake_hx711_driver_get_last_timeout_ms(void);

/* Observabilidad de la cola: consumo exacto y lecturas no preparadas. */
uint16_t fake_hx711_driver_get_consumed_reading_count(void);
bool fake_hx711_driver_sequence_was_exhausted(void);

#ifdef __cplusplus
}
#endif

#endif
