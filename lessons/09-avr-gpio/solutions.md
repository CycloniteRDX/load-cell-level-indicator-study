# Soluciones — Lección 09

Estas soluciones explican el razonamiento esperado. Una respuesta diferente
puede ser válida si respeta el hardware, el contrato y el estado histórico de
`v0.8`.

---

## 1. Historia y alcance

### Solución 1.1

- Tag inicial: `v0.7-native-unit-tests`.
- Primer commit: `1c07787`, `docs: define AVR GPIO backend strategy`.
- Tag final: `v0.8-avr-gpio-backend`.

### Solución 1.2

El orden es:

1. `1c07787` — estrategia del backend.
2. `43533e3` — finales de línea consistentes.
3. `f8f820f` — mapping de pines.
4. `7cd8357` — aislamiento durante desarrollo.
5. `21ad0d7` — configuración mediante registros.
6. `7236422` — lectura y escritura mediante registros.
7. `c2998fc` — selección del backend AVR.
8. `cb7db7d` — validación final.
9. `65c3fcf` — actualización del estado del proyecto.

### Solución 1.3

Cambia la definición situada detrás de `hal_gpio.h`. Antes era
`hal_gpio_arduino.cpp`, que llamaba al Arduino Core; después es
`hal_gpio_avr.c`, que accede a DDR, PORT y PIN. El contrato y sus consumidores
permanecen iguales.

### Solución 1.4

Permanecen, entre otros:

- el framework y arranque Arduino;
- `setup()` y `loop()`;
- `millis()` mediante el backend temporal;
- `delayMicroseconds()`;
- `Serial`;
- la API `EEPROM`.

También siguen disponibles otras piezas del Core necesarias para construir ese
entorno.

### Solución 1.5

Solo es directo el camino GPIO. El binario continúa construyéndose con
`framework = arduino` y usa servicios Arduino para tiempo, consola,
almacenamiento y entry point. Es una migración bare metal parcial e incremental.

### Solución 1.6

Es parte del historial real y mejora la reproducibilidad: fija LF en texto,
evita diffs causados solo por Windows/Linux y marca binarios correctamente. No
cambia el firmware, pero sí el proceso de ingeniería que permite revisarlo.

### Solución 1.7

Indica que la frontera HAL soportó el reemplazo previsto. Si los consumidores
hubieran conocido Arduino o registros AVR, habría sido necesario modificarlos.
La ausencia de cambios muestra desacoplamiento, aunque no demuestra por sí sola
que el backend sea eléctricamente correcto.

### Solución 1.8

La siguiente etapa comienza en `6dfefc6`,
`docs: define AVR timebase strategy`. Reemplazará gradualmente
`hal_time_arduino.cpp` por una base de tiempo AVR directa.

---

## 2. Arquitectura y contrato HAL

### Solución 2.1

Las cinco operaciones son:

```text
hal_gpio_configure_input
hal_gpio_configure_input_pullup
hal_gpio_configure_output
hal_gpio_read
hal_gpio_write
```

### Solución 2.2

- Consumidor: `button.cpp`, que necesita configurar y leer un pin.
- Interfaz: `hal_gpio.h`, que declara esas operaciones y el tipo de pin.
- Backend: `hal_gpio_avr.c` en producto, o el fake en una prueba native.

El consumidor pide una capacidad; el backend decide cómo realizarla.

### Solución 2.3

Porque el botón representa lógica portable: debounce, flancos y pulsación
larga. Incluir registros AVR mezclaría esa lógica con una plataforma concreta,
dificultaría los tests native y obligaría a cambiar el módulo al portar el
proyecto.

### Solución 2.4

`button.cpp` se compila viendo las mismas declaraciones de `hal_gpio.h`. En el
enlace, PlatformIO aporta otra unidad con las mismas definiciones públicas. La
API binaria y semántica no cambia; solo cambia qué cuerpo satisface los símbolos.

### Solución 2.5

El Nano enlaza `hal_gpio_avr.c`. `hal_gpio_arduino.cpp` permanece en el árbol
como referencia, pero `build_src_filter` lo excluye.

### Solución 2.6

Enlaza el fake propio de la suite. No debe compilar ninguno de los dos backends
físicos, ya que el host no tiene ni el Arduino Core del target ni registros AVR.

### Solución 2.7

Crearía una segunda ruta al hardware que el build y los fakes no pueden
sustituir uniformemente. Los tests podrían pasar por la HAL mientras una parte
real quedase sin probar; además, portar o reemplazar el backend exigiría editar
el consumidor.

### Solución 2.8

Una operación pertenece a la HAL si expresa una capacidad de hardware general
que necesitan varios módulos, como leer un nivel. Una decisión sobre qué LED
representa nivel bajo o cuánto dura un patrón pertenece a la aplicación. La HAL
debe evitar incorporar reglas de producto.

---

## 3. Numeración de pines

### Solución 3.1

El pin 2 está en el rango 0–7: se traduce a PORTD, bit 2, es decir PD2.

### Solución 3.2

El pin 8 es el primer pin del rango de PORTB. Su posición es `8 - 8 = 0`, por
lo que se traduce a PB0.

### Solución 3.3

- 13 → PB5.
- 14 / A0 → PC0.
- 19 / A5 → PC5.

### Solución 3.4

- Pin 10: `10 - 8 = 2`, por tanto PB2.
- Pin 18: `18 - 14 = 4`, por tanto PC4.

### Solución 3.5

- 2: HX711 `DOUT`.
- 3: HX711 `PD_SCK`.
- 4: pulsador de tara.
- 5: LED bajo.
- 6: LED medio.
- 7: LED alto.
- 8: pulsador de calibración.

### Solución 3.6

Porque 14 es un identificador de placa, no una posición dentro de un registro de
ocho bits. Debe traducirse a PC0 y usar `1U << 0`. Desplazar 14 posiciones no
produce la máscara del registro y puede superar el ancho útil esperado.

### Solución 3.7

A0–A5 comparten funcionalidad digital con PC0–PC5 y Arduino les asigna 14–19.
A6 y A7 son entradas analógicas sin el driver digital equivalente en el
encapsulado del Nano, por lo que no pueden tratarse como GPIO ordinarios.

### Solución 3.8

La tabla empieza así y sigue el mismo patrón:

| Pin | Puerto | Bit | Binario | Hex |
| ---: | --- | ---: | --- | ---: |
| 0 | D | 0 | `0000 0001` | `0x01` |
| 7 | D | 7 | `1000 0000` | `0x80` |
| 8 | B | 0 | `0000 0001` | `0x01` |
| 13 | B | 5 | `0010 0000` | `0x20` |
| 14 | C | 0 | `0000 0001` | `0x01` |
| 19 | C | 5 | `0010 0000` | `0x20` |

Los valores intermedios duplican la secuencia de potencias de dos dentro de
cada rango.

---

## 4. `DDRx`, `PORTx` y `PINx`

### Solución 4.1

En DDR, cero configura el bit como entrada y uno como salida.

### Solución 4.2

| DDR | PORT | Significado |
| ---: | ---: | --- |
| 0 | 0 | Entrada sin pull-up |
| 0 | 1 | Entrada con pull-up |
| 1 | 0 | Salida LOW |
| 1 | 1 | Salida HIGH |

### Solución 4.3

DDR selecciona entrada, pero con DDR a cero el bit PORT controla el pull-up. Si
se dejase PORT a uno, la entrada no sería realmente sin pull-up. Por eso hay que
borrar ambos bits.

### Solución 4.4

Debe leerse `PINx`, que refleja el nivel observado en la patilla. `PORTx`
representa el latch de salida o el control de pull-up y puede diferir de la
señal física.

### Solución 4.5

Con DDR a cero, escribir uno en PORT suele habilitar el pull-up interno. No se
genera una salida HIGH fuerte. Se incumple el supuesto de que el consumidor
configura el modo adecuado antes de usar la operación de escritura.

### Solución 4.6

Las interrupciones controlan ejecución de CPU, no la señal externa. Un botón,
el HX711 o el ruido eléctrico pueden cambiar el pin entre lecturas aunque no se
ejecute ninguna ISR.

### Solución 4.7

El pull-up mantiene HIGH en reposo. Al pulsar, el contacto conecta el pin a GND
y se lee LOW. Por tanto, el nivel eléctricamente bajo representa el estado
lógico “pulsado”: es una entrada activa-baja.

### Solución 4.8

Una opción segura es dejar el pin 4 sin pulsar, configurar su pull-up y medir
entre el pin y GND: debería observarse una tensión cercana a VCC. Al pulsar,
debería caer cerca de 0 V. Deben compartirse masas y evitar cortocircuitar el pin
a VCC. No hace falta tocar los pines 2 y 3 del HX711.

---

## 5. Máscaras y operaciones de bits

### Solución 5.1

| Expresión | Binario | Hex |
| --- | --- | ---: |
| `1U << 0` | `0000 0001` | `0x01` |
| `1U << 3` | `0000 1000` | `0x08` |
| `1U << 5` | `0010 0000` | `0x20` |
| `1U << 7` | `1000 0000` | `0x80` |

### Solución 5.2

La máscara del bit 4 es `0001 0000`:

```text
0010 0011
OR 0001 0000
=  0011 0011
```

### Solución 5.3

La máscara del bit 5 es `0010 0000`; su inversa útil de ocho bits es
`1101 1111`:

```text
1111 0111
AND 1101 1111
=   1101 0111
```

### Solución 5.4

La máscara tiene uno solo en el objetivo. `~mask` pone cero allí y unos en las
otras posiciones. AND con cero borra el objetivo; AND con uno reproduce el valor
anterior de cada bit ajeno.

### Solución 5.5

La asignación produciría `0100 0000`. Borraría los unos anteriores de los bits
7, 5, 4, 2 y 0, y pondría a uno el bit 6. Es una sustitución del puerto completo,
no una actualización aislada.

### Solución 5.6

Para `PIND = 0101 0000`:

- bit 4 → uno → `true`;
- bit 5 → cero → `false`;
- bit 6 → uno → `true`.

### Solución 5.7

Evita desplazar por una posición que no corresponde a un bit 0–7, además de
evitar que un pin de placa como 14 se confunda con posición. También impide
accesos construidos a partir de un identificador no soportado.

### Solución 5.8

El programa puede partir de un byte, imprimirlo, aplicar `value |= mask` y
después `value &= (uint8_t)~mask`. La comprobación importante es comparar cada
posición distinta del objetivo antes y después; todas deben coincidir.

---

## 6. Punteros, `volatile` y estructura

### Solución 6.1

Es un puntero llamado `direction_register` que apunta a un objeto `uint8_t`
calificado como `volatile`.

### Solución 6.2

- `&DDRD`: dirección del registro.
- `DDRD`: acceso al valor del registro.
- `mapping.direction_register`: dirección guardada en el campo puntero.
- `*mapping.direction_register`: acceso al byte situado en esa dirección.

### Solución 6.3

Porque representan registros de hardware. Una lectura puede producir un valor
nuevo y una escritura tiene efectos externos. El compilador no debe eliminar
ni reutilizar indebidamente esos accesos como si fueran memoria ordinaria sin
observadores externos.

### Solución 6.4

`volatile` no proporciona, por ejemplo:

- atomicidad;
- exclusión mutua;
- protección frente a ISR;
- validación de punteros;
- orden global suficiente para concurrencia general;
- estabilidad de una señal eléctrica.

Bastaba enumerar cuatro.

### Solución 6.5

Agrupa los punteros DDR, PORT y PIN del mismo puerto, la máscara del mismo bit y
una bandera de validez. Mantenerlos juntos evita mezclar, por ejemplo, DDRB con
PORTD o una máscara perteneciente a otra traducción.

### Solución 6.6

Nombra cada campo, documenta la intención y no obliga al lector a recordar el
orden. También reduce el riesgo de intercambiar dos punteros del mismo tipo.

### Solución 6.7

Vuelve no modificables los campos de la variable local `mapping` tras su
inicialización. Los registros apuntados siguen siendo volátiles y escribibles;
el `const` no se propaga al objeto remoto porque el tipo del puntero no apunta a
`const`.

### Solución 6.8

No. La semántica de C es devolución por valor, pero el compilador puede integrar
la función, usar registros, eliminar copias y propagar constantes. El resultado
documentado de SRAM tampoco muestra una tabla global nueva.

---

## 7. Traducción y pines inválidos

### Solución 7.1

`avr_gpio_make_mapping()` empaqueta tres direcciones de registro, calcula una
máscara y marca el resultado como válido.
`avr_gpio_make_invalid_mapping()` crea el centinela con punteros nulos, máscara
cero y `valid = false`.

### Solución 7.2

El pin 10 cae entre 8 y 13. Usa `DDRB`, `PORTB` y `PINB`; su posición es
`10 - 8 = 2`; la máscara es `0000 0100` o `0x04`; `valid` es `true`.

### Solución 7.3

El pin 18 cae entre 14 y 19. Usa `DDRC`, `PORTC` y `PINC`; su posición es
`18 - 14 = 4`; la máscara es `0001 0000` o `0x10`; `valid` es `true`.

### Solución 7.4

Devuelve una traducción inválida: punteros `NULL`, máscara cero y bandera falsa.

### Solución 7.5

Configurar entrada, pull-up, salida y escribir retornan sin hacer nada. Leer
devuelve `false`.

### Solución 7.6

Porque la función utiliza el mismo valor booleano para ambos significados. Sin
un segundo canal de información, el llamador solo recibe `false` y no conoce su
causa.

### Solución 7.7

Una alternativa procedural es:

```c
hal_gpio_status_t hal_gpio_read(
    hal_gpio_pin_t pin,
    bool *level_out
);
```

El retorno comunica éxito o pin inválido y el parámetro de salida contiene el
nivel solo cuando hay éxito. No requiere memoria dinámica.

### Solución 7.8

`static` limita el nombre al archivo y evita publicarlo como API. `inline`
permite al compilador sustituir llamadas por el cuerpo, pero no lo obliga. Uno
controla linkage; el otro es una propiedad de implementación/optimización.

---

## 8. Configuración y escritura

### Solución 8.1

```c
DDRx &= (uint8_t)~mask;
PORTx &= (uint8_t)~mask;
```

### Solución 8.2

```c
DDRx &= (uint8_t)~mask;
PORTx |= mask;
```

### Solución 8.3

Pone a uno el bit objetivo de `DDRx`. No modifica deliberadamente el latch
`PORTx`.

### Solución 8.4

La máscara del pin 5 es `0010 0000`.

```text
DDRD:  1010 0001 → 1000 0001
PORTD: 0011 1000 → 0001 1000
```

Se borra el bit 5 en ambos registros.

### Solución 8.5

DDR queda `1000 0001`. PORT ya tenía el bit 5 a uno, de modo que continúa como
`0011 1000`.

### Solución 8.6

La máscara del bit 6 es `0100 0000`:

```text
0000 0011 OR 0100 0000 = 0100 0011
```

PORTD no se toca y conserva el valor que tuviera.

### Solución 8.7

Si el latch contiene uno y se activa DDR, la patilla puede pasar inmediatamente
a HIGH, aunque el llamador pretendiera LOW unos instantes después. En una carga
sensible, ese intervalo puede activar algo. El mismo razonamiento vale con el
nivel opuesto.

### Solución 8.8

Se puede escribir primero el nivel seguro en PORT mientras el pin aún es
entrada y después poner DDR a uno, todo dentro de una región crítica si procede.
La HAL histórica separa configurar de escribir y no recibe el nivel deseado en
`configure_output()`, por lo que no puede imponer esa secuencia sin cambiar el
contrato o su semántica.

---

## 9. Read-modify-write y regiones críticas

### Solución 9.1

Conceptualmente:

1. leer el byte de `*reg`;
2. calcular `byte | mask`;
3. escribir el resultado completo en `*reg`.

### Solución 9.2

Supongamos que el principal lee PORTD con bit 5 a cero para ponerlo a uno. Antes
de escribir, una ISR pone a uno el bit 6 y vuelve. El principal termina usando
su copia antigua, pone el bit 5 y escribe un byte cuyo bit 6 sigue a cero. La
actualización de la ISR se pierde aunque ambos querían bits diferentes.

### Solución 9.3

`volatile` obliga a emitir la lectura y la escritura, pero sigue existiendo un
intervalo entre ambas en el que la ISR puede ejecutarse. No agrupa los pasos en
una operación indivisible.

### Solución 9.4

Devuelve una representación del estado previo, basada en `SREG`. Se conserva
para restaurar después si las interrupciones estaban habilitadas o
deshabilitadas al entrar.

### Solución 9.5

Una región interior puede entrar cuando las interrupciones ya están apagadas.
Si ejecutase `sei()` al salir, las activaría dentro de la región exterior.
Restaurar el valor guardado por cada nivel conserva correctamente el anidamiento.

### Solución 9.6

Se protegen las modificaciones de DDR y PORT realizadas por configuración y
escritura. `hal_gpio_read()` solo consulta PIN y no usa región crítica.

### Solución 9.7

Durante la región se retrasa la atención de interrupciones. Si dura demasiado,
aumenta jitter y latencia, puede afectar timers o protocolos y acumular eventos.
Por eso se limita a unas pocas operaciones de registro.

### Solución 9.8

No. La señal puede cambiar por hardware externo. La región impide que una ISR
del mismo micro se intercale, pero no congela el pin. La lectura es solo una
muestra en un instante.

---

## 10. Build, enlazado y lenguajes

### Solución 10.1

`+<*>` incluye todas las fuentes de `src/`. Después
`-<hal_gpio_arduino.cpp>` excluye el backend anterior. El archivo AVR queda
incluido por la primera regla.

### Solución 10.2

Primero se aisló `hal_gpio_avr.c` para poder incorporarlo sin activarlo en el
firmware. Así se separó la revisión del archivo de la sustitución efectiva del
backend.

### Solución 10.3

El linker informaría de definiciones múltiples o símbolos duplicados para las
cinco funciones `hal_gpio_*`, porque ambos archivos publican los mismos nombres.

### Solución 10.4

Los consumidores compilarían, pues ven declaraciones, pero el enlace fallaría
con referencias indefinidas a `hal_gpio_*` al no existir ninguna definición.

### Solución 10.5

Hace que `pio run` sin `-e` construya el entorno del Nano. No elimina los otros
entornos ni impide seleccionarlos expresamente para tests.

### Solución 10.6

La cabecera presenta esas declaraciones con linkage C a los compiladores C++.
El archivo `.c` define símbolos C y el consumidor C++ solicita exactamente esos
mismos nombres enlazables.

### Solución 10.7

C++ suele codificar nombre y tipos de parámetros en el símbolo. C no hace ese
name mangling. `extern "C"` indica a C++ que solicite el nombre compatible con
la definición C.

### Solución 10.8

En el entorno Nano debe aparecer `hal_gpio_avr.c` y no
`hal_gpio_arduino.cpp`. En `native_button` no debería aparecer ninguno: se
compila `button.cpp` junto con `test/test_button/fake_hal.cpp` y la suite.

---

## 11. Tests, validación y memoria

### Solución 11.1

- Botón: 10.
- HX711: 18.
- Indicador de nivel: 14.
- Indicador de operaciones: 14.

Total: 56.

### Solución 11.2

No. Cada suite enlaza un fake y una unidad de lógica seleccionada. El backend
AVR depende de registros que no existen en el host.

### Solución 11.3

Mantienen estable el comportamiento por encima de la HAL. Confirman que la
migración no requirió alterar debounce, bits del HX711, histéresis ni patrones.
También detectan cambios accidentales introducidos mientras se trabaja en la
rama.

### Solución 11.4

Valida la toolchain y cabeceras AVR, la interoperabilidad C/C++, la selección de
fuentes y el enlace completo del firmware real. Native no comprueba esa
combinación ni las definiciones de registros del target.

### Solución 11.5

Entre los comportamientos registrados están:

- lecturas del HX711;
- pulsador de tara;
- pulsación corta de calibración;
- pulsación larga de calibración;
- pull-ups internos;
- debounce;
- tres LED;
- parpadeo muy bajo;
- patrones de operación;
- calibración completa;
- carga persistente.

Bastaba enumerar seis.

### Solución 11.6

Ambos usan 744 bytes de SRAM estática. La flash pasa de 12 406 bytes con Arduino
GPIO a 12 450 bytes con el backend directo: aumenta 44 bytes.

### Solución 11.7

Directo no equivale automáticamente a menor. El mapping genérico, las regiones
críticas, el inlining y qué partes del Core ya están enlazadas cambian el
resultado. La meta era controlar la dependencia y la semántica, no garantizar
una reducción.

### Solución 11.8

Desde `v0.7`, los tests del driver verifican automáticamente las secuencias de
`power_down()` y `power_up()` sobre un fake. Continúa pendiente una prueba
física dedicada que observe esas funciones sobre el chip real. La validación
general del HX711 no debe presentarse como aquella prueba específica.

---

## 12. Diagnóstico y alternativas

### Solución 12.1

Un orden razonable es:

1. comprobar que los pines se traducen a PD4 y PB0;
2. verificar DDR a cero;
3. verificar PORT a uno para habilitar pull-up;
4. medir PIN en reposo y al pulsar;
5. confirmar que `button.cpp` interpreta LOW como activo.

La pregunta pedía cuatro; el quinto paso ayuda a separar backend y lógica.

### Solución 12.2

Sospecharía una asignación del PORT completo, una máscara con más de un bit, una
posición mal calculada o punteros de puerto mezclados. Para pines 5 y 6, ambos
deben modificar PORTD con máscaras `0x20` y `0x40` respectivamente.

### Solución 12.3

El entorno native está incluyendo `hal_gpio_avr.c` cuando debería seleccionar
el módulo bajo prueba y su fake. Hay que corregir `build_src_filter` o las
fuentes de la suite.

### Solución 12.4

El error está en la resta del rango B. El pin 10 debe producir `10 - 8 = 2`.
Obtener PB4 sugiere restar una base incorrecta o usar el número sin traducir.

### Solución 12.5

El mapping por rangos centraliza una única traducción reutilizada por cinco
operaciones. Repetir `switch` puede permitir código específico por pin, pero
duplica datos y multiplica las posibilidades de que una función no coincida con
otra.

### Solución 12.6

Una tabla ofrece acceso directo y es fácil de inspeccionar, pero ocupa espacio y
obliga a decidir cómo almacenar punteros de registros en AVR. El cálculo por
rangos usa la regularidad del mapa y evita 20 entradas, a cambio de varias
comparaciones por llamada.

### Solución 12.7

`config.h` quedaría acoplado a nombres y organización de puertos AVR. Un backend
para STM32, otro AVR o un fake ya no podría reutilizar la misma configuración
sin traducir esos detalles filtrados.

### Solución 12.8

Podría extraerse una función privada portable que traduzca pin a un identificador
abstracto de puerto y bit, y probarla en host; el backend AVR convertiría ese
resultado a direcciones reales. Otra opción es compilar el backend contra un
header de registros simulados exclusivamente en tests. En ambos casos la
aplicación conserva `hal_gpio.h` y no ve AVR.

---

## 13. Síntesis y prácticas

### Solución 13.1

`button_init()` pide entrada con pull-up para el pin 4. La HAL traduce 4 a DDRD,
PORTD, PIND y máscara `0001 0000`. Dentro de la región crítica borra DDRD bit 4
y pone PORTD bit 4. El pin queda entrada en HIGH de reposo; la lectura posterior
usa PIND y el botón lleva el nivel a LOW al pulsar.

### Solución 13.2

La máquina de nivel decide la fase del parpadeo, `indicator_leds` pide el nivel
del LED bajo en pin 5 y la HAL lo traduce a PORTD bit 5, máscara `0010 0000`.
`hal_gpio_write()` pone o borra ese bit dentro de una región crítica sin cambiar
los demás.

### Solución 13.3

- `hal_gpio.h`: contrato portable de operaciones GPIO.
- `hal_gpio_avr.c`: traducción de ese contrato a registros del ATmega328P.
- `hal_critical_avr.c`: guarda, deshabilita y restaura interrupciones para
  proteger actualizaciones sensibles.

### Solución 13.4

El resultado histórico esperado es:

```text
10 + 18 + 14 + 14 = 56 tests superados
```

Una cifra distinta debe investigarse antes de atribuirla al backend, porque las
suites no lo ejecutan directamente.

### Solución 13.5

El resultado histórico es 744 bytes de SRAM estática y 12 450 bytes de flash.
Una toolchain, versión de plataforma o flags diferentes pueden variar el dato;
conviene registrar versiones y comparar tendencia, no asumir identidad sin
reproducir el entorno.

### Solución 13.6

Debe localizarse la lectura de `SREG`, la instrucción que deshabilita
interrupciones, la actualización del registro GPIO y la restauración de `SREG`.
El detalle de instrucciones puede variar con la optimización, pero la secuencia
observable debe respetar esa semántica.

### Solución 13.7

Puede elegirse PB0, PC0 y un pin D libre o desconectado, cada uno con una
resistencia y LED de prueba o una lectura controlada. Antes hay que confirmar que
no comparte función con el montaje. No deben usarse PD2/PD3 mientras el HX711
esté conectado ni forzar niveles contra otra salida. La prueba debe configurar,
escribir/leer y volver a un estado seguro.

### Solución 13.8

Tras eliminar Arduino de GPIO, el siguiente backend temporal claramente aislado
es el de tiempo. Reemplazarlo continúa la migración sin tocar consumidores.
Introducirá configuración de Timer1, ISR periódica, contador compartido
`volatile`, atomicidad de lecturas multibyte, rollover y retardos de
microsegundos.
