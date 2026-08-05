# Soluciones — Lección 14

Las respuestas explican el razonamiento esperado. En los ejercicios de diseño
pueden existir otras soluciones correctas si respetan el contrato y separan
las capas.

---

## 1. Historia y alcance

### Solución 1.1

El punto de partida es `v0.12-direct-avr-eeprom`; la primera modificación es
`96f03c0`; el final es `v0.13-console-abstraction`, cuyo commit es `289216b`.

### Solución 1.2

1. `96f03c0`: estrategia.
2. `8867990`: HAL serie y backend Arduino.
3. `1790ba1`: consola y formateadores.
4. `5db1bc4`: fake y tests.
5. `0c28564`: migración de la aplicación.
6. `289216b`: evidencia final.

La secuencia diseña, crea la frontera, implementa lógica, la prueba, migra el
consumidor y valida el sistema completo.

### Solución 1.3

Deja de llamar directamente a `Serial.begin()`, `Serial.available()`,
`Serial.read()`, `Serial.print()`, `Serial.println()` y al macro Arduino `F()`.

### Solución 1.4

Debían conservarse mensajes, líneas CRLF, espacios, precisiones de dos y seis
decimales, comandos `t/c/q/s/x` en ambos casos, flujo de calibración,
persistencia y funcionamiento de sensores, botones e indicadores.

### Solución 1.5

Separa dos cambios de riesgo distinto. Primero se verifica el contrato y el
formato manteniendo HardwareSerial conocido. Después puede reemplazarse solo
el backend físico. Si ambos se hicieran juntos, un fallo de caracteres podría
proceder del formateador, del parser, del divisor USART o del cableado.

### Solución 1.6

Se añaden 43 tests. Los 128 anteriores permanecen, por lo que el total es
171, todos registrados sin fallos.

### Solución 1.7

`docs/project-seed.md` dejó `<RAM_BYTES>` y `<FLASH_BYTES>` en lugar de los
valores reales. `docs/console_abstraction-notes.md` sí registra 312 bytes de
SRAM y 12.564 de Flash.

### Solución 1.8

El siguiente hito es `v0.14-direct-avr-uart`. Sustituye
`hal_serial_arduino.cpp` por `hal_serial_avr.c` sin cambiar la interfaz ni las
capas superiores.

---

## 2. Capas y responsabilidades

### Solución 2.1

El transporte mueve bytes. La consola convierte caracteres, cadenas y números
en bytes y ofrece entrada textual. El procesador de comandos asigna significado
de dominio a los caracteres recibidos.

### Solución 2.2

La aplicación decide que un peso necesita dos decimales; la consola ejecuta el
formato solicitado. La política pertenece al dominio y el mecanismo a
`console.c`.

### Solución 2.3

La configuración física del baud rate pertenece al backend. La aplicación
solicita 115200 mediante la consola y la HAL; el backend calcula o delega cómo
obtenerlo.

### Solución 2.4

`app.cpp` decide que `x` significa borrar la calibración persistente. Ni la
consola ni la HAL conocen EEPROM.

### Solución 2.5

La HAL pasaría a depender de representación numérica, precisión, redondeo y
posiblemente biblioteca matemática. Cada backend tendría que repetir formato
o aceptar decisiones que nada tienen que ver con el periférico serie.

### Solución 2.6

La consola debe poder inicializarse con el valor solicitado por cualquier
aplicación. Fijar 115200 dentro del módulo acoplaría una utilidad reutilizable
a la configuración concreta de este firmware.

### Solución 2.7

Una ruta válida es:

```text
app decide etiqueta y 2 decimales
-> console_print/console_print_float
-> console_write_character
-> hal_serial_write_byte
-> hal_serial_arduino.cpp
-> Serial.write
-> HardwareSerial
-> USART0
```

### Solución 2.8

- CRLF: consola.
- Comando `t`: aplicación.
- Registro UDR0: backend AVR futuro.
- Redondeo: consola.
- Disponibilidad RX: HAL como contrato, backend como mecanismo.
- Mensaje de error de calibración: aplicación.

---

## 3. Contrato de `hal_serial`

### Solución 3.1

`hal_serial_init()`, `hal_serial_rx_available()`, `hal_serial_read_byte()` y
`hal_serial_write_byte()`.

### Solución 3.2

`uint8_t` representa inequívocamente un valor de 0 a 255 transportado. `char`
expresa intención textual y su signo depende de la implementación. La consola
traduce entre ambas intenciones.

### Solución 3.3

Debe devolver inmediatamente una respuesta de estado; no espera a que llegue
un byte. `false` permite a la superloop continuar con otras tareas.

### Solución 3.4

Consulta y lectura son operaciones separadas. El estado puede cambiar entre
ambas; además, el contrato admite un backend defensivo o un fake que falle. El
llamador debe tratar el booleano de la lectura como autoridad final.

### Solución 3.5

La documentación enumera puntero nulo y ausencia de byte disponible. Un backend
puede añadir causas internas, pero debe devolver `false` y preservar la salida.

### Solución 3.6

La función no escribe mediante el puntero hasta disponer de un valor válido.
Así el llamador puede inicializar una variable, intentar la operación y saber
que un `false` no la convirtió en dato parcial o centinela.

### Solución 3.7

No devuelve número de bytes, timeout, buffer lleno ni error físico. Su retorno
es `void`; el backend puede bloquear hasta aceptar el byte.

### Solución 3.8

Ejemplos: inicializar reenvía el baud rate; vacío produce disponibilidad falsa;
puntero nulo falla sin consumir; lectura correcta entrega un byte y lo consume;
escritura entrega exactamente el valor solicitado. Son casos de contrato y no
dependen de UCSR0A o UDR0.

---

## 4. Backend Arduino e interoperabilidad

### Solución 4.1

Init usa `Serial.begin()`, disponibilidad usa `Serial.available() > 0`, lectura
usa `Serial.read()` y escritura usa `Serial.write()`.

### Solución 4.2

La firma de HardwareSerial espera `unsigned long`. El cast hace explícita la
adaptación desde `uint32_t`. En el AVR objetivo ambos tienen 32 bits.

### Solución 4.3

Necesita representar 256 valores de byte y además `-1` como ausencia de dato.
Un `uint8_t` no puede expresar ese centinela adicional.

### Solución 4.4

Mantiene el wrapper defensivo frente a incoherencia o cambio de estado. La
comprobación de disponibilidad evita la lectura normalmente inútil; el valor
negativo sigue siendo la confirmación definitiva de que no se obtuvo byte.

### Solución 4.5

`Serial.write(65)` transmite `0x41`, que en ASCII es `A`. `Serial.print(65)`
transmite `0x36 0x35`, los caracteres `6` y `5`.

### Solución 4.6

Indica deliberadamente que se ignora el retorno de `Serial.write()`. Evita que
parezca un olvido y documenta que la HAL no publica ese dato.

### Solución 4.7

C++ decora normalmente los nombres con información de tipos. C solicita un
símbolo sin esa decoración. `extern "C"` fija linkage C para que definición y
referencia nombren el mismo símbolo.

### Solución 4.8

Impedirían compilarla como C: clases, referencias C++, sobrecarga, templates,
`namespace`, `bool` sin `stdbool.h`, `nullptr` o tipos Arduino públicos. La
cabecera actual usa tipos C estándar y protege `extern "C"` con
`#ifdef __cplusplus`.

---

## 5. Entrada y descarte

### Solución 5.1

Valida el puntero, crea un byte temporal, solicita la lectura y publica el
carácter solo si la HAL devuelve éxito.

### Solución 5.2

La HAL trabaja con bytes sin signo. El temporal evita modificar la variable de
salida antes del éxito y concentra la conversión a `char` en el último paso.

### Solución 5.3

Un fallo podría sobrescribir la variable del llamador con cero o un dato no
válido. Se rompería la garantía transaccional y el llamador no podría distinguir
estado anterior de resultado parcial.

### Solución 5.4

Mientras la HAL informe que hay datos, intenta leer uno y lo ignora. Repite
hasta vaciar el buffer o hasta que una lectura falle.

### Solución 5.5

Si `available()` siguiese devolviendo true y `read()` false, repetir sin `break`
crearía un bucle infinito. La salida prioriza devolver el control ante una
incoherencia del backend.

### Solución 5.6

Lee `t`, descarta `\r` y `\n`, y ejecuta una tara si el estado lo permite. Los
terminadores no llegan al `switch`.

### Solución 5.7

Procesa `c` y descarta `s`. No ejecuta guardado después de la confirmación.

### Solución 5.8

El protocolo actual acepta una orden de un carácter por lote disponible y
descarta el resto. Un parser de líneas acumularía hasta un delimitador. Una
cola conservaría varias órdenes para procesarlas sucesivamente. Las últimas
dos opciones requieren estado, capacidad y política de overflow adicionales.

---

## 6. Texto RAM y finales de línea

### Solución 6.1

Es una secuencia de `char` cuyo final se marca con un byte cero `\0`. El
puntero no transporta la longitud; la función recorre hasta el terminador.

### Solución 6.2

`NULL` no apunta a una cadena y no debe desreferenciarse. `""` sí es una cadena
válida cuyo primer carácter ya es `\0`.

### Solución 6.3

Impide modificar caracteres a través del puntero. No garantiza que los bytes
estén en SRAM, Flash, ROM externa o una región concreta; el tipo C ordinario no
codifica por sí solo ese espacio físico.

### Solución 6.4

`0x0D 0x0A`, equivalentes a `\r\n`.

### Solución 6.5

Produce únicamente CRLF. `console_print(NULL)` no escribe, pero
`console_newline()` sí.

### Solución 6.6

Los bytes son `A\r\nB`, es decir, `41 0D 0A 42` en hexadecimal ASCII.

### Solución 6.7

Le da linkage interno. Solo `console.c` puede nombrarla y la API pública se
mantiene centrada en operaciones de mayor nivel.

### Solución 6.8

`console_print()` desreferencia el carácter, llama a
`console_write_character()`, este convierte a `uint8_t`, llama a
`hal_serial_write_byte()`, y la definición del fake lo añade a TX y actualiza
sus contadores.

---

## 7. Literales en Flash y macros

### Solución 7.1

El AVR separa el espacio de programa del espacio de datos. Una carga C normal
lee datos; para leer el literal conservado en Flash se necesita la operación
ofrecida por AVR libc.

### Solución 7.2

Evitaba copiar numerosos mensajes fijos a la SRAM de 2048 bytes. El proyecto
ya había llegado a superar esa capacidad antes de usar literales en Flash.

### Solución 7.3

`PSTR` ubica el literal en memoria de programa; `PGM_P` es el tipo de puntero
usado para ese contenido; `pgm_read_byte()` obtiene cada byte desde Flash.

### Solución 7.4

`*text` genera un acceso ordinario al espacio de datos. El puntero señala bytes
que deben leerse desde programa; la instrucción o builtin de `pgm_read_byte()`
selecciona la ruta correcta.

### Solución 7.5

Pasa a ser `const char *`. No se incluye `avr/pgmspace.h` y el literal se trata
como una cadena ordinaria del proceso host.

### Solución 7.6

En AVR equivale conceptualmente a
`console_println_progmem(PSTR("Saved"))`. En Native equivale a
`console_println_progmem("Saved")`, y esa función delega en la impresión RAM
antes de añadir CRLF.

### Solución 7.7

No verifican ubicación en una sección Flash, instrucción de lectura AVR ni
acceso físico Harvard. Ejecutan la rama de cadena ordinaria.

### Solución 7.8

Para un literal fijo se usa `CONSOLE_PRINTLN("...")`. Para el puntero devuelto
en ejecución por `level_indicator_get_state_name()` se usa
`console_println(pointer)`.

---

## 8. Formato de enteros

### Solución 8.1

El máximo es 4.294.967.295, que contiene diez dígitos. Ningún `uint32_t`
necesita once.

### Solución 8.2

```text
507 / 10 -> q=50, r=7
 50 / 10 -> q=5,  r=0
  5 / 10 -> q=0,  r=5
```

El buffer recibe `7,0,5` y se emite como `5,0,7`.

### Solución 8.3

La división por diez entrega primero unidades, después decenas y después
centenas. La escritura humana necesita el orden opuesto.

### Solución 8.4

No se pasa a una función de cadenas. `digit_count` conserva la longitud y cada
posición se envía individualmente. Un terminador sería innecesario.

### Solución 8.5

Garantiza al menos una extracción. Para valor cero obtiene resto cero y emite
`'0'`; un `while` previo no entraría.

### Solución 8.6

`UINT32_MAX` genera exactamente diez restos. `digit_count` comienza en cero y
se escribe hasta `digits[9]`. Después se emiten diez posiciones; nunca se
intenta `digits[10]`.

### Solución 8.7

El rango de `int32_t` termina en 2147483647. La magnitud de -2147483648 es
2147483648, que no puede representarse como entero con signo de 32 bits; la
negación desborda.

### Solución 8.8

```text
value                  -2147483648
value + 1              -2147483647
-(value + 1)            2147483647
(uint32_t)...           2147483647U
+ 1U                    2147483648U
```

Después se imprime el signo y esa magnitud.

---

## 9. Formato de `float`

### Solución 9.1

NaN produce `nan`; infinito positivo, `inf`; infinito negativo, `-inf`; una
magnitud finita fuera del intervalo soportado, `ovf`.

### Solución 9.2

NaN no cumple relaciones ordinarias de orden, ni siquiera igualdad consigo
mismo. `isnan()` lo clasifica explícitamente antes de aplicar comparaciones y
casts numéricos.

### Solución 9.3

Es el mayor `float` binario32 representable por debajo de $2^{32}$ en esa zona.
Permite convertir la parte entera a `uint32_t` sin alcanzar un valor fuera de
su rango.

### Solución 9.4

Se limita a seis y se imprimen seis decimales.

### Solución 9.5

```text
d=0 -> 0.5
d=2 -> 0.005
d=3 -> 0.0005
d=6 -> 0.0000005
```

Son valores conceptuales; cada uno se aproxima en binario32.

### Solución 9.6

Se suma aproximadamente 0.0005 y se obtiene 2.0001. El cast produce parte
entera 2. La fracción genera tres ceros: `2.000`.

### Solución 9.7

El bucle ejecuta exactamente el número solicitado de posiciones. Aunque la
fracción sea cero, multiplica, obtiene el dígito cero y lo transmite.

### Solución 9.8

Muchos decimales no poseen expansión binaria finita. El valor almacenado puede
quedar ligeramente por encima o debajo del decimal escrito; sumar el redondeo
y truncar opera sobre esa aproximación real.

---

## 10. Casos límite del `float`

### Solución 10.1

La condición de signo es `value < 0.0F`. IEEE-754 considera que -0.0 no es
menor que +0.0. La política deliberada es mostrar ambos sin menos.

### Solución 10.2

`-10.00`.

### Solución 10.3

El incremento es 0.5; 1.6 pasa a 2.1 y el cast produce `2`.

### Solución 10.4

`45.589332` según el caso fijado por la suite y el `float` usado.

### Solución 10.5

Protege frente a un residuo de punto flotante que, tras multiplicar, produzca
un entero mayor que nueve. Sin el límite, `'0' + digit` podría dejar de ser un
carácter decimal.

### Solución 10.6

Por ejemplo: ancho de campo, alineación, signo forzado, notación científica,
precisión arbitraria, selección de base, formato hexadecimal o locale.

### Solución 10.7

Reduce Flash, SRAM, superficie de fallo y cantidad de casos. El módulo puede
probar exhaustivamente las necesidades reales: pesos y factor de calibración.

### Solución 10.8

Ejemplos: valor justo dentro del límite, precisión 255, valor subnormal
positivo, valor negativo que redondea a entero, 9.999 con dos decimales y una
secuencia de dos floats sin separador. Cada test debe definir la política
esperada antes de considerarse válido.

---

## 11. Fake, enlazado y aislamiento

### Solución 11.1

`console.c`, `fake_hal_serial.c`, `test_main.cpp` y Unity. Los archivos de test
son añadidos por PlatformIO y `test_build_src=yes` permite incluir la fuente
productiva filtrada.

### Solución 11.2

El fake ya define los mismos cuatro símbolos. Enlazar ambos causaría
definiciones múltiples y además introduciría Arduino en el ejecutable host.

### Solución 11.3

RX contiene bytes preparados por el test y consumidos por la consola. TX
recoge bytes producidos por la consola para que el test los compare.

### Solución 11.4

Las primeras 1024 posiciones almacenan bytes transmitidos. La posición extra
guarda `\0` para ofrecer `fake_hal_serial_get_output_text()` sin reducir la
capacidad útil.

### Solución 11.5

Los buffers forman el comportamiento principal del fake. Los contadores son
spies. `fail_next_read` actúa como stub configurable que fuerza una respuesta.
El mismo doble reúne varios papeles.

### Solución 11.6

Podrían quedar texto transmitido, input sin consumir, baud rate, contadores o
flags de fallo. Un test pasaría o fallaría según cuáles se ejecutaron antes.

### Solución 11.7

Arrange: cargar `abc` y activar `fail_next_read`. Act: llamar a
`console_discard_input()`. Assert: una lectura, tres bytes todavía pendientes
y retorno normal sin bucle infinito.

### Solución 11.8

Llamar a `console_newline()` y exigir output exacto `"\r\n"`, longitud 2 y dos
llamadas de escritura. Una implementación que emitiese solo `\n` fallaría en
contenido y longitud.

---

## 12. Cobertura y validación

### Solución 12.1

Los grupos son inicialización; entrada y descarte; cadenas RAM/Flash, macros y
CRLF; enteros; y floats. El archivo ejecuta 43 casos individuales dentro de
esas categorías.

### Solución 12.2

```text
10 + 18 + 14 + 14 + 32 + 40 + 43 = 171
```

### Solución 12.3

Demuestra ausencia de regresiones detectables en botón, driver HX711,
indicadores, escala y almacenamiento. No demuestra por sí sola que la
aplicación completa se comporte igual.

### Solución 12.4

El fake solo registra el número solicitado. No tiene reloj, divisor, USART,
cristal, bootloader ni adaptador USB-serie; puede “aceptar” cualquier baud rate.

### Solución 12.5

Compila la rama `__AVR__`, las cabeceras AVR, `PSTR`, `pgm_read_byte`, el backend
Arduino y el conjunto productivo con sus tipos y enlaces reales.

### Solución 12.6

Añade ejecución en CPU y memoria reales, reloj, HardwareSerial, USART0,
conversor USB-serie, terminal, tiempos, sensores, botones e interacción del
sistema completo.

### Solución 12.7

Ocho ejemplos: arranque, caracteres, CRLF, líneas vacías, peso a dos decimales,
factor a seis, comandos, calibración. También se verificaron persistencia,
HX711, botones, indicadores, Timer1 y EEPROM.

### Solución 12.8

Una matriz válida:

| Riesgo | Evidencia |
| --- | --- |
| Algoritmo de formato/input | 43 tests Native |
| Compilación, macros y enlace AVR | build Nano |
| Periférico y comportamiento completo | validación física |

Ninguna fila sustituye por completo a las otras.

---

## 13. Aplicación, memoria y siguiente paso

### Solución 13.1

Inicialización, disponibilidad, lectura, descarte, strings, líneas, enteros,
floats y `F()` pasan a `console_init`, funciones `console_*` y macros
`CONSOLE_PRINT*`. Además, el procesador se renombra para reflejar la nueva
frontera.

### Solución 13.2

Contiene reglas de dominio: estado de calibración, acciones permitidas y
significado de cada letra. Moverlo a consola acoplaría un módulo reutilizable a
la báscula.

### Solución 13.3

SRAM: $312 - 748 = -436$ bytes, es decir, 436 bytes menos. Flash:
$12564 - 12630 = -66$ bytes, es decir, 66 bytes menos.

### Solución 13.4

El enlazador elimina funciones, comparte constantes y cambia código generado
según el grafo completo. Sustituir `Print` puede alterar muchas secciones. Solo
el mapa y el análisis de símbolos permiten repartir el efecto con precisión.

### Solución 13.5

Backend `hal_serial_arduino.cpp`, tres `delay()` en `app.cpp`, startup del core,
`setup()` y `loop()`, y el entorno `framework = arduino`. Los backends Arduino
alternativos permanecen además en el árbol aunque varios estén excluidos.

### Solución 13.6

Esperamos que `app.cpp`, `console.c`, `console.h` y `hal_serial.h` permanezcan
sin cambios. Solo debe cambiar el backend seleccionado y la configuración de
build, además de documentación y tests específicos del nuevo hardware.

### Solución 13.7

El algoritmo de consola es menos sospechoso porque pasa Native. Revisaría baud
rate solicitado frente al configurado, `F_CPU`, divisor y error USART, backend
activo, reloj de la placa, monitor serie y enlace USB. Después compararía bytes
en el límite HAL/backend.

### Solución 13.8

Cargar o enviar `tc` antes de una única iteración de procesamiento, observar
que se realiza solo la tara y comprobar que no comienza calibración en la
iteración siguiente. En un test temporal del fake también puede verificarse
que quedan cero bytes pendientes tras procesar el primero.
