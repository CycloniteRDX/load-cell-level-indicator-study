/*
 * Copia didáctica de:
 *
 *   Repositorio: load-cell-level-indicator
 *   Commit:      e509f9357ce82c4e1951f55f754d13bdd4eb753f
 *   Archivo:     src/main.cpp
 *
 * Los comentarios se han añadido en el repositorio de estudio.
 * Las sentencias ejecutables conservan el comportamiento del archivo original.
 */

/*
 * `#include` es una directiva del preprocesador.
 *
 * Hace visibles en esta unidad de traducción las declaraciones, tipos y macros
 * de la API Arduino que necesita el programa. Los signos `< >` indican que la
 * cabecera se busca en las rutas configuradas por la toolchain y PlatformIO.
 *
 * Gracias a esta cabecera podemos utilizar nombres como:
 *
 *   pinMode
 *   digitalWrite
 *   delay
 *   Serial
 *   LED_BUILTIN
 *   OUTPUT
 *   HIGH
 *   LOW
 *
 * La directiva no termina en `;` porque no es una sentencia C++.
 */
#include <Arduino.h>

/*
 * Definición de la función de inicialización utilizada por el framework.
 *
 * Primer `void`:
 *   la función no devuelve un valor.
 *
 * `setup`:
 *   nombre que el `main()` del core Arduino espera llamar una vez.
 *
 * `(void)`:
 *   la función no recibe parámetros.
 *
 * `{`:
 *   comienza el cuerpo de la función.
 */
void setup(void)
{
    /*
     * Configura el pin asociado al LED integrado como salida.
     *
     * En el Nano clásico:
     *
     *   LED_BUILTIN
     *   → pin digital D13
     *   → PB5 del ATmega328P
     *
     * `OUTPUT` indica que el pin conducirá un nivel lógico de salida.
     * Arduino termina modificando el bit de dirección correspondiente en DDRB.
     *
     * La coma separa los dos argumentos y `;` termina la sentencia.
     */
    pinMode(LED_BUILTIN, OUTPUT);

    /*
     * Configura el objeto serie principal a 115200 baudios.
     *
     * `Serial` es un objeto proporcionado por el core Arduino.
     * `.` accede a uno de sus miembros.
     * `begin` configura el periférico USART.
     * `115200` es un literal entero que se pasa como argumento.
     *
     * El monitor debe utilizar la misma velocidad para interpretar los bits.
     */
    Serial.begin(115200);

    /*
     * Solicita transmitir una cadena y un final de línea.
     *
     * `"Program started"` es un literal de cadena. Internamente termina con
     * un carácter nulo `'\0'`, que permite localizar su final pero no se
     * muestra. `println()` añade el final de línea transmitido.
     *
     * Como esta sentencia está en `setup()`, se ejecuta una vez por arranque.
     */
    Serial.println("Program started");
}

/*
 * Definición de la función repetitiva utilizada por Arduino.
 *
 * El nombre `loop` no crea por sí mismo un bucle. El `main()` del core Arduino
 * llama a esta función dentro de su propio bucle infinito.
 */
void loop(void)
{
    /*
     * Solicita un nivel lógico alto en el pin del LED.
     *
     * Con PB5 configurado como salida, el core termina poniendo a uno el bit
     * correspondiente de PORTB. En el circuito del Nano esto enciende el LED
     * integrado.
     */
    digitalWrite(LED_BUILTIN, HIGH);

    /*
     * Anuncia el estado solicitado.
     *
     * El mensaje no mide la luz del LED. Seguiría imprimiéndose aunque el LED
     * físico estuviese averiado.
     */
    Serial.println("LED on");

    /*
     * Bloquea el avance de esta función durante aproximadamente 500 ms.
     *
     * 500 ms = 0,5 s.
     *
     * Las interrupciones continúan activas: Timer 0 mantiene la base temporal
     * y la USART puede seguir transmitiendo. La CPU no entra necesariamente en
     * un modo de sueño; el flujo principal espera.
     */
    delay(500);

    /*
     * Solicita un nivel lógico bajo en el mismo pin.
     *
     * Con PB5 como salida, el core limpia el bit correspondiente de PORTB y el
     * LED integrado se apaga.
     */
    digitalWrite(LED_BUILTIN, LOW);

    /*
     * Anuncia la fase apagada.
     */
    Serial.println("LED off");

    /*
     * Mantiene la fase apagada durante aproximadamente otros 500 ms.
     *
     * Al terminar esta llamada se alcanza `}`, `loop()` retorna al `main()` del
     * core y este vuelve a llamarla.
     *
     * Periodo ideal:
     *
     *   500 ms encendido + 500 ms apagado = 1000 ms = 1 s
     *
     * Frecuencia ideal:
     *
     *   1 / 1 s = 1 Hz
     */
    delay(500);
}
