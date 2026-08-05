/*
 * COPIA DIDÁCTICA DE v0.10-native-scale-tests
 *
 * Sustituto determinista de hx711_driver.c para probar scale.cpp en el PC.
 * Implementa la misma API pública que el driver real, pero responde desde una
 * cola en memoria y registra llamadas. No simula pines, pulsos, tiempo ni ADC.
 */

#include "fake_hx711_driver.h"

#include <stddef.h>

#define FAKE_HX711_MAX_READINGS 256U

/* Una entrada de la cola conserva tanto el estado como el valor asociado. */
typedef struct
{
    hx711_status_t status;
    int32_t raw_value;
} fake_hx711_reading_t;

/* Respuestas programables de las operaciones que no consumen la cola. */
static hx711_status_t init_status =
    HX711_STATUS_OK;

static hx711_status_t wait_ready_status =
    HX711_STATUS_OK;

static bool ready_state = true;

/*
 * 256 posiciones permiten preparar las 255 lecturas máximas solicitables por
 * uint8_t y conservar margen. Los índices son uint16_t para representar 256.
 */
static fake_hx711_reading_t readings[
    FAKE_HX711_MAX_READINGS
];

static uint16_t prepared_reading_count = 0U;
static uint16_t consumed_reading_count = 0U;
static bool sequence_exhausted = false;

/* Contadores spy: describen las colaboraciones de scale con el driver. */
static uint32_t init_call_count = 0U;
static uint32_t wait_ready_call_count = 0U;
static uint32_t is_ready_call_count = 0U;
static uint32_t read_raw_call_count = 0U;

/* Últimos argumentos observados en hx711_init() y hx711_wait_ready(). */
static uint8_t last_data_pin = 0U;
static uint8_t last_clock_pin = 0U;
static uint32_t last_timeout_ms = 0U;


void fake_hx711_driver_reset(void)
{
    /* setUp() llama aquí para que ningún test herede estado de otro. */
    init_status = HX711_STATUS_OK;
    wait_ready_status = HX711_STATUS_OK;
    ready_state = true;

    prepared_reading_count = 0U;
    consumed_reading_count = 0U;
    sequence_exhausted = false;

    init_call_count = 0U;
    wait_ready_call_count = 0U;
    is_ready_call_count = 0U;
    read_raw_call_count = 0U;

    last_data_pin = 0U;
    last_clock_pin = 0U;
    last_timeout_ms = 0U;
}


void fake_hx711_driver_set_init_status(
    hx711_status_t status
)
{
    init_status = status;
}


void fake_hx711_driver_set_wait_ready_status(
    hx711_status_t status
)
{
    wait_ready_status = status;
}


void fake_hx711_driver_set_ready(
    bool ready
)
{
    ready_state = ready;
}


bool fake_hx711_driver_push_reading(
    hx711_status_t status,
    int32_t raw_value
)
{
    /* No se escribe fuera del array si el escenario intenta superar 256. */
    if (prepared_reading_count >=
        FAKE_HX711_MAX_READINGS)
    {
        return false;
    }

    readings[prepared_reading_count].status =
        status;

    readings[prepared_reading_count].raw_value =
        raw_value;

    ++prepared_reading_count;

    return true;
}


/* Los getters siguientes no modifican el escenario; exponen el registro. */

uint32_t fake_hx711_driver_get_init_call_count(void)
{
    return init_call_count;
}


uint32_t
fake_hx711_driver_get_wait_ready_call_count(void)
{
    return wait_ready_call_count;
}


uint32_t fake_hx711_driver_get_is_ready_call_count(void)
{
    return is_ready_call_count;
}


uint32_t fake_hx711_driver_get_read_raw_call_count(void)
{
    return read_raw_call_count;
}


uint8_t fake_hx711_driver_get_last_data_pin(void)
{
    return last_data_pin;
}


uint8_t fake_hx711_driver_get_last_clock_pin(void)
{
    return last_clock_pin;
}


uint32_t fake_hx711_driver_get_last_timeout_ms(void)
{
    return last_timeout_ms;
}


uint16_t
fake_hx711_driver_get_consumed_reading_count(void)
{
    return consumed_reading_count;
}


bool fake_hx711_driver_sequence_was_exhausted(void)
{
    return sequence_exhausted;
}


/*
 * A partir de aquí comienza la implementación falsa de la API pública real.
 * Durante el enlazado estas definiciones satisfacen las referencias de
 * scale.cpp; hx711_driver.c queda deliberadamente fuera del ejecutable.
 */

hx711_status_t hx711_init(
    hx711_t *device,
    uint8_t data_pin,
    uint8_t clock_pin
)
{
    ++init_call_count;

    last_data_pin = data_pin;
    last_clock_pin = clock_pin;

    if ((init_status == HX711_STATUS_OK) &&
        (device != NULL))
    {
        /* Imita el estado mínimo que dejaría una inicialización correcta. */
        device->data_pin = data_pin;
        device->clock_pin = clock_pin;
        device->gain = HX711_GAIN_A_128;
        device->initialized = true;
    }

    return init_status;
}


bool hx711_is_ready(
    const hx711_t *device
)
{
    /* El puntero no importa para este escenario, pero se conserva la firma. */
    (void)device;

    ++is_ready_call_count;

    return ready_state;
}


hx711_status_t hx711_wait_ready(
    const hx711_t *device,
    uint32_t timeout_ms
)
{
    (void)device;

    ++wait_ready_call_count;
    /* Guardar el argumento permite comprobar el contrato de 2000 ms. */
    last_timeout_ms = timeout_ms;

    return wait_ready_status;
}


hx711_status_t hx711_read_raw(
    hx711_t *device,
    int32_t *raw_value
)
{
    (void)device;

    ++read_raw_call_count;

    if (consumed_reading_count >=
        prepared_reading_count)
    {
        /* Una lectura extra es un fallo del escenario o del código probado. */
        sequence_exhausted = true;
        return HX711_STATUS_TIMEOUT;
    }

    const fake_hx711_reading_t reading =
        readings[consumed_reading_count];

    ++consumed_reading_count;

    if ((reading.status == HX711_STATUS_OK) &&
        (raw_value != NULL))
    {
        /* En error se conserva el valor de salida del llamador. */
        *raw_value = reading.raw_value;
    }

    return reading.status;
}


hx711_status_t hx711_set_gain(
    hx711_t *device,
    hx711_gain_t gain
)
{
    /* scale.cpp no usa esta operación, pero el fake completa toda la API. */
    if (device != NULL)
    {
        device->gain = gain;
    }

    return HX711_STATUS_OK;
}


hx711_status_t hx711_power_down(
    hx711_t *device
)
{
    /* Stub seguro: no existe electrónica que apagar en el proceso native. */
    (void)device;
    return HX711_STATUS_OK;
}


hx711_status_t hx711_power_up(
    hx711_t *device
)
{
    /* Stub simétrico para satisfacer el contrato público completo. */
    (void)device;
    return HX711_STATUS_OK;
}
