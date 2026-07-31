/*
 * CONFIGURACIÓN DE COMPILACIÓN DE v0.2
 *
 * Este archivo reúne valores compartidos. No contiene funciones y no tiene un
 * config.cpp asociado. Cambiar un valor exige recompilar y volver a cargar el
 * firmware; todavía no es configuración persistente.
 */

#ifndef CONFIG_H
#define CONFIG_H

/* Declara uint8_t, un entero sin signo de exactamente ocho bits. */
#include <stdint.h>

/*
 * HX711 connections.
 */
/*
 * static: cada unidad que incluya la cabecera recibe un nombre con linkage
 * interno. const: el programa no puede modificar la entidad después de su
 * inicialización. U: el literal es entero sin signo.
 */
static const uint8_t LOADCELL_DOUT_PIN = 2U;
static const uint8_t LOADCELL_SCK_PIN = 3U;

/*
 * User input.
 */
static const uint8_t TARE_BUTTON_PIN = 4U;

/*
 * Level indicator LEDs.
 */
static const uint8_t LOW_LEVEL_LED_PIN = 5U;
static const uint8_t MEDIUM_LEVEL_LED_PIN = 6U;
static const uint8_t HIGH_LEVEL_LED_PIN = 7U;

/*
 * HX711 sampling configuration.
 */
static const uint8_t TARE_SAMPLES = 20U;
static const uint8_t WEIGHT_SAMPLES = 1U;

/*
 * Timing configuration.
 */
static const unsigned long BUTTON_DEBOUNCE_MS = 40UL;
static const unsigned long PRINT_PERIOD_MS = 500UL;

/* UL fuerza literales de tipo unsigned long, el tipo temporal usado aquí. */

/*
 * Provisional calibration factor for the current
 * mechanical assembly.
 */
static const float CALIBRATION_FACTOR = 45.589332F;

/* F evita que el literal sea double: se expresa directamente como float. */

/*
 * Provisional level thresholds.
 */
static const float LOW_MEDIUM_THRESHOLD_GRAMS = 500.0F;
static const float MEDIUM_HIGH_THRESHOLD_GRAMS = 1000.0F;

/*
 * Prevents rapid level changes around the thresholds.
 */
static const float LEVEL_HYSTERESIS_GRAMS = 20.0F;

/* Fin de la guarda CONFIG_H. */
#endif
