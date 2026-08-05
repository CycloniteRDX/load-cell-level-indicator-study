/*
 * COPIA DIDÁCTICA DE v0.10-native-scale-tests (sin cambios desde v0.6)
 *
 * Cabecera pública del driver HX711 propio. Este es el contrato que pueden
 * utilizar tanto archivos C como archivos C++. No contiene la lógica del
 * protocolo ni depende de Arduino.
 *
 * Las sentencias y declaraciones coinciden con producción. Los comentarios
 * en castellano son material de estudio.
 */

/* Guarda de inclusión: evita procesar dos veces las mismas declaraciones. */
#ifndef HX711_DRIVER_H
#define HX711_DRIVER_H

/* bool, true y false para C. En C++ bool ya forma parte del lenguaje. */
#include <stdbool.h>

/* Tipos de anchura fija: uint8_t, uint32_t e int32_t. */
#include <stdint.h>

/*
 * Un compilador C++ define __cplusplus. En ese caso, extern "C" solicita
 * linkage C para que el enlazador encuentre las funciones implementadas por
 * hx711_driver.c. Un compilador C ignora por completo este bloque.
 */
#ifdef __cplusplus
extern "C" {
#endif

/*
 * El valor numérico de cada enumerador no es arbitrario: representa cuántos
 * pulsos adicionales se envían después de los 24 bits de datos.
 *
 * 1 pulso  → canal A, ganancia 128
 * 2 pulsos → canal B, ganancia 32
 * 3 pulsos → canal A, ganancia 64
 */
typedef enum
{
    HX711_GAIN_A_128 = 1,
    HX711_GAIN_B_32  = 2,
    HX711_GAIN_A_64  = 3
} hx711_gain_t;

/*
 * Resultado explícito de una operación. C no dispone de excepciones: el
 * llamador recibe un código y decide cómo reaccionar.
 */
typedef enum
{
    /* La operación terminó correctamente. */
    HX711_STATUS_OK = 0,

    /* Se recibió NULL, una ganancia inválida u otro argumento no aceptado. */
    HX711_STATUS_INVALID_ARGUMENT,

    /* Se intentó usar una instancia antes de hx711_init(). */
    HX711_STATUS_NOT_INITIALIZED,

    /* DOUT no indicó dato disponible dentro del límite temporal. */
    HX711_STATUS_TIMEOUT
} hx711_status_t;

/*
 * Estado de una instancia del driver. No hay memoria dinámica ni variables
 * globales dentro del driver: el llamador reserva una hx711_t y pasa su
 * dirección. Esto permite representar varias instancias con el mismo código.
 */
typedef struct
{
    /* Identificador de pin entendido por la capa de plataforma actual. */
    uint8_t data_pin;
    uint8_t clock_pin;

    /* Configuración que los pulsos finales deben seleccionar. */
    hx711_gain_t gain;

    /* Impide usar estado parcial antes de completar la inicialización. */
    bool initialized;
} hx711_t;

/*
 * Inicializa una instancia y sus pines. device no puede ser NULL.
 * El puntero no es const porque la función escribe todos los campos.
 */
hx711_status_t hx711_init(
    hx711_t *device,
    uint8_t data_pin,
    uint8_t clock_pin
);

/*
 * Consulta instantánea: true significa que DOUT está LOW. No espera.
 * device es const porque observar disponibilidad no modifica la estructura.
 */
bool hx711_is_ready(const hx711_t *device);

/* Espera activamente, pero solo hasta timeout_ms. */
hx711_status_t hx711_wait_ready(
    const hx711_t *device,
    uint32_t timeout_ms
);

/*
 * Lee una conversión con signo. raw_value es un parámetro de salida: la
 * función escribe allí únicamente cuando termina con HX711_STATUS_OK.
 */
hx711_status_t hx711_read_raw(
    hx711_t *device,
    int32_t *raw_value
);

/* Selecciona canal/ganancia para conversiones posteriores. */
hx711_status_t hx711_set_gain(
    hx711_t *device,
    hx711_gain_t gain
);

/* Mantiene PD_SCK HIGH el tiempo requerido para entrar en bajo consumo. */
hx711_status_t hx711_power_down(hx711_t *device);

/* Baja PD_SCK y, si hace falta, vuelve a aplicar la configuración recordada. */
hx711_status_t hx711_power_up(hx711_t *device);

#ifdef __cplusplus
}
#endif

#endif
