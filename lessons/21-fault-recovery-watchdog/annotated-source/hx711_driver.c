/*
 * COPIA DIDÁCTICA DE v0.10-native-scale-tests (sin cambios desde v0.6)
 *
 * Implementación en C del protocolo digital del HX711. El archivo no conoce
 * gramos, tara, calibración, LED, botones ni EEPROM. Tampoco incluye Arduino:
 * toda operación dependiente de plataforma pasa por hx711_platform.h.
 *
 * El protocolo combina tres ideas:
 *
 * 1. DOUT LOW anuncia que existe una conversión.
 * 2. Veinticuatro pulsos desplazan el resultado, MSB primero.
 * 3. Uno, dos o tres pulsos extra eligen canal/ganancia de la conversión
 *    siguiente.
 */

/* Interfaz pública y definición completa de hx711_t. */
#include "hx711_driver.h"

/* Define NULL para validar punteros. */
#include <stddef.h>

/* Operaciones de GPIO, tiempo y región crítica suministradas externamente. */
#include "hx711_platform.h"

/*
 * Límite interno usado por hx711_read_raw(). El sufijo U hace los literales
 * unsigned int y evita conversiones de signo innecesarias.
 */
#define HX711_READ_TIMEOUT_MS 1000U

/* Duración intencionada de cada semiperiodo generado por software. */
#define HX711_CLOCK_DELAY_US  1U

/* El convertidor entrega exactamente 24 bits de complemento a dos. */
#define HX711_DATA_BITS       24U

/*
 * Helper privado: solo reconoce los tres valores que el protocolo define.
 * static concede linkage interno; no forma parte de la API pública.
 */
static bool hx711_gain_is_valid(hx711_gain_t gain)
{
    return (gain == HX711_GAIN_A_128) ||
           (gain == HX711_GAIN_B_32)  ||
           (gain == HX711_GAIN_A_64);
}

hx711_status_t hx711_init(
    hx711_t *device,
    uint8_t data_pin,
    uint8_t clock_pin
)
{
    /* No puede escribirse una estructura inexistente. */
    if (device == NULL)
    {
        return HX711_STATUS_INVALID_ARGUMENT;
    }

    /*
     * Mark the device as uninitialized until GPIO configuration
     * has been completed successfully.
     */
    /*
     * Orden defensivo: si el procedimiento estuviese incompleto, otras
     * operaciones rechazarían la instancia en vez de usarla como válida.
     */
    device->initialized = false;

    /* -> accede a campos a través del puntero recibido. */
    device->data_pin = data_pin;
    device->clock_pin = clock_pin;

    /* La configuración de arranque del driver es canal A, ganancia 128. */
    device->gain = HX711_GAIN_A_128;

    /* DOUT es salida del HX711; PD_SCK es salida del microcontrolador. */
    hx711_platform_configure_input(device->data_pin);
    hx711_platform_configure_output(device->clock_pin);

    /*
     * PD_SCK must normally remain LOW.
     * Leaving it HIGH for too long would power down the HX711.
     */
    hx711_platform_write_pin(device->clock_pin, false);

    /* A partir de aquí las funciones públicas pueden operar. */
    device->initialized = true;

    return HX711_STATUS_OK;
}

bool hx711_is_ready(const hx711_t *device)
{
    /* En una consulta bool, cualquier uso inválido se expresa como false. */
    if (device == NULL)
    {
        return false;
    }

    if (!device->initialized)
    {
        return false;
    }

    /*
     * The HX711 indicates that a conversion is ready by pulling
     * DOUT LOW.
     */
    /* La plataforma devuelve true para HIGH; ! invierte la señal activa-baja. */
    return !hx711_platform_read_pin(device->data_pin);
}

hx711_status_t hx711_wait_ready(
    const hx711_t *device,
    uint32_t timeout_ms
)
{
    if (device == NULL)
    {
        return HX711_STATUS_INVALID_ARGUMENT;
    }

    if (!device->initialized)
    {
        return HX711_STATUS_NOT_INITIALIZED;
    }

    /* Fotografía del contador antes de entrar en el sondeo activo. */
    const uint32_t start_time_ms = hx711_platform_millis();

    /*
     * Busy-wait acotado: el procesador consulta DOUT repetidamente y no hace
     * otro trabajo en este bucle, pero existe una salida temporal finita.
     */
    while (!hx711_is_ready(device))
    {
        /*
         * La resta unsigned mide tiempo transcurrido incluso si el contador
         * de milisegundos desborda una vez dentro de un intervalo corto.
         */
        const uint32_t elapsed_time_ms =
            hx711_platform_millis() - start_time_ms;

        /* >= también vence si una iteración observa el tiempo algo tarde. */
        if (elapsed_time_ms >= timeout_ms)
        {
            return HX711_STATUS_TIMEOUT;
        }
    }

    return HX711_STATUS_OK;
}

hx711_status_t hx711_read_raw(
    hx711_t *device,
    int32_t *raw_value
)
{
    /* Ambos punteros son indispensables: estado y destino del resultado. */
    if ((device == NULL) || (raw_value == NULL))
    {
        return HX711_STATUS_INVALID_ARGUMENT;
    }

    if (!device->initialized)
    {
        return HX711_STATUS_NOT_INITIALIZED;
    }

    /* Protege el número de pulsos extra frente a un enum corrompido. */
    if (!hx711_gain_is_valid(device->gain))
    {
        return HX711_STATUS_INVALID_ARGUMENT;
    }

    /* No comienza a pulsar hasta que DOUT anuncia una conversión completa. */
    const hx711_status_t ready_status =
        hx711_wait_ready(device, HX711_READ_TIMEOUT_MS);

    if (ready_status != HX711_STATUS_OK)
    {
        return ready_status;
    }

    /*
     * El acumulador es uint32_t para que desplazamientos y máscaras sean
     * operaciones binarias bien definidas. Al final se interpreta con signo.
     */
    uint32_t raw_data = 0U;

    /*
     * Se preserva el estado global de interrupciones y se deshabilitan durante
     * los 24 pulsos más los pulsos de selección. En AVR una ISR demasiado larga
     * podría dejar PD_SCK HIGH más de 60 us y activar power-down accidental.
     */
    const hx711_platform_critical_state_t previous_state =
        hx711_platform_enter_critical();

    /* Repite una vez por cada bit, desde el MSB recibido hasta el LSB. */
    for (uint8_t bit_index = 0U;
         bit_index < HX711_DATA_BITS;
         ++bit_index)
    {
        /* Flanco ascendente: el HX711 desplaza/presenta el siguiente bit. */
        hx711_platform_write_pin(device->clock_pin, true);
        hx711_platform_delay_us(HX711_CLOCK_DELAY_US);

        /* Hace hueco en el bit 0 sin perder el orden MSB-first. */
        raw_data <<= 1U;

        if (hx711_platform_read_pin(device->data_pin))
        {
            /* OR con 1 solo modifica el bit menos significativo. */
            raw_data |= 1U;
        }

        /* Completa el pulso y deja PD_SCK en su estado normal LOW. */
        hx711_platform_write_pin(device->clock_pin, false);
        hx711_platform_delay_us(HX711_CLOCK_DELAY_US);
    }

    /*
     * Los valores 1/2/3 de hx711_gain_t se reutilizan intencionadamente como
     * cantidad de pulsos de selección para la conversión siguiente.
     */
    for (uint8_t pulse_index = 0U;
         pulse_index < (uint8_t)device->gain;
         ++pulse_index)
    {
        hx711_platform_write_pin(device->clock_pin, true);
        hx711_platform_delay_us(HX711_CLOCK_DELAY_US);

        hx711_platform_write_pin(device->clock_pin, false);
        hx711_platform_delay_us(HX711_CLOCK_DELAY_US);
    }

    /* Restaura exactamente el SREG guardado por el adaptador AVR. */
    hx711_platform_exit_critical(previous_state);

    /*
     * Extensión de signo manual:
     *
     * 0x00800000 comprueba el bit 23, signo del valor de 24 bits.
     * 0xFF000000 coloca unos en los bits 31..24 cuando era negativo.
     *
     * Ejemplo: 0xFFFFFF (−1 en 24 bits) → 0xFFFFFFFF (−1 en int32_t).
     */
    if ((raw_data & 0x00800000UL) != 0U)
    {
        raw_data |= 0xFF000000UL;
    }

    /* Solo después de completar toda la operación se publica el resultado. */
    *raw_value = (int32_t)raw_data;

    return HX711_STATUS_OK;
}

hx711_status_t hx711_set_gain(
    hx711_t *device,
    hx711_gain_t gain
)
{
    if (device == NULL)
    {
        return HX711_STATUS_INVALID_ARGUMENT;
    }

    if (!device->initialized)
    {
        return HX711_STATUS_NOT_INITIALIZED;
    }

    if (!hx711_gain_is_valid(gain))
    {
        return HX711_STATUS_INVALID_ARGUMENT;
    }

    /* Idempotencia: pedir la configuración ya activa no genera una lectura. */
    if (device->gain == gain)
    {
        return HX711_STATUS_OK;
    }

    /* Snapshot para poder hacer rollback si la comunicación falla. */
    const hx711_gain_t previous_gain = device->gain;

    /*
     * Se actualiza antes de leer porque hx711_read_raw() usa este campo para
     * decidir cuántos pulsos extra debe emitir al final.
     */
    device->gain = gain;

    /*
     * The additional clock pulses at the end of a reading select
     * the channel and gain for the following conversion.
     *
     * Discard one reading so that the next reading uses the newly
     * selected configuration.
     */
    /*
     * La lectura obtenida todavía corresponde a la selección anterior. Sus
     * pulsos finales programan la nueva; por eso su valor se descarta.
     */
    int32_t discarded_reading = 0;

    const hx711_status_t status =
        hx711_read_raw(device, &discarded_reading);

    if (status != HX711_STATUS_OK)
    {
        /* El estado de software vuelve al valor conocido antes del intento. */
        device->gain = previous_gain;
        return status;
    }

    return HX711_STATUS_OK;
}

hx711_status_t hx711_power_down(hx711_t *device)
{
    if (device == NULL)
    {
        return HX711_STATUS_INVALID_ARGUMENT;
    }

    if (!device->initialized)
    {
        return HX711_STATUS_NOT_INITIALIZED;
    }

    /*
     * PD_SCK must remain HIGH for at least 60 microseconds
     * to put the HX711 into power-down mode.
     */
    /* El LOW previo garantiza un flanco ascendente definido. */
    hx711_platform_write_pin(device->clock_pin, false);
    hx711_platform_write_pin(device->clock_pin, true);

    /* 70 us aporta margen sobre el mínimo de 60 us. Se deja el pin HIGH. */
    hx711_platform_delay_us(70U);

    return HX711_STATUS_OK;
}

hx711_status_t hx711_power_up(hx711_t *device)
{
    if (device == NULL)
    {
        return HX711_STATUS_INVALID_ARGUMENT;
    }

    if (!device->initialized)
    {
        return HX711_STATUS_NOT_INITIALIZED;
    }

    /*
     * Pulling PD_SCK LOW wakes the HX711.
     */
    hx711_platform_write_pin(device->clock_pin, false);

    /*
     * After power-up, the HX711 returns to channel A with gain 128.
     *
     * If another configuration was selected, discard one conversion
     * so that the additional clock pulses configure the following
     * conversion with the desired gain.
     */
    if (device->gain != HX711_GAIN_A_128)
    {
        int32_t discarded_reading = 0;

        return hx711_read_raw(device, &discarded_reading);
    }

    return HX711_STATUS_OK;
}
