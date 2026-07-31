/*
 * IMPLEMENTACIÓN DEL MÓDULO DE APLICACIÓN
 *
 * app.cpp contiene la política y la coordinación del producto. Decide cuándo
 * consultar entradas, cuándo hacer tara, cuándo pedir una medida y cuándo
 * actualizar salidas. Delega los algoritmos especializados en otros módulos.
 *
 * Referencia: v0.2-structured-bogde. Solo se han añadido comentarios de estudio.
 */

/* Serial, millis(), delay() y tipos/constantes del framework. */
#include <Arduino.h>

/*
 * La implementación incluye su propia interfaz para que el compilador pueda
 * detectar discrepancias entre lo declarado en app.h y lo definido aquí.
 */
#include "app.h"
/* Tipo button_t y operaciones de antirrebote. */
#include "button.h"
/* Pines, periodos y factor de configuración. */
#include "config.h"
/* Operaciones públicas del indicador. */
#include "level_indicator.h"
/* Operaciones públicas de la báscula. */
#include "scale.h"


/*
 * Estado privado de la unidad de traducción app.cpp.
 *
 * static a nivel de archivo da linkage interno: otros .cpp no pueden nombrar
 * directamente estas variables. Todas tienen duración durante toda la
 * ejecución, por lo que conservan el valor entre llamadas a app_update().
 */
static float latest_weight_grams = 0.0F;
static bool measurement_available = false;

/* Instancia que almacena configuración y estado de debounce del botón de tara. */
static button_t tare_button;

/* Marca temporal de la última impresión periódica. */
static unsigned long last_print_ms = 0;


/*
 * Función auxiliar privada. Consume todos los caracteres que ya estén en el
 * buffer de recepción. Su nombre no se declara en app.h porque ningún otro
 * módulo debe depender de este detalle de la consola.
 */
static void clear_serial_input(void)
{
    /* available() indica cuántos bytes pueden leerse sin esperar. */
    while (Serial.available() > 0)
    {
        /* El valor devuelto se descarta deliberadamente. */
        Serial.read();
    }
}


/*
 * Coordina una tara completa. La aplicación imprime mensajes e invalida la
 * medida; el cálculo del offset se delega en scale.
 */
static void perform_tare(void)
{
    Serial.println();
    Serial.println("Taring...");
    Serial.println(
        "Leave only the empty platform or container."
    );

    /* La aplicación no conoce hx711.tare() ni el número de muestras. */
    scale_tare();

    Serial.print("New tare offset: ");
    Serial.println(scale_get_offset());

    /*
     * The previous measurement is no longer valid
     * because the tare offset has changed.
     */
    /* No debe mostrarse como válida una masa calculada con el offset anterior. */
    measurement_available = false;
    /* UNKNOWN se representa con todos los LED apagados hasta la nueva medida. */
    level_indicator_reset();

    Serial.println("Tare completed.");
    Serial.println();
}


/*
 * Interpreta como máximo el primer comando pendiente y descarta el resto del
 * contenido actual. Esta es una política de aplicación, no de la báscula.
 */
static void process_serial_commands(void)
{
    /* Retorno temprano: no hay trabajo si el buffer está vacío. */
    if (Serial.available() == 0)
    {
        return;
    }

    /* char almacena el byte que se interpretará como comando. */
    const char command = Serial.read();

    /* Evita que un final de línea quede como un segundo comando. */
    clear_serial_input();

    /* Dos etiquetas consecutivas comparten el mismo cuerpo: t y T hacen tara. */
    switch (command)
    {
        case 't':
        case 'T':
            perform_tare();
            break;

        default:
            Serial.println("Unknown command.");
            Serial.println(
                "Available command: t = tare"
            );
            break;
    }
}


/*
 * Intenta adquirir una medida sin esperar deliberadamente a que el HX711 esté
 * listo. Solo actualiza el estado compartido de app cuando scale comunica éxito.
 */
static void update_weight_measurement(void)
{
    /* Variable automática local; existe durante esta llamada. */
    float weight_grams = 0.0F;

    /*
     * & obtiene su dirección. scale_read_weight puede escribir en la variable
     * original mediante un float*. El operador ! niega el bool devuelto.
     */
    if (!scale_read_weight(&weight_grams))
    {
        return;
    }

    /* A partir de aquí el contrato garantiza que weight_grams contiene dato. */
    latest_weight_grams = weight_grams;
    measurement_available = true;

    /* La aplicación entrega masa; no decide directamente el estado ni el LED. */
    level_indicator_update(latest_weight_grams);
}


/*
 * Tarea periódica cooperativa. No usa delay(): comprueba el tiempo transcurrido
 * y retorna si aún no ha llegado el siguiente instante de impresión.
 */
static void print_weight_periodically(void)
{
    /* Capturar millis una vez mantiene una referencia coherente en la función. */
    const unsigned long now = millis();

    /* La resta sin signo continúa funcionando al desbordar el contador. */
    if ((now - last_print_ms) < PRINT_PERIOD_MS)
    {
        return;
    }

    /* Programa el siguiente periodo tomando como referencia esta ejecución. */
    last_print_ms = now;

    if (!measurement_available)
    {
        Serial.println(
            "Waiting for weight measurement..."
        );
        return;
    }

    Serial.print("Weight: ");
    Serial.print(latest_weight_grams, 2);
    Serial.print(" g | Level: ");
    Serial.println(
        level_indicator_get_state_name()
    );
}


/*
 * Punto de entrada público de inicialización. main.cpp lo llama una sola vez
 * desde setup(). El orden de las llamadas forma parte del comportamiento.
 */
void app_init(void)
{
    /* Configura la UART a la misma velocidad que monitor_speed. */
    Serial.begin(115200);

    /*
     * Se pasa la dirección de tare_button para que button_init rellene la
     * instancia original. Pin y debounce siguen siendo configuración externa.
     */
    button_init(
        &tare_button,
        TARE_BUTTON_PIN,
        BUTTON_DEBOUNCE_MS
    );

    /* Configura pines LED y deja el indicador en UNKNOWN. */
    level_indicator_init();

    Serial.println();
    Serial.println(
        "=== Load cell level indicator ==="
    );

    /* scale_init oculta begin(), timeout y set_scale() de Bogde. */
    if (!scale_init())
    {
        Serial.println("ERROR: HX711 not found.");

        /* Política de v0.2: detener indefinidamente la aplicación si falla. */
        while (true)
        {
            delay(1000);
        }
    }

    Serial.print("Calibration factor: ");
    Serial.print(
        scale_get_calibration_factor(),
        6
    );
    Serial.println(" counts/g");

    Serial.println();
    Serial.println(
        "Automatic tare will start in 3 seconds."
    );
    Serial.println(
        "Leave the scale unloaded or "
        "with the empty container."
    );

    /* Espera bloqueante histórica para permitir vaciar la plataforma. */
    delay(3000);

    /* La tara inicial también usa el mismo coordinador que tara manual. */
    perform_tare();

    Serial.println("Controls:");
    Serial.println(
        "  Physical button on D4 = tare"
    );
    Serial.println(
        "  Serial command 't'    = tare"
    );

    Serial.println();
    Serial.println("Provisional levels:");
    Serial.println("  LOW:    below 500 g");
    Serial.println("  MEDIUM: 500 to 1000 g");
    Serial.println("  HIGH:   above 1000 g");
}


/*
 * Punto de entrada público de actualización. main.cpp lo llama desde loop().
 * Ninguna tarea interna contiene el bucle principal: coopera retornando pronto.
 */
void app_update(void)
{
    /* 1. Comandos de consola. */
    process_serial_commands();

    /* 2. Evento físico. El módulo button no sabe qué significa la pulsación. */
    if (button_was_pressed(&tare_button))
    {
        perform_tare();
    }

    /* 3. Adquisición si existe una conversión lista. */
    update_weight_measurement();
    /* 4. Salida periódica con la última medida válida. */
    print_weight_periodically();
}
