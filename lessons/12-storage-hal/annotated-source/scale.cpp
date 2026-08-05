/*
 * COPIA DIDÁCTICA DE v0.10-native-scale-tests (sin cambios desde v0.6)
 *
 * scale conserva las responsabilidades de medida de alto nivel:
 *
 * - Promediar cuentas brutas.
 * - Guardar el offset de tara en SRAM.
 * - Guardar y validar el factor de calibración.
 * - Calcular cuentas netas y gramos.
 *
 * La diferencia respecto a v0.4 es su dependencia inferior. Ya no usa el
 * objeto C++ HX711 de Bogde; posee una hx711_t y llama al driver C propio.
 * La interfaz scale.h no cambia, por lo que app.cpp tampoco necesita cambiar.
 */

/* isnan(), isinf() y fabsf(). */
#include <math.h>

/* NULL. */
#include <stddef.h>

/* int32_t y uint8_t. */
#include <stdint.h>

/* Pines y cantidades de muestras. */
#include "config.h"

/* Contrato C del nuevo driver. */
#include "hx711_driver.h"

/* Interfaz pública de este módulo. */
#include "scale.h"

/* Inicio dispone de un límite mayor que las lecturas ordinarias. */
#define SCALE_INITIAL_READY_TIMEOUT_MS 2000U

/*
 * Instancia del driver propiedad exclusiva de scale. Al ser static tiene
 * linkage interno y duración estática; sus campos residen en SRAM.
 */
static hx711_t hx711_device;

/* Referencia de cero en cuentas ADC. Bogde ya no la almacena por nosotros. */
static int32_t tare_offset = 0;

/* Cuentas por gramo. 1.0F es un valor temporal válido antes de cargar EEPROM. */
static float current_calibration_factor = 1.0F;

/*
 * Obtiene samples conversiones completas y devuelve su media entera.
 * Esta función es privada porque la aplicación trabaja con gramos o cuentas
 * netas, no con el mecanismo repetitivo de lectura.
 */
static bool scale_read_average_raw(
    int32_t *average_raw,
    uint8_t samples
)
{
    /* Evita desreferenciar NULL y dividir entre cero. */
    if ((average_raw == NULL) || (samples == 0U))
    {
        return false;
    }

    /*
     * v0.5 conserva int32_t para la suma. Con los recuentos y números de
     * muestra actuales funciona, pero no existe protección explícita contra
     * overflow si se modifican mucho esos límites.
     */
    int32_t raw_sum = 0;

    for (uint8_t sample_index = 0U;
         sample_index < samples;
         ++sample_index)
    {
        int32_t raw_value = 0;

        /* El driver escribe raw_value únicamente si devuelve OK. */
        const hx711_status_t status =
            hx711_read_raw(&hx711_device, &raw_value);

        /* Un solo fallo invalida el promedio completo. */
        if (status != HX711_STATUS_OK)
        {
            return false;
        }

        raw_sum += raw_value;
    }

    /* División entera: una fracción de cuenta se trunca hacia cero. */
    *average_raw = raw_sum / (int32_t)samples;

    return true;
}

bool scale_init(void)
{
    /* Configura la instancia, DOUT como entrada y PD_SCK como salida LOW. */
    const hx711_status_t init_status = hx711_init(
        &hx711_device,
        LOADCELL_DOUT_PIN,
        LOADCELL_SCK_PIN
    );

    if (init_status != HX711_STATUS_OK)
    {
        return false;
    }

    /*
     * Verifica que el HX711 produzca una conversión. Es una espera activa,
     * pero termina como máximo al alcanzar el timeout solicitado.
     */
    const hx711_status_t ready_status = hx711_wait_ready(
        &hx711_device,
        SCALE_INITIAL_READY_TIMEOUT_MS
    );

    if (ready_status != HX711_STATUS_OK)
    {
        return false;
    }

    /* Estado de medida conocido antes de tara y carga de calibración. */
    tare_offset = 0;
    current_calibration_factor = 1.0F;

    return true;
}

bool scale_set_calibration_factor(
    float calibration_factor
)
{
    /*
     * A negative calibration factor is valid.
     * Its sign depends on the load-cell wiring direction.
     *
     * Zero, NaN and infinity are not valid.
     */
    if (isnan(calibration_factor) ||
        isinf(calibration_factor) ||
        (fabsf(calibration_factor) < 0.000001F))
    {
        return false;
    }

    current_calibration_factor = calibration_factor;

    return true;
}

void scale_tare(void)
{
    /* Variable temporal: el offset anterior se conserva si la lectura falla. */
    int32_t new_tare_offset = 0;

    if (scale_read_average_raw(
            &new_tare_offset,
            TARE_SAMPLES))
    {
        tare_offset = new_tare_offset;
    }
}

bool scale_read_weight(float *weight_grams)
{
    if (weight_grams == NULL)
    {
        return false;
    }

    /*
     * Preserve the previous non-blocking behaviour:
     * do not start a measurement unless a conversion
     * is already available.
     */
    /*
     * La primera consulta devuelve inmediatamente si DOUT está HIGH. Cuando
     * está LOW, el promedio posterior sí espera cada muestra necesaria.
     */
    if (!hx711_is_ready(&hx711_device))
    {
        return false;
    }

    int32_t average_raw = 0;

    if (!scale_read_average_raw(
            &average_raw,
            WEIGHT_SAMPLES))
    {
        return false;
    }

    /* Resta en dominio entero antes de convertir a float. */
    const int32_t net_counts =
        average_raw - tare_offset;

    /* masa = cuentas netas / (cuentas por gramo). */
    *weight_grams =
        (float)net_counts /
        current_calibration_factor;

    return true;
}

bool scale_read_net_counts(
    float *net_counts,
    uint8_t samples
)
{
    if ((net_counts == NULL) || (samples == 0U))
    {
        return false;
    }

    int32_t average_raw = 0;

    if (!scale_read_average_raw(
            &average_raw,
            samples))
    {
        return false;
    }

    /* La interfaz histórica solicita float aunque las cuentas medias sean int. */
    *net_counts =
        (float)(average_raw - tare_offset);

    return true;
}

long scale_get_offset(void)
{
    /* Conserva el tipo público anterior aunque internamente se use int32_t. */
    return (long)tare_offset;
}

float scale_get_calibration_factor(void)
{
    return current_calibration_factor;
}
