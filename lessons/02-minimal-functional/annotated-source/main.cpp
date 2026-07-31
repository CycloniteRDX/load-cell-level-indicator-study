/*
 * LECCIÓN 02 — FUENTE ANOTADA DE v0.1-minimal-functional
 *
 * Referencia de producción:
 *   commit ea5ddd67cf47033c487058e48832664c69e38762
 *
 * Los comentarios didácticos añadidos no forman parte del firmware histórico.
 * Las sentencias ejecutables, los identificadores y los valores conservan el
 * comportamiento de `src/main.cpp` en ese commit.
 *
 * Este archivo está pensado para leer y comparar. La autoridad histórica sigue
 * siendo el commit del repositorio de producción.
 */

/*
 * `#include` es una directiva del preprocesador.
 *
 * `Arduino.h` declara la API del core Arduino que utilizamos:
 *   - Serial
 *   - pinMode()
 *   - digitalRead()
 *   - digitalWrite()
 *   - millis()
 *   - HIGH, LOW, INPUT_PULLUP y OUTPUT
 *   - tipos como uint8_t
 */
#include <Arduino.h>

/*
 * `HX711.h` declara la clase HX711 de la biblioteca de Bogde.
 *
 * La cabecera hace visible la interfaz. La implementación de sus métodos se
 * compila desde la dependencia declarada en `platformio.ini` y se enlaza con
 * nuestro programa.
 */
#include <HX711.h>

/*
 * `static` en ámbito de archivo da linkage interno al nombre: otros archivos no
 * pueden referirse directamente a esta constante.
 *
 * `const` impide reasignarla después de inicializarla.
 *
 * `uint8_t` es un entero sin signo de 8 bits. Es suficiente para representar un
 * número de pin Arduino.
 *
 * Los números 2 y 3 son pines lógicos Arduino, no números de pata del
 * encapsulado físico del ATmega328P.
 */
static const uint8_t LOADCELL_DOUT_PIN = 2;
static const uint8_t LOADCELL_SCK_PIN = 3;

/*
 * El pulsador se conecta entre D4 y GND.
 *
 * Más abajo configuraremos el pin con `INPUT_PULLUP`:
 *   HIGH = liberado
 *   LOW  = presionado
 */
static const uint8_t TARE_BUTTON_PIN = 4;

/*
 * Los tres nombres expresan la función de cada salida.
 *
 * El código no obliga a utilizar un color concreto. La asociación habitual
 * podría ser rojo/amarillo/verde, pero el comportamiento depende del cableado
 * físico que realicemos.
 */
static const uint8_t LOW_LEVEL_LED_PIN = 5;
static const uint8_t MEDIUM_LEVEL_LED_PIN = 6;
static const uint8_t HIGH_LEVEL_LED_PIN = 7;

/*
 * Número de conversiones que la biblioteca promediará durante la tara.
 *
 * Más muestras suelen reducir parte del ruido aleatorio, pero hacen que la
 * operación tarde más y continúe siendo bloqueante.
 */
static const uint8_t TARE_SAMPLES = 20;

/*
 * Una lectura por actualización permite volver rápidamente al pulsador y a las
 * demás tareas. El coste es una medida potencialmente más ruidosa.
 */
static const uint8_t WEIGHT_SAMPLES = 1;

/*
 * `unsigned long` coincide con el tipo devuelto por `millis()` en Arduino AVR.
 *
 * Los nombres terminados en `_MS` documentan que la unidad es milisegundos.
 */
static const unsigned long BUTTON_DEBOUNCE_MS = 40;
static const unsigned long PRINT_PERIOD_MS = 500;

/*
 * Factor obtenido experimentalmente:
 *
 *   68384 cuentas netas / 1500 g = 45.58933... cuentas/g
 *
 * El sufijo `F` hace que el literal sea de tipo `float`.
 *
 * La biblioteca calcula:
 *
 *   gramos = (promedio - offset) / factor
 */
static const float CALIBRATION_FACTOR = 45.589332F;

/*
 * Umbrales provisionales.
 *
 * Sin histéresis:
 *   masa < 500 g            → LOW
 *   500 g <= masa < 1000 g → MEDIUM
 *   masa >= 1000 g         → HIGH
 */
static const float LOW_MEDIUM_THRESHOLD_GRAMS = 500.0F;
static const float MEDIUM_HIGH_THRESHOLD_GRAMS = 1000.0F;

/*
 * Evita cambios continuos de LED cerca de los umbrales.
 *
 * Al subir:
 *   LOW    → MEDIUM a 520 g
 *   MEDIUM → HIGH   a 1020 g
 *
 * Al bajar:
 *   HIGH   → MEDIUM a 980 g
 *   MEDIUM → LOW    a 480 g
 */
static const float LEVEL_HYSTERESIS_GRAMS = 20.0F;


/*
 * `enum` define un conjunto finito de valores nombrados.
 *
 * `typedef` crea el nombre de tipo `level_state_t`.
 *
 * `LEVEL_UNKNOWN` diferencia:
 *   - una medida válida que vale 0 g;
 *   - la ausencia de una medida válida.
 */
typedef enum
{
    LEVEL_UNKNOWN,
    LEVEL_LOW,
    LEVEL_MEDIUM,
    LEVEL_HIGH
} level_state_t;


/*
 * Definición de un objeto global de la clase HX711.
 *
 * Tiene duración estática: existe durante toda la ejecución.
 *
 * El objeto guardará internamente pines, ganancia, offset de tara y factor de
 * escala. Los pines se proporcionan más tarde mediante `begin()`.
 */
HX711 scale;

/*
 * Última masa calculada.
 *
 * `0.0F` por sí solo no indica si ya se ha medido. Por eso se acompaña de un
 * booleano de validez.
 */
static float latest_weight_grams = 0.0F;
static bool measurement_available = false;

/*
 * Estado del algoritmo de antirrebote.
 *
 * `last_raw_button_state`:
 *   última lectura instantánea observada.
 *
 * `stable_button_state`:
 *   último estado aceptado después de permanecer estable.
 *
 * Ambos empiezan en HIGH porque el pull-up mantiene alto un botón liberado.
 */
static bool last_raw_button_state = HIGH;
static bool stable_button_state = HIGH;

/*
 * Marcas temporales utilizadas por la resta:
 *
 *   tiempo_transcurrido = ahora - instante_anterior
 *
 * La aritmética sin signo permite atravesar correctamente el rollover de
 * `millis()` para intervalos cortos como 40 y 500 ms.
 */
static unsigned long last_button_change_ms = 0;
static unsigned long last_print_ms = 0;

/*
 * Estado recordado por la máquina de histéresis.
 *
 * Su valor persiste entre llamadas a `update_level_indicator()`.
 */
static level_state_t current_level = LEVEL_UNKNOWN;


/*
 * Elimina todos los bytes recibidos que queden en el buffer.
 *
 * `Serial.read()` devuelve un byte, pero aquí no guardamos el resultado porque
 * la intención es descartarlo.
 *
 * Esto también elimina `\r` y `\n` que puede enviar el monitor serie.
 */
static void clear_serial_input(void)
{
    while (Serial.available() > 0)
    {
        Serial.read();
    }
}


/*
 * Aplica un estado lógico a los tres LED.
 *
 * Primero apaga todos. Después enciende como máximo uno. Así el resultado no
 * depende de cuál estaba activo en la llamada anterior.
 */
static void set_level_leds(level_state_t level)
{
    /*
     * Primero apagamos todos los LED.
     */
    digitalWrite(LOW_LEVEL_LED_PIN, LOW);
    digitalWrite(MEDIUM_LEVEL_LED_PIN, LOW);
    digitalWrite(HIGH_LEVEL_LED_PIN, LOW);

    /*
     * Después encendemos solamente el correspondiente.
     *
     * `switch` compara `level` con cada etiqueta `case`.
     * `break` termina el caso para que no continúe dentro del siguiente.
     */
    switch (level)
    {
        case LEVEL_LOW:
            digitalWrite(LOW_LEVEL_LED_PIN, HIGH);
            break;

        case LEVEL_MEDIUM:
            digitalWrite(MEDIUM_LEVEL_LED_PIN, HIGH);
            break;

        case LEVEL_HIGH:
            digitalWrite(HIGH_LEVEL_LED_PIN, HIGH);
            break;

        case LEVEL_UNKNOWN:
        default:
            /*
             * Si todavía no existe una medida válida,
             * permanecen todos apagados.
             *
             * `default` también ofrece una salida segura si el valor recibido
             * no coincide con un enumerador esperado.
             */
            break;
    }
}


/*
 * Máquina de estados del nivel.
 *
 * Entrada:
 *   `weight_grams`, la última masa válida.
 *
 * Estado conservado:
 *   `current_level`.
 *
 * Salida:
 *   `current_level` actualizado y los LED correspondientes.
 */
static void update_level_indicator(float weight_grams)
{
    /*
     * En la primera medida todavía no existe un estado anterior.
     * Elegimos directamente el nivel correspondiente.
     */
    if (current_level == LEVEL_UNKNOWN)
    {
        /*
         * Las condiciones se evalúan en orden.
         *
         * Si pesa exactamente 500 g, la primera comparación es falsa y entra
         * en MEDIUM.
         *
         * Si pesa exactamente 1000 g, las dos comparaciones son falsas y entra
         * en HIGH.
         */
        if (weight_grams < LOW_MEDIUM_THRESHOLD_GRAMS)
        {
            current_level = LEVEL_LOW;
        }
        else if (weight_grams < MEDIUM_HIGH_THRESHOLD_GRAMS)
        {
            current_level = LEVEL_MEDIUM;
        }
        else
        {
            current_level = LEVEL_HIGH;
        }

        set_level_leds(current_level);

        /*
         * La clasificación inicial ya ha terminado. El retorno evita ejecutar
         * también las transiciones con histéresis en la misma llamada.
         */
        return;
    }

    /*
     * Después de la primera medida, la decisión depende del estado anterior.
     */
    switch (current_level)
    {
        case LEVEL_LOW:

            /*
             * Permitimos saltar directamente a HIGH si el peso
             * aumenta mucho entre dos medidas.
             *
             * Esta condición se comprueba antes que el salto a MEDIUM.
             */
            if (weight_grams >=
                (MEDIUM_HIGH_THRESHOLD_GRAMS +
                 LEVEL_HYSTERESIS_GRAMS))
            {
                current_level = LEVEL_HIGH;
            }
            else if (weight_grams >=
                     (LOW_MEDIUM_THRESHOLD_GRAMS +
                      LEVEL_HYSTERESIS_GRAMS))
            {
                current_level = LEVEL_MEDIUM;
            }

            /*
             * Si no se cumple ninguna condición, la variable conserva LOW.
             */
            break;

        case LEVEL_MEDIUM:

            /*
             * Para bajar no basta con cruzar 500 g: hay que llegar a 480 g o
             * menos.
             */
            if (weight_grams <=
                (LOW_MEDIUM_THRESHOLD_GRAMS -
                 LEVEL_HYSTERESIS_GRAMS))
            {
                current_level = LEVEL_LOW;
            }
            /*
             * Para subir hay que alcanzar 1020 g.
             */
            else if (weight_grams >=
                     (MEDIUM_HIGH_THRESHOLD_GRAMS +
                      LEVEL_HYSTERESIS_GRAMS))
            {
                current_level = LEVEL_HIGH;
            }

            break;

        case LEVEL_HIGH:

            /*
             * También permitimos un salto directo a LOW si
             * retiramos prácticamente toda la carga.
             */
            if (weight_grams <=
                (LOW_MEDIUM_THRESHOLD_GRAMS -
                 LEVEL_HYSTERESIS_GRAMS))
            {
                current_level = LEVEL_LOW;
            }
            /*
             * Si no llegamos al salto directo, bajamos a MEDIUM cuando la masa
             * alcanza 980 g o menos.
             */
            else if (weight_grams <=
                     (MEDIUM_HIGH_THRESHOLD_GRAMS -
                      LEVEL_HYSTERESIS_GRAMS))
            {
                current_level = LEVEL_MEDIUM;
            }

            break;

        case LEVEL_UNKNOWN:
        default:
            /*
             * Este caso no debería alcanzarse después del `if` inicial con un
             * valor válido. Mantenerlo ofrece una recuperación defensiva.
             */
            current_level = LEVEL_UNKNOWN;
            break;
    }

    /*
     * La salida física se actualiza una vez calculado el estado siguiente.
     */
    set_level_leds(current_level);
}


/*
 * Establece el cero operativo de la báscula.
 *
 * La operación es bloqueante porque `scale.tare(20)` obtiene y promedia veinte
 * conversiones antes de devolver el control.
 */
static void perform_tare(void)
{
    Serial.println();
    Serial.println("Taring...");
    Serial.println("Leave only the empty platform or container.");

    /*
     * En la biblioteca de Bogde:
     *
     *   OFFSET = read_average(TARE_SAMPLES)
     */
    scale.tare(TARE_SAMPLES);

    Serial.print("New tare offset: ");
    Serial.println(scale.get_offset());

    /*
     * La medida anterior deja de ser válida porque el offset
     * ha cambiado.
     *
     * También reiniciamos el nivel. No debemos mantener un LED calculado con el
     * cero anterior.
     */
    measurement_available = false;
    current_level = LEVEL_UNKNOWN;

    /*
     * UNKNOWN apaga los tres LED.
     */
    set_level_leds(LEVEL_UNKNOWN);

    Serial.println("Tare completed.");
    Serial.println();
}


/*
 * Procesa un comando serie si existe.
 *
 * Esta tarea utiliza un retorno temprano: si no hay datos, termina
 * inmediatamente para que `loop()` pueda continuar con las otras tareas.
 */
static void process_serial_commands(void)
{
    if (Serial.available() == 0)
    {
        return;
    }

    /*
     * `char` almacena el código de un carácter.
     */
    const char command = Serial.read();

    /*
     * Descarta el resto de la línea, incluidos CR y LF.
     */
    clear_serial_input();

    switch (command)
    {
        /*
         * Dos etiquetas comparten el mismo cuerpo: se acepta minúscula y
         * mayúscula.
         */
        case 't':
        case 'T':
            perform_tare();
            break;

        default:
            Serial.println("Unknown command.");
            Serial.println("Available command: t = tare");
            break;
    }
}


/*
 * Actualiza el antirrebote y devuelve un evento.
 *
 * Retorno:
 *   true  → acaba de aceptarse una transición HIGH → LOW;
 *   false → no apareció una pulsación nueva.
 *
 * No devuelve true continuamente mientras el botón siga presionado.
 */
static bool tare_button_pressed(void)
{
    /*
     * Copiamos el tiempo actual una sola vez para utilizar una referencia
     * consistente durante esta ejecución de la función.
     */
    const unsigned long now = millis();

    /*
     * La lectura instantánea puede contener rebotes.
     */
    const bool raw_button_state =
        digitalRead(TARE_BUTTON_PIN);

    /*
     * Cuando cambia la lectura instantánea, reiniciamos
     * el periodo de debounce.
     */
    if (raw_button_state != last_raw_button_state)
    {
        last_raw_button_state = raw_button_state;
        last_button_change_ms = now;
    }

    /*
     * Solo aceptamos el nuevo estado si permanece estable.
     *
     * La resta de enteros sin signo sigue funcionando cuando `millis()` pasa
     * del máximo a cero, siempre que midamos un intervalo corto.
     */
    if ((now - last_button_change_ms) >=
        BUTTON_DEBOUNCE_MS)
    {
        /*
         * Si ya era el estado estable conocido, no existe una transición nueva.
         */
        if (raw_button_state != stable_button_state)
        {
            stable_button_state = raw_button_state;

            /*
             * Con INPUT_PULLUP:
             *
             * HIGH = liberado
             * LOW  = pulsado
             */
            if (stable_button_state == LOW)
            {
                /*
                 * El evento solo se produce al aceptar la transición a LOW.
                 */
                return true;
            }
        }
    }

    return false;
}


/*
 * Consume una conversión si está disponible.
 *
 * `is_ready()` solo consulta DOUT. Si está alto, la función retorna sin esperar.
 */
static void update_weight_measurement(void)
{
    if (!scale.is_ready())
    {
        return;
    }

    /*
     * Cadena conceptual de Bogde:
     *
     * get_units(1)
     * → get_value(1)
     * → read_average(1)
     * → read()
     * → (lectura - OFFSET) / SCALE
     *
     * Como `SCALE` está expresado en cuentas/g, el resultado está en gramos.
     */
    latest_weight_grams =
        scale.get_units(WEIGHT_SAMPLES);

    measurement_available = true;

    /*
     * El nivel solo se actualiza al recibir una medida nueva.
     */
    update_level_indicator(latest_weight_grams);
}


/*
 * Traduce un estado a texto para diagnóstico.
 *
 * El tipo de retorno `const char *` es un puntero a caracteres que no deben
 * modificarse.
 *
 * Las cadenas literales tienen duración estática, por lo que siguen existiendo
 * después de que la función retorne.
 */
static const char *level_to_string(level_state_t level)
{
    switch (level)
    {
        case LEVEL_LOW:
            return "LOW";

        case LEVEL_MEDIUM:
            return "MEDIUM";

        case LEVEL_HIGH:
            return "HIGH";

        case LEVEL_UNKNOWN:
        default:
            return "UNKNOWN";
    }
}


/*
 * Limita la frecuencia de impresión sin detener el bucle mediante `delay()`.
 *
 * Medir e imprimir son dos responsabilidades temporales diferentes.
 */
static void print_weight_periodically(void)
{
    const unsigned long now = millis();

    /*
     * Si todavía no han pasado 500 ms, la tarea termina.
     */
    if ((now - last_print_ms) < PRINT_PERIOD_MS)
    {
        return;
    }

    /*
     * Guardamos el instante de esta actualización.
     *
     * Este planificador no intenta recuperar impresiones perdidas si alguna
     * tarea bloqueó durante más de un periodo.
     */
    last_print_ms = now;

    /*
     * Un valor inicial de 0 g no demostraría que ya existe una conversión.
     */
    if (!measurement_available)
    {
        Serial.println("Waiting for weight measurement...");
        return;
    }

    /*
     * `Serial.print(..., 2)` muestra dos decimales, pero no aumenta la precisión
     * real del `float` ni del sistema de medida.
     */
    Serial.print("Weight: ");
    Serial.print(latest_weight_grams, 2);
    Serial.print(" g | Level: ");
    Serial.println(level_to_string(current_level));
}


/*
 * Arduino llama una vez a `setup()` después de su inicialización.
 */
void setup(void)
{
    /*
     * Configura la comunicación serie a 115200 bit/s.
     */
    Serial.begin(115200);

    /*
     * Activa el pull-up interno. El pulsador se cablea entre D4 y GND.
     */
    pinMode(TARE_BUTTON_PIN, INPUT_PULLUP);

    /*
     * Configura como salidas los pines de los LED.
     */
    pinMode(LOW_LEVEL_LED_PIN, OUTPUT);
    pinMode(MEDIUM_LEVEL_LED_PIN, OUTPUT);
    pinMode(HIGH_LEVEL_LED_PIN, OUTPUT);

    /*
     * Estado seguro al arrancar.
     *
     * Antes de la primera medida no afirmamos ningún nivel.
     */
    set_level_leds(LEVEL_UNKNOWN);

    /*
     * Inicializa el objeto de la biblioteca.
     *
     * El valor predeterminado de ganancia es 128: canal A.
     */
    scale.begin(
        LOADCELL_DOUT_PIN,
        LOADCELL_SCK_PIN
    );

    Serial.println();
    Serial.println("=== Load cell level indicator ===");

    /*
     * Espera como máximo 2000 ms a que DOUT indique una conversión disponible.
     *
     * `!` niega el booleano: entramos si NO se volvió disponible.
     */
    if (!scale.wait_ready_timeout(2000))
    {
        Serial.println("ERROR: HX711 not found.");

        /*
         * Fallo detenido: sin HX711 no se puede producir una medida fiable.
         *
         * `true` es siempre verdadero, así que el bucle no termina.
         */
        while (true)
        {
            /*
             * La espera evita ejecutar un bucle vacío a máxima velocidad.
             * El firmware no intenta recuperarse si el módulo aparece después.
             */
            delay(1000);
        }
    }

    /*
     * Guarda 45.589332 en el miembro SCALE del objeto.
     */
    scale.set_scale(CALIBRATION_FACTOR);

    Serial.print("Calibration factor: ");
    Serial.print(CALIBRATION_FACTOR, 6);
    Serial.println(" counts/g");

    Serial.println();
    Serial.println(
        "Automatic tare will start in 3 seconds."
    );
    Serial.println(
        "Leave the scale unloaded or with the empty container."
    );

    /*
     * Solución provisional: el firmware confía en que el usuario prepare el
     * estado de cero antes de que termine la espera.
     */
    delay(3000);

    /*
     * Bloquea mientras promedia veinte conversiones y guarda el offset.
     */
    perform_tare();

    Serial.println("Controls:");
    Serial.println("  Physical button on D4 = tare");
    Serial.println("  Serial command 't'    = tare");

    Serial.println();
    Serial.println("Provisional levels:");
    Serial.println("  LOW:    below 500 g");
    Serial.println("  MEDIUM: 500 to 1000 g");
    Serial.println("  HIGH:   above 1000 g");
}


/*
 * El `main()` del core Arduino llama repetidamente a `loop()`.
 *
 * No contiene `delay()` durante el funcionamiento normal. Las tareas pequeñas
 * cooperan devolviendo pronto cuando no tienen trabajo.
 */
void loop(void)
{
    /*
     * Atiende el monitor serie.
     */
    process_serial_commands();

    /*
     * Actualiza el antirrebote. Solo ejecuta la tara cuando aparece un evento
     * estable de pulsación.
     */
    if (tare_button_pressed())
    {
        perform_tare();
    }

    /*
     * Consume una conversión si DOUT está bajo.
     */
    update_weight_measurement();

    /*
     * Imprime cuando hayan transcurrido aproximadamente 500 ms.
     */
    print_weight_periodically();
}
