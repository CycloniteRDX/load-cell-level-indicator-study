# Lección 14 — Abstracción de consola

## Referencia histórica

Esta lección estudia la evolución real comprendida entre:

```text
v0.12-direct-avr-eeprom
```

y:

```text
v0.13-console-abstraction
```

La referencia anterior exacta es:

```text
e4ce7eb17233a26fe4c3b36bc4346b468bec35a8
```

La primera modificación de la etapa es:

```text
96f03c02239f1bf0a8cc9dc77c0ef073960df363
```

La referencia final exacta es:

```text
289216bb9b75e221647be9f1294ad4e5d9d32527
```

El tag anotado `v0.13-console-abstraction` tiene como objeto:

```text
3af1a2c2f2f4f9d27ff577649bf795d959e6998c
```

y apunta al commit final indicado arriba.

La etapa se construye en seis commits:

| Orden | Commit | Papel en la etapa |
| ---: | --- | --- |
| 1 | `96f03c0` | Define la estrategia de abstracción de consola |
| 2 | `8867990` | Añade la HAL serie y el backend Arduino |
| 3 | `1790ba1` | Añade texto, enteros y floats a `console` |
| 4 | `5db1bc4` | Añade el fake y 43 tests nativos |
| 5 | `0c28564` | Migra toda la entrada/salida de la aplicación |
| 6 | `289216b` | Registra build, memoria y validación física |

La etapa crea dos fronteras distintas:

```mermaid
flowchart TD
    A["app.cpp: significado"] --> B["console.c: texto y números"]
    B --> C["hal_serial.h: bytes"]
    C --> D["hal_serial_arduino.cpp"]
    D --> E["Arduino HardwareSerial"]
```

No se debe confundir la consola con la UART. La consola decide qué bytes
forman `"1500.00\r\n"`; el backend decide cómo entregar cada byte al
periférico físico.

## Archivos de la lección

- `README.md`: historia, arquitectura, memoria, C y pruebas.
- `annotated-source/`: firmware, configuración y siete suites de `v0.13`.
- `exercises.md`: 104 ejercicios graduados.
- `solutions.md`: 104 soluciones razonadas.

La fuente anotada contiene 59 archivos de código o configuración. Conserva
las directivas, declaraciones, sentencias y valores efectivos del tag. Los
comentarios educativos pertenecen únicamente al repositorio de estudio.

---

## 1. Objetivos de aprendizaje

Al terminar esta lección deberíamos poder explicar:

1. Por qué ocultar `Serial` requiere más de una capa.
2. Qué diferencia existe entre transporte serie, consola y comandos.
3. Por qué la HAL trabaja con bytes individuales.
4. Qué contrato ofrece cada función de `hal_serial.h`.
5. Por qué una lectura fallida no modifica la salida del llamador.
6. Cómo traduce el backend provisional la HAL a HardwareSerial.
7. Por qué `Serial.write()` no equivale a `Serial.print()`.
8. Cómo cooperan `console.c` y un backend C++.
9. Cómo se leen y descartan caracteres sin bloqueo.
10. Por qué el descarte debe detenerse si falla una lectura.
11. Cómo se imprimen cadenas C terminadas en nulo.
12. Por qué una línea termina en CRLF y no solo en LF.
13. Por qué un literal ordinario puede consumir SRAM en AVR.
14. Qué hacen `PSTR`, `PGM_P` y `pgm_read_byte()`.
15. Cómo adaptan los macros el mismo código a AVR y Native.
16. Cómo se convierte un `uint32_t` a decimal sin `sprintf()`.
17. Por qué el buffer de diez dígitos se recorre al revés.
18. Cómo se representa correctamente `INT32_MIN`.
19. Qué alcance deliberado tiene el formateador de `float`.
20. Cómo trata NaN, infinito, rango y cero negativo.
21. Cómo se calcula el redondeo para una precisión dada.
22. Cómo se extraen los dígitos de la parte fraccionaria.
23. Qué limitaciones impone la representación binaria de `float`.
24. Qué responsabilidades permanecen en `app.cpp`.
25. Cómo conserva la aplicación los comandos `t/c/q/s/x`.
26. Por qué se descartan los caracteres pendientes después del primero.
27. Cómo selecciona PlatformIO el ejecutable `native_console`.
28. Cómo sustituye el fake al backend Arduino mediante el enlazado.
29. Qué observan sus buffers, contadores y fallos inyectables.
30. Qué verifican los 43 tests de consola.
31. Qué no pueden verificar esos tests en un PC.
32. Qué demostró la validación física en el Nano.
33. Por qué SRAM bajó aunque se añadió un módulo.
34. Qué defecto documental quedó en `project-seed.md`.
35. Qué dependencias de Arduino permanecen activas.
36. Por qué `v0.14` podrá sustituir un único backend.

---

## 2. Punto de partida: `Serial` mezclaba tres niveles

En `v0.12`, `app.cpp` llamaba directamente a:

```text
Serial.begin()
Serial.available()
Serial.read()
Serial.print()
Serial.println()
F()
```

Estas llamadas resolvían tres problemas diferentes:

| Nivel | Pregunta |
| --- | --- |
| Aplicación | ¿Qué significa `c`? ¿Qué mensaje debe mostrarse? |
| Formato | ¿Cómo se convierte un `float` en caracteres? |
| Transporte | ¿Cómo se envía o recibe un byte físicamente? |

Mientras los tres niveles dependían de `Serial`, reemplazar HardwareSerial
obligaría a editar toda la aplicación. La estrategia de `v0.13` separa primero
las responsabilidades y deja el cambio de registros USART para el hito
siguiente.

---

## 3. La arquitectura final de `v0.13`

La ruta de salida de un peso es:

```text
app.cpp
    decide "Weight: " y dos decimales
console.c
    produce W e i g h t : ... \r \n
hal_serial.h
    transporta cada uint8_t
hal_serial_arduino.cpp
    llama a Serial.write(byte)
HardwareSerial
    usa USART0
```

La ruta de entrada realiza el recorrido contrario hasta que `app.cpp`
interpreta un carácter como comando.

La aplicación ya no conoce `Serial`; sin embargo, el backend activo todavía
lo conoce. Esto es desacoplamiento de la aplicación, no eliminación completa
de Arduino.

---

## 4. Tres conceptos que no son sinónimos

### Transporte serie

Mueve bytes. La HAL no entiende texto, líneas ni números.

### Consola

Convierte datos en secuencias de bytes legibles y ofrece entrada de
caracteres. No sabe qué representa `t` o `c`.

### Procesador de comandos

Vive en `app.cpp`. Asocia caracteres con tara, calibración, guardado o
borrado.

Si la consola interpretase `c`, pasaría a depender del dominio de la báscula.
Si la HAL formatease floats, dejaría de ser una frontera pequeña y reutilizable.

---

## 5. La HAL serie está orientada a bytes

El contrato público es:

```c
void hal_serial_init(uint32_t baud_rate);
bool hal_serial_rx_available(void);
bool hal_serial_read_byte(uint8_t *received_byte);
void hal_serial_write_byte(uint8_t transmitted_byte);
```

La unidad mínima es `uint8_t`, no `char`, porque el transporte acepta todos
los valores de 0 a 255 y no presupone que sean texto.

Esta interfaz es deliberadamente pequeña. No incluye:

- buffers públicos;
- líneas;
- terminadores;
- timeout;
- errores de transmisión;
- formato decimal;
- nombres del proyecto.

Una HAL pequeña reduce el trabajo que debe repetir cada backend.

---

## 6. Inicialización y disponibilidad no bloqueante

`hal_serial_init()` recibe un `uint32_t` con los baudios solicitados. La HAL no
decide el reloj, el divisor ni el error de baud rate; eso corresponde al
backend.

`hal_serial_rx_available()` contesta si puede leerse al menos un byte sin
bloquear. No entrega el byte y no promete que una lectura posterior sea
infalible: el estado puede cambiar o un doble de prueba puede inyectar un
fallo.

Separar consulta y lectura permite conservar la semántica que ya utilizaba la
aplicación con `Serial.available()`.

---

## 7. Publicación transaccional de una lectura

El parámetro:

```c
uint8_t *received_byte
```

es un parámetro de salida. La función devuelve `true` cuando ha escrito un
byte válido y `false` cuando no ha podido hacerlo.

El contrato añade una garantía importante:

```text
fallo -> la variable del llamador permanece intacta
```

Por eso el backend valida primero y solo ejecuta:

```c
*received_byte = (uint8_t)received_value;
```

al final del camino correcto. `console_read_char()` repite el patrón: recibe
en una variable temporal `uint8_t` y publica el `char` solo tras el éxito.

---

## 8. El backend Arduino es un adaptador provisional

`hal_serial_arduino.cpp` traduce las cuatro operaciones:

| HAL propia | HardwareSerial |
| --- | --- |
| `hal_serial_init(rate)` | `Serial.begin(rate)` |
| `hal_serial_rx_available()` | `Serial.available() > 0` |
| `hal_serial_read_byte(&b)` | `Serial.read()` |
| `hal_serial_write_byte(b)` | `Serial.write(b)` |

`Serial.read()` devuelve `int`, no `uint8_t`, porque utiliza `-1` como
sentinela cuando no hay dato. El backend comprueba disponibilidad y conserva
además la validación de `received_value < 0` como defensa.

El cast de `uint32_t` a `unsigned long` adapta el tipo de la HAL a la firma de
Arduino. En el AVR de este proyecto ambos representan 32 bits, pero el código
expresa la traducción de forma explícita.

---

## 9. `Serial.write()` y `Serial.print()` no hacen lo mismo

Si el valor numérico de un byte es 65:

```text
Serial.write(65) -> transmite un byte 0x41 -> 'A'
Serial.print(65) -> transmite dos bytes     -> '6' '5'
```

La HAL necesita la primera semántica. El formato ya se ha realizado en
`console.c`; el backend debe transportar el resultado sin reinterpretarlo.

Ignorar explícitamente el retorno mediante:

```c
(void)Serial.write(transmitted_byte);
```

documenta que esta versión de la HAL no expone cuántos bytes aceptó el
backend.

---

## 10. Interoperabilidad entre C y C++

`console.c` se compila como C. `hal_serial_arduino.cpp` se compila como C++.
La cabecera rodea sus declaraciones con:

```c
#ifdef __cplusplus
extern "C" {
#endif
```

El backend define también las funciones como `extern "C"`. Así no hay *name
mangling* C++ y el enlazador ve los mismos símbolos que solicita `console.c`.

Los tipos del contrato pertenecen a cabeceras compatibles con C:
`stdbool.h` y `stdint.h`. La HAL no expone `HardwareSerial`, referencias,
clases ni `String`.

---

## 11. Entrada de consola: un carácter cada vez

`console_read_char()` realiza cuatro pasos:

1. Rechaza `NULL`.
2. Crea un `uint8_t` temporal.
3. Solicita un byte a la HAL.
4. Publica el resultado como `char` si hubo éxito.

La conversión es adecuada para los comandos ASCII empleados por el proyecto.
La consola no valida si el carácter pertenece a `t/c/q/s/x`; esa decisión se
mantiene en la aplicación.

---

## 12. Descartar entrada sin crear un bucle infinito

La aplicación conserva su comportamiento histórico: procesa el primer byte
pendiente y descarta todos los demás que ya estaban esperando.

```c
while (hal_serial_rx_available())
{
    if (!hal_serial_read_byte(&discarded_byte))
    {
        break;
    }
}
```

El `break` es necesario. Un backend defectuoso podría responder siempre
“disponible” y fallar siempre al leer; sin esa salida, la consola no devolvería
el control.

Este protocolo tiene una consecuencia deliberada:

```text
RX contiene "tc" al entrar -> se procesa t y se descarta c
```

También elimina `\r` y `\n` enviados junto a un comando desde un terminal.
No es un parser de líneas ni una cola de múltiples órdenes.

---

## 13. Un carácter es la única salida primitiva

La función privada:

```c
static void console_write_character(char character)
```

convierte a `uint8_t` y llama a la HAL. `static` le da linkage interno: otros
archivos no pueden usarla ni aparece como parte de la API.

Todas las salidas terminan aquí:

```text
cadena RAM
cadena Flash
salto de línea
entero
float
    -> carácter
    -> byte HAL
```

Esta única salida facilita probar el resultado byte a byte.

---

## 14. Cadenas C y el terminador nulo

`console_print()` recibe:

```c
const char *text
```

El puntero avanza hasta encontrar `\0`:

```c
while (*text != '\0')
{
    console_write_character(*text);
    ++text;
}
```

`const` prohíbe modificar los caracteres mediante ese puntero. No indica la
memoria física donde reside el texto; esa diferencia se vuelve importante en
AVR.

Un puntero nulo no imprime nada. Una cadena vacía apunta directamente a
`'\0'`, por lo que ejecuta cero escrituras.

---

## 15. CRLF y composición de operaciones

`console_newline()` transmite exactamente:

```text
0x0D  carriage return  \r
0x0A  line feed        \n
```

`console_println(text)` equivale a:

```c
console_print(text);
console_newline();
```

Incluso `console_println(NULL)` produce una línea vacía, porque la impresión
no emite caracteres pero el salto de línea sí. Esta semántica reproduce el
formato visible que el firmware tenía con `Serial.println()`.

---

## 16. El problema de los literales en un AVR

El ATmega328P sigue una arquitectura Harvard: memoria de programa y memoria
de datos utilizan espacios distintos. Un acceso C ordinario mediante
`*pointer` lee el espacio de datos.

Cuando un literal se trata como una cadena ordinaria, la toolchain puede
reservar SRAM para que el código lo lea como datos. En este proyecto hay muchos
mensajes largos; una versión anterior ya había demostrado que copiar todos a
SRAM podía superar los 2048 bytes disponibles.

Arduino resolvía esto mediante `F("texto")`. Al eliminar `F()` de `app.cpp`,
el proyecto necesita conservar la misma propiedad con herramientas AVR
independientes de Arduino.

---

## 17. `PSTR`, `PGM_P` y `pgm_read_byte()`

Bajo `__AVR__`, `console.h` define:

```c
typedef PGM_P console_progmem_string_t;

#define CONSOLE_PROGMEM(text_literal) \
    PSTR(text_literal)
```

- `PSTR()` coloca el literal en memoria de programa.
- `PGM_P` expresa el tipo de puntero usado por AVR libc para ese texto.
- `pgm_read_byte(text)` lee un byte desde Flash con la secuencia adecuada.

La función avanza hasta leer el terminador nulo desde memoria de programa. No
debe sustituirse `pgm_read_byte(text)` por `*text`: aunque los tipos de puntero
se parezcan, el espacio físico leído no sería el correcto en este dispositivo.

---

## 18. Una interfaz que también compila en Native

En un build para PC no existe la separación Flash/SRAM del AVR ni la cabecera
`avr/pgmspace.h`. La rama alternativa define:

```c
typedef const char *console_progmem_string_t;

#define CONSOLE_PROGMEM(text_literal) \
    (text_literal)
```

`console_print_progmem()` delega entonces en `console_print()`. Los mismos
tests pueden escribir:

```c
CONSOLE_PRINTLN("Complete");
```

sin simular instrucciones AVR.

Los tests nativos verifican la semántica visible del macro, no la ubicación
real del literal en Flash. Esa propiedad requiere build AVR e inspección o
validación en el microcontrolador.

---

## 19. Macros para literales constantes

La aplicación usa:

```c
CONSOLE_PRINT("Weight: ");
CONSOLE_PRINTLN("Taring...");
```

Cada macro combina el literal con la función adecuada para la plataforma. No
es una función variádica ni un sustituto general de `printf()`.

Un texto decidido en tiempo de ejecución, como el nombre del nivel devuelto
por `level_indicator_get_state_name()`, sigue usando:

```c
console_println(runtime_pointer);
```

La elección entre RAM y Flash depende del origen del texto, no de si se desea
añadir una nueva línea.

---

## 20. Conversión decimal de un `uint32_t`

Un entero de 32 bits sin signo contiene como máximo diez dígitos decimales:

```text
4294967295
```

El formateador reserva:

```c
char digits[10];
```

en la pila. Divide repetidamente por diez y obtiene el resto con:

```c
quotient = value / 10U;
remainder = value - quotient * 10U;
```

Cada resto aparece desde el dígito menos significativo al más significativo.
Por eso se guarda primero y se transmite recorriendo el array hacia atrás.

---

## 21. El caso cero y el bucle `do ... while`

Si el algoritmo usase únicamente:

```c
while (value > 0U)
```

el valor cero no produciría ningún dígito. El `do ... while` garantiza una
primera iteración:

```text
0 / 10 -> cociente 0, resto 0 -> carácter '0'
```

Después, `digit_count` se decrementa antes de indexar. Nunca se accede a una
posición negativa y el máximo de diez dígitos cabe exactamente en el buffer.

---

## 22. Enteros con signo e `INT32_MIN`

Para un valor negativo se imprime `'-'` y después su magnitud sin signo. La
expresión ingenua:

```c
-value
```

no sirve para `INT32_MIN`, porque `2147483648` no cabe en `int32_t`.

El código usa:

```c
(uint32_t)(-(value + 1)) + 1U
```

Para `-2147483648`:

1. `value + 1` produce `-2147483647`, representable.
2. La negación produce `2147483647`, representable.
3. Se convierte a `uint32_t`.
4. Se suma uno y se obtiene `2147483648U`.

Así se cubre el intervalo completo sin comportamiento indefinido por overflow
con signo.

---

## 23. Alcance del formateador de `float`

`console_print_float()` no pretende implementar `printf`. Su contrato es:

- notación fija;
- entre cero y seis decimales;
- ceros finales obligatorios;
- redondeo al decimal pedido;
- NaN e infinito definidos;
- marcador para magnitudes no convertibles;
- sin memoria dinámica;
- sin formato científico ni configuración regional.

El proyecto necesita dos decimales para pesos y seis para el factor de
calibración. Limitar el problema mantiene controlados código, Flash y tests.

---

## 24. Orden de clasificación de valores especiales

El formateador comprueba en este orden:

1. `isnan(value)` -> `nan`.
2. `isinf(value)` -> `inf` o `-inf`.
3. Rango soportado -> `ovf` si se excede.
4. Precisión -> se limita a seis.
5. Signo, redondeo y dígitos ordinarios.

NaN no debe compararse como un número ordinario. Infinito merece una salida
distinta de una magnitud finita demasiado grande. El límite finito:

```c
4294967040.0F
```

es el mayor valor `float` por debajo de $2^{32}$ que puede convertirse con
seguridad al entero sin signo usado por el algoritmo.

---

## 25. Cero negativo y signo

IEEE-754 distingue `+0.0F` de `-0.0F`, pero ambas comparaciones:

```c
value < 0.0F
```

son falsas para cero negativo. El diseño decide imprimir ambos como:

```text
0.00
```

Esto evita mostrar `-0.00 g` por residuos de cálculo alrededor de cero. No es
una pérdida accidental: el test `test_print_float_does_not_print_negative_zero`
fija esa política.

---

## 26. Redondeo antes de separar las partes

Para $d$ decimales se construye:

$$
r = 0.5 \times 10^{-d}
$$

mediante un bucle y se suma al valor positivo antes del cast:

```c
value += rounding;
integer_part = (uint32_t)value;
```

Ejemplo con tres decimales:

```text
1.9996 + 0.0005 = 2.0001
parte entera       2
fracción           0.0001
salida             2.000
```

Aplicar el redondeo antes de separar permite que el acarreo alcance la parte
entera.

---

## 27. Extracción de decimales

Después de restar la parte entera, cada iteración ejecuta:

```text
fracción *= 10
dígito = truncar(fracción)
emitir '0' + dígito
fracción -= dígito
```

El guard `digit > 9U` evita emitir un byte no decimal si una imprecisión de
punto flotante deja momentáneamente un valor ligeramente superior.

Los ceros finales aparecen de forma natural porque el bucle ejecuta
exactamente `decimal_places` iteraciones, aunque la fracción ya sea cero.

---

## 28. Lo que el formateador no promete

Los `float` no almacenan decimales exactos; almacenan una aproximación binaria.
Por eso algunos valores situados aparentemente en una mitad decimal pueden
redondearse de forma distinta a la intuición escrita.

El módulo tampoco ofrece:

- más de seis decimales;
- `double` de mayor precisión;
- exponente;
- ancho o relleno configurable;
- separador decimal local;
- timeout de transmisión;
- garantía de salida atómica frente a otros productores.

Estas ausencias son límites del contrato, no tests olvidados.

---

## 29. Migración de `app.cpp`

El commit `0c28564` reemplaza cada responsabilidad directa:

| Antes | Después |
| --- | --- |
| `Serial.begin(115200)` | `console_init(CONSOLE_BAUD_RATE)` |
| `Serial.available()` | `console_input_available()` |
| `Serial.read()` | `console_read_char()` |
| bucle de limpieza | `console_discard_input()` |
| `Serial.print(literal)` | `CONSOLE_PRINT(literal)` |
| `Serial.println(literal)` | `CONSOLE_PRINTLN(literal)` |
| `Serial.print(float, n)` | `console_print_float(float, n)` |
| `Serial.println(int32)` | `console_print_int32()` + CRLF |
| `F("...")` | literal gestionado por el macro propio |

`process_serial_commands()` se renombra a
`process_console_commands()`. El nombre expresa una dependencia más general,
pero el `switch` y la máquina de estados mantienen su lógica.

---

## 30. Comandos y comportamiento preservado

La interfaz sigue aceptando:

| Comando | Acción |
| --- | --- |
| `t` o `T` | Tara |
| `c` o `C` | Iniciar o confirmar calibración |
| `q` o `Q` | Cancelar calibración |
| `s` o `S` | Guardar el factor activo |
| `x` o `X` | Borrar la calibración persistente |

La aplicación continúa rechazando acciones incompatibles durante la
calibración. La consola solo entrega el carácter; no contiene este `switch` ni
conoce el estado de calibración.

La palabra “Serial” permanece en algunos mensajes destinados al usuario. Eso
describe el canal físico visible; no constituye una llamada a la API Arduino.

---

## 31. Configuración y arranque

El baud rate pasa a `config.h`:

```c
static const uint32_t CONSOLE_BAUD_RATE =
    115200UL;
```

`app_init()` inicializa primero la base de tiempo y después la consola. El
backend Arduino ejecuta `Serial.begin()` cuando recibe la llamada.

La constante posee linkage interno por ser `static` en una cabecera. Cada
unidad que la incluyese tendría su propia definición, aunque en esta versión
solo la consume `app.cpp`. No es un registro mutable ni una variable global
compartida.

---

## 32. El entorno `native_console`

PlatformIO añade:

```ini
[env:native_console]
platform = native
test_framework = unity
test_filter = test_console
test_build_src = yes

build_src_filter =
    -<*>
    +<console.c>
```

El ejecutable contiene:

```text
src/console.c
test/test_console/fake_hal_serial.c
test/test_console/test_main.cpp
Unity
```

No contiene `app.cpp`, `hal_serial_arduino.cpp`, HardwareSerial ni registros
AVR. Las cuatro funciones de la HAL que necesita `console.c` son satisfechas
por el fake durante el enlazado.

---

## 33. El fake serie como simulador controlable

El fake mantiene dos buffers estáticos de 1024 bytes:

- RX: datos que el test carga y la consola consume.
- TX: datos que la consola escribe y el test observa.

TX reserva un byte adicional para `\0`, de modo que puede compararse como
cadena sin confundir el terminador con bytes transmitidos.

También registra:

- número de inicializaciones;
- último baud rate;
- consultas de disponibilidad;
- lecturas;
- escrituras;
- bytes pendientes;
- overflow de salida;
- fallo forzado de la siguiente lectura.

Es fake porque posee comportamiento; es spy porque registra llamadas; y puede
actuar como stub al devolver el fallo configurado.

---

## 34. Estado estático y aislamiento entre tests

Los buffers, índices, flags y contadores tienen duración estática: existen
durante todo el ejecutable. Unity llama a:

```c
setUp()
```

antes de cada caso, y `fake_hal_serial_reset()` restaura todo el estado
observable.

Sin ese reinicio, un test podría heredar bytes o contadores del anterior. El
resultado dependería del orden de ejecución y dejaría de ser una prueba
aislada.

`assert_output_is()` comprueba tres propiedades juntas: no hubo overflow, el
texto coincide y el número de bytes almacenados coincide con el número de
llamadas de escritura.

---

## 35. Los 43 tests de consola

La suite cubre:

| Grupo | Casos principales |
| --- | --- |
| Inicio | baudios y número de llamadas |
| Entrada | vacío, disponibilidad, `NULL`, orden, descarte y fallo |
| Texto | nulo, vacío, RAM, Flash, macros, concatenación y CRLF |
| Enteros | 0, positivos, negativos, `INT32_MAX`, `INT32_MIN` |
| Floats | precisión, signo, ceros, redondeo, acarreo, NaN, inf y rango |

El total nativo queda:

```text
button                         10
HX711                          18
level_indicator                14
operation_indicator            14
scale                          32
calibration_storage            40
console                        43
-------------------------------
total                         171
```

Todos quedaron registrados con cero fallos.

---

## 36. Qué prueban y qué no prueban

Los tests de consola demuestran que, para las respuestas controladas de la
HAL, `console.c` produce y consume los bytes esperados. No demuestran:

- que `Serial.begin()` configure el hardware;
- que el baud rate real sea correcto;
- que `Serial.read()` y `Serial.write()` funcionen en el Nano;
- que `PSTR()` coloque efectivamente cada literal donde se espera;
- que `pgm_read_byte()` lea Flash física;
- que toda la aplicación haya sido migrada sin omitir un mensaje;
- que el terminal muestre el resultado correctamente.

El build AVR comprueba compilación y enlazado de la rama `__AVR__`. La prueba
física añade periférico, reloj, USB-serie, memoria real y aplicación completa.

---

## 37. Validación física registrada

El commit final documenta en el Arduino Nano:

- arranque y mensajes completos;
- caracteres sin corrupción;
- CRLF y líneas vacías correctos;
- factores con seis decimales;
- pesos con dos decimales;
- nombres de nivel y textos largos;
- comandos en mayúsculas y minúsculas;
- flujo completo de calibración;
- persistencia tras reinicio;
- HX711, botones, LEDs, Timer1 y EEPROM AVR sin regresiones.

Esta validación cubre la cadena productiva que el fake sustituye:

```text
console -> backend Arduino -> HardwareSerial -> USART0 -> USB-serie
```

---

## 38. Uso de memoria y defecto documental

Los valores registrados son:

| Hito | SRAM | Flash |
| --- | ---: | ---: |
| `v0.12` | 748 bytes | 12.630 bytes |
| `v0.13` | 312 bytes | 12.564 bytes |

La SRAM baja 436 bytes y la Flash baja 66 bytes, aunque se añadió un módulo de
formato propio. El resultado confirma que los literales permanecen en Flash y
que la nueva cadena enlazada fue más pequeña para este firmware concreto.

No debe atribuirse cada byte a una única línea sin estudiar el mapa del
enlazador. La tabla describe el resultado medido del build completo.

`docs/console_abstraction-notes.md` contiene los valores reales, pero el bloque
añadido a `docs/project-seed.md` dejó literalmente:

```text
RAM:   <RAM_BYTES> bytes
Flash: <FLASH_BYTES> bytes
```

La lección conserva ambos hechos: la medida técnica y el defecto documental
del tag.

---

## 39. Historia commit a commit

### `96f03c0` — Diseñar responsabilidades

Define HAL byte a byte, consola, literales Flash, formatos, input, tests,
migración y criterio de terminado antes de cambiar código productivo.

### `8867990` — Crear la frontera física

Añade `hal_serial.h` y `hal_serial_arduino.cpp`. Todavía no migra la
aplicación: la nueva frontera puede construirse de abajo arriba.

### `1790ba1` — Implementar la consola

Añade `console.h` y `console.c`: input, CRLF, cadenas RAM/Flash, `int32_t` y
floats con hasta seis decimales.

### `5db1bc4` — Fijar el contrato con tests

Añade `native_console`, el fake y 43 casos. La lógica independiente queda
probada antes de reemplazar todas las llamadas de `app.cpp`.

### `0c28564` — Migrar la aplicación

Elimina el uso directo de `Serial` y `F()` de `app.cpp`, añade el baud rate a
`config.h` y conserva mensajes, precisiones y comandos.

### `289216b` — Registrar evidencia

Documenta 171 tests, build Nano, comportamiento físico y uso de memoria.

---

## 40. Mapa de la fuente anotada

La lectura recomendada es:

1. `hal_serial.h`: contrato mínimo de transporte.
2. `hal_serial_arduino.cpp`: traducción provisional a Arduino.
3. `console.h`: tipos, API y macros AVR/Native.
4. `console.c`: input, texto y números.
5. `fake_hal_serial.h/.c`: control y observación del doble.
6. `test_console/test_main.cpp`: los 43 comportamientos fijados.
7. `platformio.ini`: selección del ejecutable nativo.
8. `config.h`: baud rate propio del proyecto.
9. `app.cpp`: migración del dominio a la consola.

Los demás archivos conservan el contexto enlazable completo de `v0.13` y las
seis suites anteriores.

---

## 41. Errores frecuentes y diagnóstico

### “La HAL debería imprimir strings”

Eso fusionaría transporte y formato. El futuro backend AVR tendría que
reimplementar decisiones que no pertenecen a USART0.

### “`char` y `uint8_t` siempre son intercambiables”

Ambos ocupan un byte en este objetivo, pero `char` puede ser signed o unsigned
y representa intención textual; `uint8_t` expresa un byte sin signo.

### “Los tests Native prueban Flash AVR”

Compilan la rama alternativa de `console.h`. La rama AVR necesita otro nivel
de evidencia.

### “Si `available()` fue true, `read()` no puede fallar”

El contrato defensivo permite el fallo y el descarte debe terminar sin
bloquearse.

### “El buffer de diez caracteres necesita once”

El buffer interno de dígitos no es una cadena C: no necesita `\0`. El fake TX
sí reserva un byte adicional porque expone una vista terminada en nulo.

### Diagnóstico por capas

| Síntoma | Primera frontera a inspeccionar |
| --- | --- |
| Dígitos incorrectos en Native | `console.c` y su test |
| Native correcto, Nano corrupto | backend, baud rate, reloj o enlace físico |
| Solo falla texto constante en Nano | ruta `PSTR`/`pgm_read_byte` |
| Comando correcto no ejecuta acción | `process_console_commands()` |
| Segundo comando desaparece | semántica deliberada de descarte |
| Bloqueo al descartar | coherencia available/read del backend |

---

## 42. Qué sigue dependiendo de Arduino

La aplicación ya no llama a HardwareSerial, pero `v0.13` conserva:

```text
hal_serial_arduino.cpp -> Serial
app.cpp                -> delay()
main.cpp               -> setup() y loop()
framework = arduino    -> startup y runtime
```

Los backends Arduino de GPIO, tiempo y almacenamiento permanecen en el árbol
como alternativas, aunque el entorno Nano los excluye.

Por tanto, `v0.13` no es todavía bare-metal. Ha eliminado una dependencia de
las capas superiores y ha concentrado la restante en un archivo sustituible.

---

## 43. Relación con la siguiente lección

La siguiente etapa es:

```text
v0.14-direct-avr-uart
```

Reemplazará:

```text
hal_serial_arduino.cpp
```

por:

```text
hal_serial_avr.c
```

`app.cpp`, `console.c` y `hal_serial.h` no deberían cambiar. Esa ausencia de
cambios será la prueba arquitectónica equivalente a la observada al sustituir
la EEPROM Arduino por registros AVR.

---

## 44. Comprobación final

Deberíamos poder justificar las siguientes afirmaciones:

- La aplicación decide mensajes y comandos.
- La consola decide caracteres, CRLF y formato numérico.
- La HAL serie transporta bytes.
- El backend Arduino adapta cuatro operaciones a HardwareSerial.
- Una lectura fallida preserva la variable del llamador.
- `Serial.write()` transporta un byte; `Serial.print()` lo formatea.
- `extern "C"` une la consola C con el backend C++.
- El descarte termina si la disponibilidad y la lectura no son coherentes.
- `PSTR` y `pgm_read_byte()` conservan literales en Flash AVR.
- Native usa cadenas ordinarias y no demuestra la ubicación física en Flash.
- El buffer decimal de diez posiciones no es una cadena y no necesita `\0`.
- La fórmula de magnitud evita negar directamente `INT32_MIN`.
- El float se limita a seis decimales y a un rango convertible a `uint32_t`.
- El redondeo previo permite acarreo a la parte entera.
- El fake sustituye por enlazado al backend productivo.
- Los 43 tests elevan la regresión total a 171.
- La validación física confirma la cadena serie real.
- `v0.13` usa 312 bytes de SRAM y 12.564 bytes de Flash.
- `project-seed.md` conserva placeholders aunque el dato real está registrado.
- Arduino sigue proporcionando Serial, `delay()`, startup, `setup()` y `loop()`.

## Fuentes primarias

- [Memoria de programa en AVR libc](https://avrdudes.github.io/avr-libc/avr-libc-user-manual/group__avr__pgmspace.html)
- [Datasheet oficial del ATmega328P](https://ww1.microchip.com/downloads/en/DeviceDoc/Atmel-7810-Automotive-Microcontrollers-ATmega328P_Datasheet.pdf)
- [Referencia oficial de Serial de Arduino](https://docs.arduino.cc/language-reference/en/functions/communication/serial/)

## Parte práctica

- [Ejercicios](exercises.md)
- [Soluciones](solutions.md)
