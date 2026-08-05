/*
 * COPIA DIDÁCTICA DE v0.10-native-scale-tests
 *
 * Backend temporal directo para el ATmega328P del Nano a 16 MHz. Timer1 crea
 * una interrupción cada milisegundo y un bucle de AVR libc forma las pausas en
 * microsegundos usadas por el HX711. Los comentarios educativos amplían los
 * originales; las directivas, declaraciones y sentencias siguen siendo las
 * del tag de producción.
 */

/* ISR(), TIMER1_COMPA_vect y las operaciones globales de interrupción. */
#include <avr/interrupt.h>
/* Registros de Timer1, nombres de bits y la macro _BV(). */
#include <avr/io.h>
/* _delay_loop_2(): bucle ensamblador con contador de 16 bits. */
#include <util/delay_basic.h>

/* uint16_t, uint32_t y UINT16_MAX con anchura conocida. */
#include <stdint.h>

/* La lectura multibyte y la configuración deben poder ser atómicas. */
#include "hal_critical.h"
/* Contrato público que implementa esta unidad C. */
#include "hal_time.h"


/*
 * F_CPU no es una variable: el sistema de build debe definir esta macro con
 * la frecuencia de CPU. Sin ella no se pueden convertir ciclos en tiempo.
 */
#ifndef F_CPU
#error "F_CPU must be defined"
#endif

/*
 * El backend histórico solo fue diseñado y validado para el Nano a 16 MHz.
 * Fallar al compilar es más seguro que generar silenciosamente tiempos falsos.
 */
#if F_CPU != 16000000UL
#error "hal_time_avr.c currently requires F_CPU = 16 MHz"
#endif


/* Timer1 divide el reloj de CPU por 64 antes de incrementar TCNT1. */
#define HAL_TIME_TIMER1_PRESCALER 64UL

/* 16 000 000 / 64 / 1000 = 250 incrementos por milisegundo. */
#define HAL_TIME_TIMER1_TICKS_PER_MS \
    (F_CPU / HAL_TIME_TIMER1_PRESCALER / 1000UL)

/* Al contar desde cero, 250 estados corresponden a TOP = 249. */
#define HAL_TIME_TIMER1_COMPARE_VALUE \
    (HAL_TIME_TIMER1_TICKS_PER_MS - 1UL)

/*
 * _delay_loop_2() consumes four CPU cycles
 * per loop iteration.
 *
 * At 16 MHz:
 *
 *     16 cycles/us / 4 cycles/iteration
 *     = 4 iterations/us
 *
 * Se cuenta el cuerpo del bucle, no el coste de preparar la llamada ni el
 * tiempo añadido por una interrupción. Por eso es una pausa mínima útil para
 * el protocolo, no un cronómetro universal de precisión absoluta.
 */
#define HAL_TIME_DELAY_LOOP_CYCLES 4UL

/* A 16 MHz hay 16 ciclos de CPU por microsegundo. */
#define HAL_TIME_CPU_CYCLES_PER_US \
    (F_CPU / 1000000UL)

/* 16 ciclos/us / 4 ciclos/iteración = 4 iteraciones/us. */
#define HAL_TIME_DELAY_ITERATIONS_PER_US \
    (HAL_TIME_CPU_CYCLES_PER_US / \
     HAL_TIME_DELAY_LOOP_CYCLES)

/*
 * _delay_loop_2() accepts a 16-bit iteration count.
 *
 * At four iterations per microsecond:
 *
 *     65535 / 4 = 16383 us
 *
 * Larger requested delays are divided into chunks.
 *
 * La división entera elige el mayor bloque de microsegundos cuya conversión
 * todavía cabe en el argumento uint16_t del bucle.
 */
#define HAL_TIME_DELAY_MAX_CHUNK_US \
    (UINT16_MAX / \
     HAL_TIME_DELAY_ITERATIONS_PER_US)

/*
 * Esta comprobación exige que el número de ticks por milisegundo sea entero;
 * de lo contrario el truncado de la división introduciría error sistemático.
 */
#if \
    (F_CPU % \
     (HAL_TIME_TIMER1_PRESCALER * 1000UL)) != 0UL

#error \
    "Timer1 cannot produce an exact 1 ms interval"

#endif


/* OCR1A es de 16 bits: puede representar TOP desde 0 hasta 65535. */
#if HAL_TIME_TIMER1_TICKS_PER_MS > 65536UL
#error "Timer1 compare value does not fit in 16 bits"
#endif

/* La conversión usada necesita ciclos/us enteros. */
#if (F_CPU % 1000000UL) != 0UL
#error "F_CPU must contain a whole number of cycles per microsecond"
#endif

/* Y ese número debe dividirse exactamente entre los cuatro ciclos del bucle. */
#if \
    (HAL_TIME_CPU_CYCLES_PER_US % \
     HAL_TIME_DELAY_LOOP_CYCLES) != 0UL

#error \
    "_delay_loop_2 cannot represent an exact microsecond at this F_CPU"

#endif


/*
 * Project-owned millisecond counter.
 *
 * It is volatile because it is modified asynchronously
 * by the Timer1 compare-match interrupt.
 *
 * static concede linkage interno: ninguna otra unidad puede nombrarlo. El
 * contrato obliga a obtener una fotografía mediante hal_time_millis().
 * volatile obliga a observar la memoria, pero NO vuelve atómico el uint32_t.
 */
static volatile uint32_t elapsed_milliseconds = 0U;


/*
 * Timer1 Compare Match A interrupt.
 *
 * Timer1 is configured to reach OCR1A once every
 * millisecond. In CTC mode, the timer counter is
 * automatically cleared after the compare match.
 *
 * ISR() genera el símbolo/vector y el prólogo/epílogo apropiados. La rutina
 * se limita al incremento para mantener pequeña la latencia de interrupción.
 */
ISR(TIMER1_COMPA_vect)
{
    ++elapsed_milliseconds;
}


void hal_time_init(void)
{
    /* Guarda SREG y deshabilita interrupciones durante la configuración. */
    const hal_critical_state_t previous_state =
        hal_critical_enter();

    /*
     * Stop Timer1 and clear its previous configuration.
     *
     * Arduino configures Timer1 during its startup,
     * so the project explicitly takes ownership here.
     *
     * Poner primero TCCR1B a cero elimina la selección de reloj y detiene el
     * contador mientras se cambian TOP, flags y máscaras de interrupción.
     */
    TCCR1A = 0U;
    TCCR1B = 0U;
    TCCR1C = 0U;

    /*
     * Disable all Timer1 interrupts while configuring
     * the peripheral.
     *
     * La asignación completa también descarta cualquier interrupción de
     * overflow, captura o Compare B que hubiese quedado configurada.
     */
    TIMSK1 = 0U;

    /*
     * Reset the hardware counter and the project-owned
     * software counter.
     */
    TCNT1 = 0U;
    elapsed_milliseconds = 0U;

    /*
     * At 16 MHz with a prescaler of 64:
     *
     * Timer clock:
     *     16,000,000 / 64 = 250,000 Hz
     *
     * Counts per millisecond:
     *     250,000 / 1,000 = 250
     *
     * Since counting starts at zero:
     *     OCR1A = 250 - 1 = 249
     *
     * El cast documenta la escritura en el registro de comparación de 16 bits.
     */
    OCR1A =
        (uint16_t)HAL_TIME_TIMER1_COMPARE_VALUE;

    /*
     * Clear any compare-match flag that may have been
     * pending from the previous Timer1 configuration.
     *
     * AVR interrupt flags are cleared by writing a one
     * to the corresponding bit.
     *
     * _BV(OCF1A) equivale a una máscara con ese único bit a uno. Aquí escribir
     * cero no limpiaría el flag; es una semántica especial del periférico.
     */
    TIFR1 = _BV(OCF1A);

    /*
     * Enable the Timer1 Compare Match A interrupt.
     *
     * Global interrupts remain in their previous state
     * until hal_critical_exit() is called.
     *
     * OCIE1A habilita la fuente local. También hace falta que el bit global I
     * de SREG esté habilitado, algo que se restaura al terminar.
     */
    TIMSK1 = _BV(OCIE1A);

    /*
     * Start Timer1:
     *
     * WGM12 = 1:
     *     CTC mode with OCR1A as TOP.
     *
     * CS11 = 1 and CS10 = 1:
     *     Clock prescaler = 64.
     *
     * Las máscaras se combinan con OR porque pertenecen al mismo registro.
     * TCCR1A quedó a cero, así que WGM13:0 forma el patrón CTC 0100.
     */
    TCCR1B =
        _BV(WGM12) |
        _BV(CS11) |
        _BV(CS10);

    /* Restaura exactamente el SREG guardado; no habilita a ciegas. */
    hal_critical_exit(previous_state);
}


uint32_t hal_time_millis(void)
{
    /*
     * The ATmega328P is an 8-bit microcontroller.
     *
     * Reading a 32-bit value requires several machine
     * instructions, so the read must be protected from
     * interruption by the Timer1 ISR.
     *
     * Sin protección podrían mezclarse, por ejemplo, bytes anteriores y
     * posteriores al paso 0x0000FFFF -> 0x00010000.
     */
    const hal_critical_state_t previous_state =
        hal_critical_enter();

    /* La variable local normal conserva una fotografía coherente. */
    const uint32_t current_time =
        elapsed_milliseconds;

    /* Salir antes del return reduce al mínimo la sección crítica. */
    hal_critical_exit(previous_state);

    return current_time;
}

void hal_time_delay_us(
    uint16_t microseconds
)
{
    /*
     * Passing zero directly to _delay_loop_2()
     * would not mean zero iterations.
     *
     * Its 16-bit counter would wrap and execute
     * 65536 iterations, so zero must be handled
     * explicitly.
     *
     * El while evita por construcción llamar al bucle cuando se piden 0 us.
     */
    while (microseconds > 0U)
    {
        /* Por defecto se intentará consumir todo lo que quede. */
        uint16_t chunk_us = microseconds;

        /* Limita el bloque para que iteraciones no desborde uint16_t. */
        if (chunk_us >
            HAL_TIME_DELAY_MAX_CHUNK_US)
        {
            chunk_us =
                (uint16_t)
                HAL_TIME_DELAY_MAX_CHUNK_US;
        }

        /*
         * La promoción a uint32_t hace la multiplicación en un tipo capaz de
         * representar el intermedio; el resultado acotado se reduce después.
         */
        const uint16_t loop_iterations =
            (uint16_t)(
                (uint32_t)chunk_us *
                HAL_TIME_DELAY_ITERATIONS_PER_US
            );

        /* Cada iteración consume cuatro ciclos de CPU en este primitivo AVR. */
        _delay_loop_2(loop_iterations);

        /* Resta el bloque ya realizado; uint16_t sigue siendo suficiente. */
        microseconds =
            (uint16_t)(
                microseconds - chunk_us
            );
    }
}
