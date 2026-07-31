/*
 * INTERFAZ PÚBLICA DEL MÓDULO DE BÁSCULA
 *
 * Esta cabecera no incluye HX711.h ni expone la clase HX711. La aplicación
 * depende de operaciones del dominio de la báscula, no de métodos de Bogde.
 */

#ifndef SCALE_H
#define SCALE_H

/* Declara bool, true y false sin depender de Arduino.h. */
#include <stdbool.h>

/*
 * Initializes the load-cell measurement system.
 *
 * Returns true when the HX711 is detected and ready.
 */
bool scale_init(void);


/*
 * Sets the current load as the zero reference.
 */
void scale_tare(void);


/*
 * Attempts to obtain a new weight measurement.
 *
 * Returns true when a new measurement was available.
 * The result is written to weight_grams.
 */
/*
 * El retorno bool informa de disponibilidad. El puntero permite entregar la
 * masa sin confundir "no hay dato" con un valor numérico válido como 0.0 g.
 */
bool scale_read_weight(float *weight_grams);


/*
 * Returns the current tare offset in raw ADC counts.
 *
 * This is mainly useful for diagnostics.
 */
long scale_get_offset(void);


/*
 * Returns the calibration factor currently in use.
 */
float scale_get_calibration_factor(void);

#endif
