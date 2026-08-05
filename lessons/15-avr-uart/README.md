# Lección 15 — USART AVR directa

## Referencia histórica

Esta lección estudia la evolución real comprendida entre:

```text
v0.13-console-abstraction
```

y:

```text
v0.14-direct-avr-uart
```

La referencia anterior exacta es:

```text
289216bb9b75e221647be9f1294ad4e5d9d32527
```

La primera modificación de la etapa es un ajuste documental:

```text
68b8da733f08bc043d542d28db2ccc3ade8cd0fb
```

La estrategia USART comienza inmediatamente después en:

```text
51783b6be469ca6b2c63e0ef8cb369a4949bd51f
```

La referencia final exacta es:

```text
5ee6f9f17163e567b9ac75a10e92c163b1771242
```

El tag anotado `v0.14-direct-avr-uart` tiene como objeto:

```text
23dfa18b060831c2bff584e9e7a3cf44833ac0c6
```

y apunta al commit final indicado arriba.

La etapa real contiene nueve commits:

| Orden | Commit | Papel en la etapa |
| ---: | --- | --- |
| 1 | `68b8da7` | Completa registros históricos de memoria |
| 2 | `51783b6` | Define la estrategia USART AVR directa |
| 3 | `dbd890f` | Aísla el backend nuevo durante el desarrollo |
| 4 | `f1da888` | Añade configuración USART0 y transmisión |
| 5 | `460ef9b` | Añade recepción y ring buffer |
| 6 | `fd7ffdb` | Selecciona el backend AVR en producción |
| 7 | `11ad3df` | Descarta entrada durante operaciones ocupadas |
| 8 | `fba9ff7` | Registra build y validación física |
| 9 | `5ee6f9f` | Corrige el descarte tras la tara de calibración |

La idea arquitectónica central puede resumirse así:

```mermaid
flowchart TD
    A["app.cpp: comandos"] --> B["console.c: bytes de texto"]
    B --> C["hal_serial.h: contrato"]
    C --> D["hal_serial_avr.c"]
    D --> E["USART0 del ATmega328P"]
```

La consola y la aplicación no se rediseñan. Cambia el backend físico y, al
validarlo, se hace explícita la política frente a comandos recibidos mientras
el superloop está bloqueado.

## Archivos de la lección

- `README.md`: historia, registros, USART0, concurrencia y validación.
- `annotated-source/`: firmware, configuración y siete suites de `v0.14`.
- `exercises.md`: 104 ejercicios graduados.
- `solutions.md`: 104 soluciones razonadas.

La fuente anotada contiene 60 archivos de código o configuración. Conserva
las directivas, declaraciones, sentencias y valores efectivos del tag. Los
comentarios educativos pertenecen únicamente al repositorio de estudio.

---

## 1. Objetivos de aprendizaje

Al terminar esta lección deberíamos poder explicar:

1. Qué diferencia existe entre UART y USART.
2. Por qué el Nano emplea USART0 para su consola USB-serie.
3. Qué función tienen `UCSR0A`, `UCSR0B` y `UCSR0C`.
4. Cómo se relacionan `UBRR0H`, `UBRR0L` y el baud rate.
5. Qué representa físicamente el registro `UDR0`.
6. Cómo se codifica una trama asíncrona 8N1.
7. Qué cambia al activar `U2X0`.
8. Cómo se obtiene `UBRR0 = 16` para 115200 baudios.
9. Cómo se calcula el baud real y su error porcentual.
10. Por qué el backend exige `F_CPU = 16000000UL`.
11. Qué errores aritméticos evita `serial_calculate_ubrr()`.
12. Por qué una configuración inválida deshabilita USART0.
13. Cómo preserva la inicialización el estado global de interrupciones.
14. Por qué se desactiva el periférico antes de reconfigurarlo.
15. Qué bits habilitan RX, TX y la interrupción RX completa.
16. Qué significa esperar a `UDRE0`.
17. Por qué no es necesario esperar a `TXC0` por cada byte.
18. Por qué TX usa polling y RX usa una interrupción.
19. Qué genera el macro `ISR(USART_RX_vect)`.
20. Por qué la ISR lee `UDR0` inmediatamente.
21. Cómo está formado el ring buffer de 64 bytes.
22. Por qué `rx_head` y `rx_tail` son contadores de secuencia.
23. Cómo funciona la resta unsigned con rollover.
24. Por qué pueden utilizarse las 64 posiciones físicas.
25. Qué ventaja aporta que el tamaño sea potencia de dos.
26. Cómo se obtiene una posición mediante una máscara.
27. Qué protege cada comprobación de compilación.
28. Qué contexto es propietario de cada índice.
29. Qué aporta `volatile` y qué no aporta.
30. Por qué los accesos de ocho bits son atómicos en este AVR.
31. Por qué importa publicar el byte antes que el nuevo `head`.
32. Cómo conserva una lectura fallida la salida del llamador.
33. Qué política se aplica cuando el buffer está lleno.
34. Qué errores físicos de recepción no expone esta HAL.
35. Por qué la recepción continúa durante una tara bloqueante.
36. Qué incoherencia existía entre comandos serie y botones.
37. En qué cuatro situaciones se descarta entrada pendiente.
38. Cómo selecciona PlatformIO un único backend serie.
39. Qué comprueban los 171 tests y qué dejan fuera.
40. Qué demostraron el enlazado y la validación física.
41. Por qué bajan SRAM y Flash aun añadiendo un buffer propio.
42. Qué dependencias de Arduino permanecen después de `v0.14`.
43. Qué defectos documentales conserva el tag histórico.
44. Por qué el siguiente hito elimina `delay()`, pero no rediseña el tiempo.

---

## 2. El primer commit no implementa USART

La etapa empieza en `68b8da7`, que completa en `project-seed.md` los registros
de memoria que habían quedado pendientes en hitos anteriores. No añade
registros ni cambia el ejecutable.

Esto ilustra una diferencia importante:

```text
orden histórico de Git != orden mínimo de conceptos USART
```

La referencia inicial de una lección debe seguir el historial real, aunque el
primer commit sea documental. La estrategia técnica empieza en `51783b6`.

---

## 3. Punto de partida: una frontera ya preparada

En `v0.13`, la ruta activa era:

```text
app.cpp
  -> console.c
  -> hal_serial.h
  -> hal_serial_arduino.cpp
  -> HardwareSerial
```

La Lección 14 ya había separado:

- significado de los comandos;
- formato de cadenas y números;
- transporte byte a byte;
- implementación física del transporte.

Por eso el backend nuevo puede implementar las mismas cuatro funciones:

```c
void hal_serial_init(uint32_t baud_rate);
bool hal_serial_rx_available(void);
bool hal_serial_read_byte(uint8_t *received_byte);
void hal_serial_write_byte(uint8_t transmitted_byte);
```

`console.c`, `console.h` y `hal_serial.h` permanecen sin cambios. `app.cpp`
solo cambia después, al descubrirse una política de concurrencia que la
implementación anterior ocultaba.

---

## 4. UART, USART y comunicación asíncrona

UART significa *Universal Asynchronous Receiver/Transmitter*. USART añade la
posibilidad de comunicación síncrona. El periférico del ATmega328P se llama
USART0, aunque este proyecto lo configura en modo asíncrono y lo utiliza como
una UART ordinaria.

En modo asíncrono no existe una línea de reloj compartida. Emisor y receptor
deben acordar:

- velocidad aproximada;
- cantidad de bits de datos;
- paridad;
- bits de parada;
- polaridad y niveles eléctricos del enlace.

El proyecto conserva la configuración habitual del monitor serie: 115200
baudios y trama 8N1.

---

## 5. USART0, el Nano y los pines D0/D1

Los pines relevantes del ATmega328P son:

| Función USART0 | Puerto AVR | Pin lógico Nano |
| --- | --- | --- |
| RXD0 | `PD0` | D0 / RX |
| TXD0 | `PD1` | D1 / TX |

En un Nano clásico, el conversor USB-serie está conectado a esas señales. El
monitor del PC sigue viendo el mismo enlace aunque la aplicación deje de usar
el objeto global `Serial`.

El bootloader también utiliza USART0 antes de entregar el control al firmware.
No hay conflicto permanente: tras el arranque, la aplicación vuelve a
configurar el periférico para su consola. Este hito no modifica el bootloader.

---

## 6. Los registros que intervienen

| Registro | Responsabilidad en esta implementación |
| --- | --- |
| `UCSR0A` | Estado y modo de doble velocidad |
| `UCSR0B` | Habilitación de RX, TX e interrupción RX |
| `UCSR0C` | Modo y formato de trama |
| `UBRR0H` | Bits altos del divisor de baud rate |
| `UBRR0L` | Bits bajos del divisor |
| `UDR0` | Interfaz de datos de recepción/transmisión |

`UDR0` tiene un único nombre, pero el hardware separa internamente las rutas
RX y TX. Leerlo obtiene el dato recibido; escribirlo entrega un byte al camino
de transmisión.

No debe imaginarse como una variable ordinaria de SRAM. Es un registro de E/S
con efectos físicos y flags asociados.

---

## 7. Formato de trama 8N1

Una trama asíncrona 8N1 contiene:

```text
1 bit de inicio + 8 bits de datos + 0 de paridad + 1 bit de parada
```

La configuración es:

```text
UMSEL01:0 = 00  -> modo asíncrono
UPM01:0   = 00  -> sin paridad
USBS0     = 0   -> un bit de parada
UCSZ02:0  = 011 -> ocho bits de datos
```

`UCSZ01` y `UCSZ00` viven en `UCSR0C`; `UCSZ02` vive en `UCSR0B` y permanece a
cero porque ese registro se escribe solo con RX, TX y la interrupción RX.

El valor productivo es:

```c
UCSR0C = _BV(UCSZ01) | _BV(UCSZ00);
```

---

## 8. Velocidad normal y doble velocidad

En modo asíncrono normal, USART0 sobremuestrea cada bit con un factor 16. Con
`U2X0 = 1`, utiliza doble velocidad y el divisor de la fórmula pasa a 8:

```text
baud real = F_CPU / (8 × (UBRR0 + 1))
```

El backend fija:

```c
UCSR0A = _BV(U2X0);
```

La asignación completa también deja `MPCM0 = 0`. No se realiza un OR sobre un
estado desconocido: se establece de forma explícita el estado requerido.

La doble velocidad permite un divisor con menor error para 115200 baudios a
16 MHz que la alternativa asíncrona normal.

---

## 9. Cálculo de `UBRR0 = 16`

Para redondear al divisor entero más cercano se calcula:

```text
denominador = 8 × 115200 = 921600
offset      = denominador / 2 = 460800
divisor     = (16000000 + 460800) / 921600 = 17
UBRR0       = divisor - 1 = 16
```

El baud real es:

```text
16000000 / (8 × (16 + 1))
= 117647,06 baudios aproximadamente
```

El error relativo es:

```text
(117647,06 - 115200) / 115200 × 100
= +2,12 % aproximadamente
```

El monitor serie solicita 115200; ambos extremos toleran la pequeña diferencia
entre valor nominal y valor físicamente generado.

---

## 10. Una fórmula segura, no solo una fórmula correcta

`serial_calculate_ubrr()` no presupone que siempre recibirá 115200. Valida:

1. que el puntero de salida no sea `NULL`;
2. que `baud_rate` no sea cero;
3. que `8 × baud_rate` no desborde `uint32_t`;
4. que la suma usada para redondear no desborde;
5. que el divisor redondeado no sea cero;
6. que el resultado quepa en los 12 bits de `UBRR0`.

La salida se publica únicamente al final:

```c
*ubrr_value = (uint16_t)calculated_ubrr;
```

Así, un fallo devuelve `false` sin presentar al llamador un divisor parcial.

---

## 11. `F_CPU` forma parte del contrato físico

El cálculo depende del reloj real. El archivo exige:

```c
#ifndef F_CPU
#error "F_CPU must be defined"
#endif

#if F_CPU != 16000000UL
#error "hal_serial_avr.c currently requires F_CPU = 16 MHz"
#endif
```

No basta con cambiar una constante para usar otra placa. Deben coincidir:

- frecuencia física;
- definición del toolchain;
- fórmula del divisor;
- error tolerable en el baud rate.

El sufijo `UL` expresa que el literal es `unsigned long`, evitando que una
aritmética intermedia de 16 bits destruya el cálculo en AVR.

---

## 12. Inicialización dentro de una región crítica

La secuencia final es:

```text
guardar SREG y deshabilitar interrupciones
  -> UCSR0B = 0
  -> vaciar el ring buffer
  -> configurar U2X0
  -> escribir UBRR0H/L
  -> configurar 8N1
  -> habilitar RX, TX y RXCIE0
  -> restaurar el SREG anterior
```

La región crítica no llama simplemente a `sei()` al terminar. Restaura el
estado anterior mediante `hal_critical_exit(previous_state)`. Si el llamador
ya tenía las interrupciones globales deshabilitadas, continuarán así.

Esto hace que `hal_serial_init()` sea componible con una inicialización mayor.

---

## 13. Deshabilitación y reinicialización

`serial_disable()` realiza dos acciones inseparables para este contrato:

```c
UCSR0B = 0U;
serial_reset_rx_buffer();
```

Se apagan receptor, transmisor e interrupciones USART0 y se descartan los bytes
que la aplicación había almacenado.

`hal_serial_init()` usa esta ruta cuando el baud rate es inválido. Para una
configuración válida repite la desactivación dentro de una única región
crítica y reconstruye el estado completo.

Reinicializar no intenta conservar caracteres recibidos con la configuración
anterior, porque podrían pertenecer a otra velocidad o contexto.

---

## 14. `UCSR0A`, `UCSR0B` y `UCSR0C`

La escritura final de `UCSR0B` activa:

| Bit | Efecto |
| --- | --- |
| `RXCIE0` | Interrupción al completar una recepción |
| `RXEN0` | Receptor USART0 |
| `TXEN0` | Transmisor USART0 |

No activa:

- interrupción de registro TX vacío;
- interrupción de transmisión completa;
- noveno bit de datos.

`UCSR0C` fija el formato; `UCSR0A` fija `U2X0`; `UCSR0B` deja la habilitación
para el final. Así una ISR no puede observar una configuración a medio escribir.

---

## 15. Transmisión por sondeo

`UDRE0` significa que el registro de datos de transmisión puede aceptar otro
byte. La función espera:

```c
while ((UCSR0A & _BV(UDRE0)) == 0U)
{
    /* Busy wait. */
}

UDR0 = transmitted_byte;
```

La espera puede bloquear brevemente, pero no cambia el estado global de
interrupciones. La función tampoco espera a que el último bit haya salido por
el pin TX: para encadenar bytes basta con saber cuándo `UDR0` vuelve a aceptar
datos.

`TXC0` serviría para saber que una transmisión completa terminó físicamente,
algo necesario antes de apagar un transceptor o cambiar de dirección en otros
diseños, pero no para esta consola.

---

## 16. Por qué RX interrumpe y TX espera

La aplicación decide cuándo produce salida. Puede esperar a que el hardware
acepte cada byte sin perder un evento externo ya ocurrido.

La entrada llega cuando el usuario o el PC decide. Si el superloop no lee
`UDR0` a tiempo, el siguiente byte puede reemplazar información o provocar
overrun. Por eso RX necesita una ISR y almacenamiento intermedio.

Esta asimetría ahorra:

- un segundo ring buffer;
- índices TX compartidos;
- una ISR `UDRE0`;
- más SRAM;
- lógica especial cuando las interrupciones están deshabilitadas.

No es una regla universal. Es una elección proporcionada al volumen de esta
consola humana.

---

## 17. Qué hace `ISR(USART_RX_vect)`

`<avr/interrupt.h>` proporciona el macro `ISR()`. Con el nombre correcto del
vector, el compilador genera una rutina conectada a la tabla de interrupciones,
con el prólogo, epílogo y retorno especial necesarios.

La ISR productiva empieza con:

```c
const uint8_t received_byte = UDR0;
```

Leer pronto `UDR0` captura el dato que originó la interrupción y libera la ruta
hardware para la siguiente recepción. Después se decide si el byte cabe en el
buffer de software.

No se imprime, no se calcula un float y no se llama a la aplicación desde la
ISR. Su trabajo queda limitado a mover y publicar un byte.

---

## 18. Estructura del ring buffer

El almacenamiento es:

```c
static volatile uint8_t rx_buffer[64];
static volatile uint8_t rx_head;
static volatile uint8_t rx_tail;
```

Conceptualmente:

```text
head -> próxima secuencia que producirá la ISR
tail -> próxima secuencia que consumirá la aplicación
```

No son únicamente posiciones entre 0 y 63. Son contadores `uint8_t` que
avanzan hasta 255 y vuelven a cero por aritmética unsigned bien definida.

La posición física se obtiene por separado:

```c
sequence_counter & 0x3FU
```

---

## 19. Rollover y resta unsigned

La ocupación se calcula como:

```c
(uint8_t)(head - tail)
```

Ejemplo sin rollover:

```text
head = 105, tail = 100 -> 5 bytes
```

Ejemplo atravesando 255:

```text
head = 2, tail = 254
2 - 254 = -252
convertido a uint8_t -> 4 bytes
```

En aritmética unsigned de ocho bits, el cálculo se interpreta módulo 256. El
algoritmo mantiene como invariante que la distancia válida nunca supera el
tamaño físico del buffer.

Rollover no es aquí una excepción que deba reiniciar el sistema: es parte del
diseño.

---

## 20. Usar las 64 posiciones completas

Un ring buffer clásico con índices ya reducidos a 0..63 suele representar:

```text
head == tail -> vacío
```

y por ello reserva una posición para no confundir lleno y vacío. Su capacidad
útil sería 63.

Aquí los contadores de secuencia permiten distinguir:

```text
head - tail == 0  -> vacío
head - tail == 64 -> lleno
```

aunque ambos contadores apunten, tras aplicar la máscara, a la misma posición
física. La capacidad útil coincide con los 64 bytes declarados.

---

## 21. Potencia de dos y máscara

Con tamaño 64:

```text
HAL_SERIAL_RX_BUFFER_MASK = 64 - 1 = 63 = 0b00111111
```

Por tanto:

```c
physical_index = sequence_counter & 63U;
```

equivale a `sequence_counter % 64U`, pero expresa directamente que interesan
los seis bits inferiores.

Las comprobaciones de preprocesador rechazan:

- tamaño cero;
- tamaño que no sea potencia de dos;
- tamaño superior al límite de diseño de 128 bytes.

El límite de 128 es una restricción explícita del backend; no debe eliminarse
sin volver a justificar la aritmética de distancia y sus invariantes.

---

## 22. Un productor y un consumidor

La disciplina de propiedad es:

| Estado | Escritor único | Lector adicional |
| --- | --- | --- |
| `rx_head` | ISR | aplicación |
| `rx_tail` | aplicación | ISR |
| byte antes de `head` | ISR | aplicación tras publicación |

Como solo existe un productor y un consumidor, no hace falta proteger cada
lectura normal con una región crítica. El diseño no sería automáticamente
válido con dos ISRs productoras o dos consumidores en código principal.

La arquitectura de concurrencia depende tanto de esta propiedad como del tipo
de las variables.

---

## 23. `volatile` no es un sistema de sincronización completo

`volatile` informa al compilador de que el valor puede cambiar por causas que
no son visibles en el flujo normal. Evita reutilizar indefinidamente una copia
en registro u omitir accesos relevantes.

No garantiza por sí solo:

- atomicidad de objetos de varios bytes;
- exclusión mutua;
- ausencia de carreras;
- una transacción entre varios campos;
- que cualquier orden de publicación sea correcto.

En este backend, cada índice ocupa ocho bits y el ATmega328P puede leerlo o
escribirlo con una operación atómica individual. La seguridad restante sale
de la propiedad de cada índice y del orden del algoritmo.

---

## 24. Publicar después de almacenar

La ISR sigue este orden:

```text
1. escribir el byte en rx_buffer[head & mask]
2. incrementar rx_head
```

El nuevo `head` es la publicación: cuando la aplicación observa que ha
avanzado, el byte correspondiente ya está almacenado.

El consumidor sigue el orden simétrico:

```text
1. copiar rx_buffer[tail & mask] a la salida
2. incrementar rx_tail
```

El nuevo `tail` anuncia que la posición puede reutilizarse. Invertir cualquiera
de estos órdenes permitiría observar datos todavía no escritos o sobrescribir
un dato todavía no copiado.

---

## 25. Snapshots y lectura no bloqueante

`hal_serial_read_byte()` toma copias locales:

```c
const uint8_t tail_snapshot = rx_tail;
const uint8_t head_snapshot = rx_head;
```

Si son iguales, devuelve `false` sin modificar `*received_byte`. Si no lo son,
copia exactamente una posición y solo después avanza `rx_tail`.

Puede llegar otro byte tras los snapshots. No es un error: queda publicado
para una llamada posterior. El contrato promete una lectura no bloqueante, no
una fotografía permanente de toda la cola.

La validación de `received_byte == NULL` ocurre antes de tocar el buffer.

---

## 26. Política de overflow

La ISR calcula la ocupación y, si ya hay 64 bytes, aplica:

```text
conservar los 64 bytes antiguos
descartar el byte recién recibido
```

Esta política se denomina a veces *drop newest*. Mantiene intacta la parte más
antigua de la secuencia, que puede contener el primer comando relevante.

La alternativa *drop oldest* avanzaría `tail`, pero entonces la ISR modificaría
un índice propiedad del consumidor y complicaría la concurrencia. También
cambiaría qué información se considera prioritaria.

No existe bloqueo dentro de la ISR: esperar espacio impediría precisamente que
la aplicación pudiera consumirlo.

---

## 27. Errores físicos que la HAL no expone

USART0 dispone de información sobre errores como frame incorrecto, overrun o
paridad. El contrato actual solo entrega:

```text
hay byte / no hay byte
byte leído / lectura fallida
```

La ISR de `v0.14` lee `UDR0`, pero no publica metadatos de `FE0`, `DOR0` o
`UPE0`. Tampoco cuenta los bytes descartados por llenar el ring buffer.

Esto no significa que esos errores no existan. Significa que quedan fuera del
alcance de una consola local, humana y de comandos de un carácter. Un protocolo
industrial requeriría otra política y probablemente otro contrato.

---

## 28. El bug descubierto durante la validación física

Con HardwareSerial ya había recepción por interrupción, pero la interacción con
las operaciones bloqueantes no había quedado convertida en una política
explícita de la aplicación.

El caso observado puede representarse así:

```text
comienza una tara
  -> app_update() queda bloqueado
  -> llega otro carácter 't'
  -> la ISR lo guarda
termina la tara
  -> app_update() vuelve a ejecutarse
  -> el 't' pendiente inicia una segunda tara
```

Durante ese mismo intervalo, una pulsación física no se procesa porque el
botón solo se consulta desde el superloop. Serie y botones producían resultados
distintos ante la misma intención del usuario.

---

## 29. Política de comandos mientras el sistema está ocupado

La decisión final es:

```text
los comandos recibidos durante una operación ocupada se descartan
```

`console_discard_input()` se ejecuta:

1. después de una tara ordinaria;
2. después de la tara que confirma el cero de calibración;
3. después de recoger las muestras de calibración;
4. mientras está activo un patrón temporal de éxito o error.

Los caracteres enviados después de finalizar la operación siguen funcionando.
No se deshabilita RX: se permite que la ISR proteja el hardware y después se
vacía la cola según la política de aplicación.

---

## 30. El último commit corrige el momento exacto

`11ad3df` introduce el descarte general durante estados ocupados. La validación
posterior identifica un caso concreto adicional: tras la tara bloqueante de la
fase de cero, un segundo `c` podía quedar pendiente y hacer avanzar de inmediato
la máquina a la toma de masa.

`5ee6f9f` coloca el descarte después de:

```c
scale_tare();
/* transición y mensajes de CALIBRATION_WAITING_FOR_MASS */
console_discard_input();
```

El orden conserva los mensajes que explican el siguiente estado, pero elimina
las confirmaciones acumuladas antes de que la siguiente iteración procese otra
entrada.

---

## 31. Aislamiento y selección con PlatformIO

Durante el desarrollo, `dbd890f` excluye `hal_serial_avr.c` para permitir que
el archivo exista y se compile de forma aislada sin colisionar con el backend
Arduino activo.

Cuando la implementación está completa, `fd7ffdb` invierte la selección. El
entorno Nano final excluye:

```text
hal_gpio_arduino.cpp
hal_time_arduino.cpp
hal_storage_arduino.cpp
hal_serial_arduino.cpp
```

`hal_serial_avr.c` queda incluido por `+<*>`. Conservar dos implementaciones en
el repositorio no implica enlazar ambas; el filtro garantiza que solo una
defina los símbolos públicos.

---

## 32. C, C++ y símbolos de enlazado

El backend nuevo es C y `app.cpp` es C++. `hal_serial.h` ya resolvía esta
frontera mediante `extern "C"` cuando se incluye desde C++.

El archivo objeto del backend define:

```text
hal_serial_init
hal_serial_rx_available
hal_serial_read_byte
hal_serial_write_byte
__vector_18
```

El último símbolo corresponde al vector USART RX en este microcontrolador. La
inspección del build comprobó que solo existe una implementación del vector y
que HardwareSerial no se enlaza.

Con LTO, funciones pequeñas pueden quedar embebidas en sus llamadores y no
aparecer como símbolos separados en el ELF final. Ausencia de un nombre tras
optimización no demuestra ausencia del comportamiento.

---

## 33. Qué comprueban los 171 tests nativos

Las siete suites continúan pasando:

| Suite | Tests |
| --- | ---: |
| Botón | 10 |
| Driver HX711 | 18 |
| Indicador de nivel | 14 |
| Indicador de operaciones | 14 |
| `scale` | 32 |
| Registro y almacenamiento | 40 |
| Consola | 43 |
| **Total** | **171** |

La suite de consola enlaza `fake_hal_serial.c`, no `hal_serial_avr.c`. Por tanto,
demuestra que el contrato de consola y sus formatos no regresan, pero no simula
la temporización real de USART0 ni ejecuta la ISR de recepción del Nano.

---

## 34. Capas diferentes de validación

La evidencia se reparte entre varias capas:

| Comprobación | Qué respalda |
| --- | --- |
| Tests Native | Lógica portátil y contrato de consola |
| Sintaxis C AVR simulada | Directivas, tipos, registros e ISR bien formados |
| Build Nano real | AVR-GCC, enlace, LTO y selección de backend |
| Inspección de símbolos | Un solo vector y ausencia de HardwareSerial |
| Prueba física | Baud real, cableado, bootloader y comportamiento completo |

Ninguna capa sustituye a todas las demás. Que 171 tests pasen no demuestra que
`U2X0` sea correcto; que el monitor muestre texto tampoco explora todos los
casos del formateador de floats.

---

## 35. Validación física registrada

El tag documenta que se comprobó en el Nano:

- carga mediante el bootloader y arranque normal;
- texto de inicio, CRLF y mensajes largos legibles;
- pesos con dos decimales y factores con seis;
- comandos `t/c/q/s/x`, en mayúscula y minúscula;
- comandos seguidos de finales de línea;
- calibración completa, persistencia y borrado EEPROM;
- HX711, Timer1, botones e indicadores;
- descarte durante tara, calibración e indicaciones temporales;
- entrada pegada rápidamente sin bloqueo ni corrupción observable;
- ciclo completo de alimentación.

La validación dedicada pendiente de `power_down()` y `power_up()` del HX711
continúa siendo una deuda separada; este hito no la resuelve ni la elimina.

---

## 36. Evolución de memoria

Los valores históricos documentados son:

| Configuración | SRAM | Flash |
| --- | ---: | ---: |
| `v0.13` completo | 312 bytes | 12.564 bytes |
| Código de aplicación `v0.14` con backend Arduino | 312 bytes | 12.600 bytes |
| `v0.14` con backend AVR | 203 bytes | 11.762 bytes |

Comparar ambos backends con la misma aplicación `v0.14` da:

```text
SRAM:  -109 bytes
Flash: -838 bytes
```

El backend directo añade un buffer RX propio de 64 bytes y dos índices, pero
elimina las estructuras y código general de HardwareSerial, incluido su buffer
TX de software. Añadir una pieza local puede reducir el total si permite dejar
de enlazar una implementación más general.

La comparación directa entre tags también incluye los arreglos de política de
entrada añadidos después de `v0.13`, por eso el tag documenta además la
comparación controlada con idéntico `app.cpp`.

---

## 37. Bootloader y dependencias de Arduino restantes

El camino de consola productivo ya no usa APIs Arduino para GPIO, tiempo,
EEPROM o serie. Sin embargo, el framework sigue proporcionando:

```text
startup del microcontrolador
main() interno
llamadas a setup() y loop()
delay()
```

`app.cpp` todavía incluye `Arduino.h` porque usa esperas de 1000 y 3000 ms. La
subida del firmware también sigue aprovechando el bootloader existente, algo
independiente de que la aplicación use registros directos después del arranque.

`v0.14` significa «USART directa», no «firmware completamente bare-metal».

---

## 38. Alternativas deliberadamente no elegidas

Este hito no añade:

- buffer TX de software;
- interrupción `UDRE0` o `TXC0`;
- protocolo por líneas;
- DMA, que el ATmega328P no ofrece para este uso;
- control de flujo RTS/CTS;
- paridad o segundo bit de parada;
- contadores públicos de overflow;
- propagación de errores FE/DOR/UPE;
- autodetección de baud rate;
- eliminación de `delay()` o del punto de entrada Arduino.

No son ideas inválidas. Aumentarían estado, contratos y pruebas sin responder a
los requisitos actuales de una consola humana de comandos simples.

---

## 39. Defectos documentales del tag

`docs/avr-uart-backend-notes.md` conserva tres defectos de edición que no
cambian el firmware:

1. repite una frase sobre los pines y el baud rate en la sección 18;
2. repite la frase del build Nano al final de la sección 36;
3. abre un bloque `text` en la sección 37 y no lo cierra antes del texto normal.

Esta lección corrige su presentación para que Markdown sea válido, pero no
reescribe el historial ni atribuye una causa que Git no registra.

También conserva como primer commit el ajuste de memoria `68b8da7`, aunque la
estrategia USART empiece en el commit siguiente.

---

## 40. Cómo leer la fuente anotada

Conviene seguir este orden:

1. `hal_serial.h`: contrato estable de cuatro funciones.
2. `hal_serial_arduino.cpp`: backend anterior de referencia.
3. `hal_serial_avr.c`: registros, cálculo, TX, RX e ISR.
4. `console.c`: consumidor del contrato sin conocimiento del hardware.
5. `app.cpp`: política de comandos durante estados ocupados.
6. `platformio.ini`: selección del backend en cada ejecutable.

El resto de archivos demuestra que una sustitución periférica bien aislada no
obliga a modificar módulos sin relación con USART.

---

## 41. Modelo mental compacto

Para recibir:

```text
pin RX
  -> hardware completa un byte
  -> USART_RX_vect lee UDR0
  -> escribe buffer[head & 63]
  -> publica head + 1
  -> console pregunta disponibilidad
  -> copia buffer[tail & 63]
  -> publica tail + 1
  -> app interpreta el carácter
```

Para transmitir:

```text
app elige un mensaje
  -> console produce un byte
  -> HAL espera UDRE0
  -> escribe UDR0
  -> USART0 desplaza la trama 8N1 por TX
```

La primera ruta es asíncrona y necesita almacenamiento compartido. La segunda
es síncrona respecto a la aplicación y utiliza polling.

---

## 42. Resultado, criterio de terminado y siguiente paso

`v0.14-direct-avr-uart` queda terminado porque:

- configura USART0 directamente en 8N1 y doble velocidad;
- obtiene de forma segura `UBRR0 = 16` para 115200/16 MHz;
- transmite mediante polling de `UDRE0`;
- recibe mediante `USART_RX_vect`;
- utiliza las 64 posiciones del ring buffer;
- define atomicidad, propiedad, publicación y overflow;
- conserva el contrato de la HAL y el backend Arduino de referencia;
- enlaza un solo backend y un solo vector RX;
- mantiene 171/171 tests nativos;
- compila, carga y funciona físicamente en el Nano;
- registra SRAM, Flash y la política durante estados ocupados.

El siguiente hito será:

```text
v0.15-remove-arduino-delay
```

Cambiará quién proporciona las esperas bloqueantes de milisegundos. No debe
convertirse todavía en un rediseño completo y no bloqueante de todos los
patrones temporales: esa diferencia de alcance será parte central de la
Lección 16.

---

## Fuentes primarias

- [Datasheet del ATmega328P][datasheet]: USART0, registros, fórmulas y
  vectores.
- [AVR libc — manejo de interrupciones][avr-libc-interrupts]: macro `ISR()` y
  semántica de las rutinas de interrupción.
- Historial y fuentes exactas de `v0.14-direct-avr-uart` en el repositorio de producción.

[datasheet]: https://ww1.microchip.com/downloads/en/DeviceDoc/Atmel-7810-Automotive-Microcontrollers-ATmega328P_Datasheet.pdf
[avr-libc-interrupts]: https://avrdudes.github.io/avr-libc/avr-libc-user-manual/group__avr__interrupts.html
