/*
 * COPIA DIDÁCTICA DE v0.10-native-scale-tests
 *
 * Backend GPIO específico del ATmega328P. Implementa exactamente el contrato
 * de hal_gpio.h, pero sustituye pinMode(), digitalRead() y digitalWrite() por
 * accesos directos a DDRx, PORTx y PINx.
 *
 * La aplicación sigue usando números compatibles con Arduino Nano. Este
 * archivo privado traduce cada número a tres direcciones de registro y una
 * máscara. El resto del firmware no conoce esa traducción.
 */

/*
 * Declara DDRB/DDRC/DDRD, PORTB/PORTC/PORTD y PINB/PINC/PIND. En avr-libc,
 * esos nombres permiten acceder a las direcciones de E/S del microcontrolador.
 */
#include <avr/io.h>

/* bool, true y false, también disponibles cuando este archivo se compila como C. */
#include <stdbool.h>
/* NULL para representar punteros que no apuntan a ningún registro válido. */
#include <stddef.h>
/* uint8_t: los registros GPIO y las máscaras ocupan ocho bits. */
#include <stdint.h>

/* Protege las operaciones read-modify-write sobre registros compartidos. */
#include "hal_critical.h"
/* Publica el tipo de pin y las cinco funciones que este backend define. */
#include "hal_gpio.h"


/*
 * Los identificadores 0..7 se corresponden directamente con PD0..PD7.
 * Basta el límite superior porque hal_gpio_pin_t es uint8_t y no puede ser
 * negativo.
 */
#define AVR_GPIO_PORT_D_LAST_PIN 7U

/* Los identificadores 8..13 se convierten en PB0..PB5 restando 8. */
#define AVR_GPIO_PORT_B_FIRST_PIN 8U
#define AVR_GPIO_PORT_B_LAST_PIN  13U

/* Los identificadores 14..19, también llamados A0..A5, son PC0..PC5. */
#define AVR_GPIO_PORT_C_FIRST_PIN 14U
#define AVR_GPIO_PORT_C_LAST_PIN  19U


/*
 * Resultado interno de la traducción de un pin.
 *
 * `volatile uint8_t *` se lee de derecha a izquierda como "puntero a byte
 * volatile". El puntero contiene la dirección del registro. `volatile` recae
 * sobre el objeto apuntado: cada acceso mediante `*puntero` debe materializarse
 * porque el hardware puede observarlo o cambiarlo fuera del flujo normal.
 *
 * Una sola estructura reúne datos que siempre deben permanecer coherentes:
 * registros DDR/PORT/PIN del mismo puerto, máscara y validez.
 */
typedef struct
{
    volatile uint8_t *direction_register;
    volatile uint8_t *output_register;
    volatile uint8_t *input_register;
    uint8_t bit_mask;
    bool valid;
} avr_gpio_pin_mapping_t;


/*
 * `static` da linkage interno: ningún otro archivo puede enlazar esta ayuda.
 * `inline` permite al compilador integrar el cuerpo donde se usa, aunque no lo
 * obliga a hacerlo. La corrección no depende de que realmente se inlinee.
 */
static inline avr_gpio_pin_mapping_t
avr_gpio_make_invalid_mapping(void)
{
    /*
     * Inicializador designado de C: cada `.campo = valor` documenta qué miembro
     * recibe el dato y no depende de recordar el orden de la estructura.
     */
    const avr_gpio_pin_mapping_t mapping =
    {
        .direction_register = NULL,
        .output_register = NULL,
        .input_register = NULL,
        .bit_mask = 0U,
        .valid = false
    };

    /* La estructura se devuelve por valor; el llamador recibe su propia copia. */
    return mapping;
}


/* Construye una traducción válida a partir de un puerto y una posición de bit. */
static inline avr_gpio_pin_mapping_t
avr_gpio_make_mapping(
    volatile uint8_t *direction_register,
    volatile uint8_t *output_register,
    volatile uint8_t *input_register,
    uint8_t bit_position
)
{
    const avr_gpio_pin_mapping_t mapping =
    {
        .direction_register = direction_register,
        .output_register = output_register,
        .input_register = input_register,
        /*
         * 1U contiene un único uno en la posición 0. Desplazarlo crea una
         * máscara one-hot. El cast expresa que el resultado final cabe en el
         * registro de ocho bits para todas las posiciones admitidas.
         */
        .bit_mask = (uint8_t)(1U << bit_position),
        .valid = true
    };

    return mapping;
}


/* Traduce un identificador público compatible con Nano a recursos AVR. */
static inline avr_gpio_pin_mapping_t
avr_gpio_get_pin_mapping(
    hal_gpio_pin_t pin
)
{
    /* 0..7: la posición dentro de PORTD coincide con el propio número. */
    if (pin <= AVR_GPIO_PORT_D_LAST_PIN)
    {
        return avr_gpio_make_mapping(
            /* `&` obtiene la dirección del registro en vez de leer su valor. */
            &DDRD,
            &PORTD,
            &PIND,
            pin
        );
    }

    /* 8..13: PORTB, posiciones 0..5. `&&` exige cumplir ambos límites. */
    if ((pin >= AVR_GPIO_PORT_B_FIRST_PIN) &&
        (pin <= AVR_GPIO_PORT_B_LAST_PIN))
    {
        return avr_gpio_make_mapping(
            &DDRB,
            &PORTB,
            &PINB,
            (uint8_t)(
                pin - AVR_GPIO_PORT_B_FIRST_PIN
            )
        );
    }

    /* 14..19: PORTC, posiciones 0..5. A6 y A7 no son GPIO digitales. */
    if ((pin >= AVR_GPIO_PORT_C_FIRST_PIN) &&
        (pin <= AVR_GPIO_PORT_C_LAST_PIN))
    {
        return avr_gpio_make_mapping(
            &DDRC,
            &PORTC,
            &PINC,
            (uint8_t)(
                pin - AVR_GPIO_PORT_C_FIRST_PIN
            )
        );
    }

    /* 20..255 no provocan shift inválido ni acceso mediante puntero nulo. */
    return avr_gpio_make_invalid_mapping();
}


/* Configura entrada de alta impedancia y deja desactivado el pull-up interno. */
void hal_gpio_configure_input(
    hal_gpio_pin_t pin
)
{
    const avr_gpio_pin_mapping_t mapping =
        avr_gpio_get_pin_mapping(pin);

    /* El contrato no devuelve error: un pin no soportado se convierte en no-op. */
    if (!mapping.valid)
    {
        return;
    }

    /*
     * Se guarda el estado previo de interrupciones. Así una llamada hecha
     * dentro de otra región crítica no las reactiva accidentalmente al salir.
     */
    const hal_critical_state_t previous_state =
        hal_critical_enter();

    /*
     * `~mask` invierte los bits: el bit objetivo queda a 0 y los demás a 1.
     * AND-assign borra solo ese bit de DDRx: 0 significa entrada.
     */
    *mapping.direction_register &=
        (uint8_t)~mapping.bit_mask;

    /* Con DDRx=0, borrar el latch PORTx desactiva el pull-up interno. */
    *mapping.output_register &=
        (uint8_t)~mapping.bit_mask;

    /* Restaura exactamente el estado que existía al entrar. */
    hal_critical_exit(previous_state);
}


/* Configura entrada y habilita la resistencia pull-up interna del ATmega328P. */
void hal_gpio_configure_input_pullup(
    hal_gpio_pin_t pin
)
{
    const avr_gpio_pin_mapping_t mapping =
        avr_gpio_get_pin_mapping(pin);

    if (!mapping.valid)
    {
        return;
    }

    const hal_critical_state_t previous_state =
        hal_critical_enter();

    /* DDRx=0 selecciona entrada. */
    *mapping.direction_register &=
        (uint8_t)~mapping.bit_mask;

    /* Con el pin como entrada, PORTx=1 habilita su pull-up. */
    *mapping.output_register |=
        mapping.bit_mask;

    hal_critical_exit(previous_state);
}


/* Configura una salida sin alterar deliberadamente su latch PORTx actual. */
void hal_gpio_configure_output(
    hal_gpio_pin_t pin
)
{
    const avr_gpio_pin_mapping_t mapping =
        avr_gpio_get_pin_mapping(pin);

    if (!mapping.valid)
    {
        return;
    }

    const hal_critical_state_t previous_state =
        hal_critical_enter();

    /* OR-assign pone a 1 solo el bit objetivo: DDRx=1 significa salida. */
    *mapping.direction_register |=
        mapping.bit_mask;

    hal_critical_exit(previous_state);
}


/* Lee el nivel físico observado en el pin, no el latch escrito en PORTx. */
bool hal_gpio_read(
    hal_gpio_pin_t pin
)
{
    const avr_gpio_pin_mapping_t mapping =
        avr_gpio_get_pin_mapping(pin);

    /* Resultado seguro y determinista para cualquier identificador no válido. */
    if (!mapping.valid)
    {
        return false;
    }

    /*
     * AND aísla el bit del PINx. Comparar con cero normaliza cualquier máscara
     * distinta de cero a `true` y el cero a `false`.
     *
     * Esta lectura no es read-modify-write y no necesita región crítica.
     */
    return (
        (*mapping.input_register &
         mapping.bit_mask) != 0U
    );
}


/* Escribe HIGH o LOW preservando los otros siete bits de PORTx. */
void hal_gpio_write(
    hal_gpio_pin_t pin,
    bool level
)
{
    const avr_gpio_pin_mapping_t mapping =
        avr_gpio_get_pin_mapping(pin);

    if (!mapping.valid)
    {
        return;
    }

    const hal_critical_state_t previous_state =
        hal_critical_enter();

    if (level)
    {
        /* HIGH: OR con la máscara pone a 1 solo el bit objetivo. */
        *mapping.output_register |=
            mapping.bit_mask;
    }
    else
    {
        /* LOW: AND con la máscara invertida borra solo el bit objetivo. */
        *mapping.output_register &=
            (uint8_t)~mapping.bit_mask;
    }

    hal_critical_exit(previous_state);
}
