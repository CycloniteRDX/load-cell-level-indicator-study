/*
 * IMPLEMENTACIÓN DEL MÓDULO DE BÁSCULA
 *
 * Este es el único módulo propio de v0.2 que conoce directamente la clase
 * HX711 de Bogde. La interfaz pública de scale.h permanece procedural.
 */

/* nullptr y API básica del framework empleada indirectamente por Bogde. */
#include <Arduino.h>
/* Declaración de la clase HX711 externa. */
#include <HX711.h>

/* Pines, muestras y factor de calibración. */
#include "config.h"
/* Contrato público que se define a continuación. */
#include "scale.h"


/*
 * Private HX711 object.
 *
 * static makes it accessible only inside this source file.
 */
/*
 * Construcción estática: el objeto existe durante toda la ejecución.
 * Linkage interno: el nombre hx711 solo puede usarse desde scale.cpp.
 */
static HX711 hx711;


bool scale_init(void)
{
    /* Asocia el objeto de Bogde con los dos pines configurados. */
    hx711.begin(
        LOADCELL_DOUT_PIN,
        LOADCELL_SCK_PIN
    );

    /* ! convierte un resultado falso de disponibilidad en la rama de error. */
    if (!hx711.wait_ready_timeout(2000))
    {
        return false;
    }

    /* Configura cuentas por gramo calculadas para el montaje actual. */
    hx711.set_scale(CALIBRATION_FACTOR);

    /* La interfaz comunica a app que el servicio quedó disponible. */
    return true;
}


void scale_tare(void)
{
    /* Bogde promedia TARE_SAMPLES y guarda el resultado como offset. */
    hx711.tare(TARE_SAMPLES);
}


bool scale_read_weight(float *weight_grams)
{
    /* El módulo nunca debe desreferenciar un puntero nulo. */
    if (weight_grams == nullptr)
    {
        return false;
    }

    /*
     * Do not block waiting for a conversion.
     */
    if (!hx711.is_ready())
    {
        return false;
    }

    /*
     * * desreferencia el puntero: la asignación modifica el float original
     * creado por app.cpp, no una copia local del puntero.
     */
    *weight_grams =
        hx711.get_units(WEIGHT_SAMPLES);

    /* Solo true garantiza que se escribió un valor nuevo. */
    return true;
}


long scale_get_offset(void)
{
    /* Reexpone un dato de diagnóstico sin revelar el objeto HX711. */
    return hx711.get_offset();
}


float scale_get_calibration_factor(void)
{
    /* En v0.2 el factor sigue siendo una constante de compilación. */
    return CALIBRATION_FACTOR;
}
