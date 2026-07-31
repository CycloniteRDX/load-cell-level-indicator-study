# Lección 09 — GPIO AVR directo

## Referencia histórica

Esta lección estudia la evolución real comprendida entre:

```text
v0.7-native-unit-tests
```

y:

```text
v0.8-avr-gpio-backend
```

La referencia anterior exacta es:

```text
c30da2124cdcccef167075bf0b41067b45e07c42
```

La primera modificación de la etapa es:

```text
1c077872a924670a5022d8b81ac7b804da33a14d
```

La referencia final exacta es:

```text
65c3fcf127603ef0850e839ce553e84e959d0281
```

El tag anotado `v0.8-avr-gpio-backend` tiene como objeto:

```text
07a8da4cc2ea1ab45e77a0614c12c3bd2094e9ce
```

y apunta al commit final indicado arriba.

En `v0.7`, el firmware ya tenía un contrato GPIO propio, pero el backend de
producto todavía traducía cada operación a llamadas de Arduino:

```text
módulo → hal_gpio.h → hal_gpio_arduino.cpp → Arduino Core → registros AVR
```

En `v0.8`, el contrato y todos sus consumidores permanecen iguales. Solo cambia
la última implementación:

```text
módulo → hal_gpio.h → hal_gpio_avr.c → DDRx / PORTx / PINx
```

La etapa se construye en nueve commits:

| Orden | Commit | Papel en la etapa |
| ---: | --- | --- |
| 1 | `1c07787` | Define alcance, mapa de pines y validación prevista |
| 2 | `43533e3` | Normaliza finales de línea mediante `.gitattributes` |
| 3 | `f8f820f` | Añade la traducción privada de pines a registros |
| 4 | `7cd8357` | Aísla el backend AVR sin activarlo todavía |
| 5 | `21ad0d7` | Implementa configuración de entrada, pull-up y salida |
| 6 | `7236422` | Implementa lectura y escritura digitales |
| 7 | `c2998fc` | Selecciona el backend AVR para el build del Nano |
| 8 | `cb7db7d` | Registra pruebas automáticas, build y validación física |
| 9 | `65c3fcf` | Actualiza el estado duradero del proyecto y cierra `v0.8` |

El firmware no se vuelve completamente bare metal en esta lección. Arduino
sigue proporcionando el arranque, `setup()`, `loop()`, `millis()`,
`delayMicroseconds()`, `Serial` y `EEPROM`. Solo se elimina Arduino del camino
de GPIO.

## Archivos de la lección

- `README.md`: explicación histórica y técnica.
- `annotated-source/`: firmware, configuración y tests de `v0.8` anotados.
- `exercises.md`: 104 ejercicios graduados.
- `solutions.md`: 104 soluciones razonadas.

La fuente anotada conserva las declaraciones, sentencias ejecutables y
configuración activa del tag. Los comentarios didácticos no pertenecen al
repositorio de producción.

---

## 1. Objetivos de aprendizaje

Al terminar esta lección deberíamos poder explicar:

1. Qué problema resuelve un backend GPIO específico de AVR.
2. Por qué cambiar el backend no cambia el contrato de la HAL.
3. Qué dependencias de Arduino desaparecen y cuáles permanecen.
4. Cómo se numeran los pines digitales del Nano y cómo llegan al ATmega328P.
5. Qué representan los puertos B, C y D.
6. Qué función cumplen `DDRx`, `PORTx` y `PINx`.
7. Por qué leer `PINx` no es igual que leer `PORTx`.
8. Cómo se construye una máscara one-hot con un desplazamiento.
9. Cómo se pone, borra y consulta un bit sin alterar los demás.
10. Qué expresa `volatile uint8_t *`.
11. Qué diferencia existe entre una dirección y el valor almacenado en ella.
12. Para qué sirven `&registro` y `*puntero`.
13. Por qué la traducción se encapsula en una estructura privada.
14. Cómo funcionan los inicializadores designados de C.
15. Qué significan `static` e `inline` en las funciones auxiliares.
16. Cómo se traducen los rangos 0–7, 8–13 y 14–19.
17. Por qué A6 y A7 no se admiten como GPIO digitales.
18. Cómo se evita un desplazamiento indefinido para pines inválidos.
19. Cómo se configura entrada, entrada con pull-up y salida.
20. Qué relación existe entre DDR y el significado de PORT.
21. Qué es una operación read-modify-write.
22. Por qué `volatile` no aporta atomicidad.
23. Cómo protege una región crítica las actualizaciones del puerto.
24. Por qué se restaura el estado previo de interrupciones.
25. Qué comportamiento adopta la HAL ante pines inválidos.
26. Cómo selecciona PlatformIO un único backend.
27. Qué ocurriría si se enlazasen los dos backends GPIO.
28. Qué demuestran los 56 tests nativos y qué no demuestran.
29. Qué valida el build AVR y qué valida la prueba física.
30. Cómo interpretar el pequeño cambio de flash y la RAM idéntica.
31. Qué limitaciones conserva el backend histórico de `v0.8`.
32. Cómo prepara esta etapa la base de tiempo AVR de `v0.9`.

---

## 2. El cambio arquitectónico real

### 2.1 Lo que ve la aplicación

Los consumidores incluyen `hal_gpio.h` y llaman a cinco operaciones:

```c
hal_gpio_configure_input(pin);
hal_gpio_configure_input_pullup(pin);
hal_gpio_configure_output(pin);
level = hal_gpio_read(pin);
hal_gpio_write(pin, level);
```

Ningún consumidor incluye `<avr/io.h>`. Tampoco conoce `DDRD`, `PORTB` ni una
máscara concreta. Esa ignorancia es deliberada: el contrato expresa necesidades
del proyecto, mientras el backend conoce el microcontrolador.

### 2.2 Lo que cambia durante el enlace

Las declaraciones de la cabecera no contienen el cuerpo de las funciones. El
build debe enlazar exactamente una unidad que aporte sus definiciones:

| Build | Definición de la HAL GPIO |
| --- | --- |
| Nano en `v0.7` | `hal_gpio_arduino.cpp` |
| Nano en `v0.8` | `hal_gpio_avr.c` |
| Tests nativos | Fake de cada suite |

El módulo `button.cpp`, por ejemplo, se compila contra la misma declaración en
los tres casos. La selección no requiere añadir `#ifdef` al botón.

### 2.3 Qué significa aquí bare metal

La expresión debe usarse con precisión. El camino GPIO de `v0.8` sí llega a los
registros sin pasar por `pinMode()` o `digitalWrite()`. Sin embargo, el programa
completo todavía se construye con:

```ini
framework = arduino
```

Por tanto:

```text
GPIO directo ≠ firmware completamente independiente de Arduino
```

La migración incremental permite cambiar y validar una frontera cada vez.

---

## 3. Del pin del Nano al puerto del microcontrolador

### 3.1 Dos sistemas de nombres

El número impreso en una placa Nano no siempre coincide con la posición del bit
en un puerto AVR. La interfaz histórica conserva números compatibles con
Arduino porque `config.h` ya los utiliza.

| Identificador HAL/Nano | Puerto AVR | Posición |
| ---: | --- | ---: |
| 0–7 | `PORTD` | 0–7 |
| 8–13 | `PORTB` | 0–5 |
| 14–19 / A0–A5 | `PORTC` | 0–5 |

Ejemplos:

```text
pin 2  → PD2 → bit 2 de DDRD, PORTD y PIND
pin 8  → PB0 → bit 0 de DDRB, PORTB y PINB
pin 13 → PB5 → bit 5 de DDRB, PORTB y PINB
pin 14 → PC0 → bit 0 de DDRC, PORTC y PINC
pin 19 → PC5 → bit 5 de DDRC, PORTC y PINC
```

### 3.2 Pines que usa el proyecto

| Función | Pin | Puerto y bit |
| --- | ---: | --- |
| HX711 `DOUT` | 2 | PD2 |
| HX711 `PD_SCK` | 3 | PD3 |
| Pulsador de tara | 4 | PD4 |
| LED bajo | 5 | PD5 |
| LED medio | 6 | PD6 |
| LED alto | 7 | PD7 |
| Pulsador de calibración | 8 | PB0 |

Aunque el montaje solo necesita siete pines, el backend implementa todo el
rango digital estándar 0–19. Esto mantiene coherente la interfaz y evita una
tabla limitada a la configuración actual.

### 3.3 Por qué no aparecen A6 y A7

En el encapsulado utilizado por el Nano, A6 y A7 son entradas analógicas sin el
driver digital GPIO equivalente a A0–A5. No forman parte de los puertos digitales
que este backend admite. Un identificador mayor que 19 se considera inválido.

---

## 4. Los tres registros de cada puerto

Para cada puerto `x`, el ATmega328P expone tres registros de ocho bits:

La referencia primaria para este comportamiento es el
[datasheet del ATmega328P publicado por Microchip](https://ww1.microchip.com/downloads/en/DeviceDoc/Atmel-7810-Automotive-Microcontrollers-ATmega328P_Datasheet.pdf),
especialmente el capítulo dedicado a los puertos de E/S.

| Registro | Papel principal |
| --- | --- |
| `DDRx` | Selecciona entrada (`0`) o salida (`1`) por bit |
| `PORTx` | Latch de salida o control del pull-up, según `DDRx` |
| `PINx` | Refleja el nivel lógico observado físicamente en el pin |

La letra se sustituye por B, C o D. Por ejemplo, el pin PD4 utiliza `DDRD`,
`PORTD` y `PIND`, siempre con la máscara del bit 4.

### 4.1 `DDRx`: dirección

```text
DDRx bit = 0 → entrada
DDRx bit = 1 → salida
```

`DDR` significa Data Direction Register. Cambiar un bit no debería alterar la
dirección de los otros siete pines del mismo puerto.

### 4.2 `PORTx`: dos significados relacionados

Si el pin es salida, su bit en `PORTx` controla el latch de salida:

```text
DDRx = 1, PORTx = 0 → salida LOW
DDRx = 1, PORTx = 1 → salida HIGH
```

Si el pin es entrada, el mismo bit gobierna el pull-up interno:

```text
DDRx = 0, PORTx = 0 → entrada sin pull-up
DDRx = 0, PORTx = 1 → entrada con pull-up
```

Por eso configurar una entrada requiere decidir dos bits, no solo borrar DDR.

### 4.3 `PINx`: nivel observado

La lectura se hace desde `PINx`:

```c
(*mapping.input_register & mapping.bit_mask) != 0U
```

Leer `PORTx` respondería qué se guardó en el latch, no necesariamente qué nivel
existe en la patilla. La distinción importa en entradas y también cuando una
salida sufre una carga o condición eléctrica anómala.

### 4.4 Escribir `PINx` no forma parte de este backend

En AVR, escribir unos en determinados bits de `PINx` puede conmutar el latch de
salida. Esa característica no se usa aquí. `PINx` se trata exclusivamente como
fuente de lectura para que el contrato sea claro.

---

## 5. Máscaras de bits

### 5.1 Construir una máscara one-hot

La expresión histórica es:

```c
(uint8_t)(1U << bit_position)
```

`1U` tiene un solo bit activo. Desplazarlo produce:

| Posición | Binario | Hexadecimal |
| ---: | --- | ---: |
| 0 | `0000 0001` | `0x01` |
| 2 | `0000 0100` | `0x04` |
| 5 | `0010 0000` | `0x20` |
| 7 | `1000 0000` | `0x80` |

El sufijo `U` hace que el literal sea no signado. El cast final documenta que la
máscara se almacenará en ocho bits.

### 5.2 Poner un bit a uno

```c
register_value |= mask;
```

El OR conserva los bits que ya estaban a uno y activa el bit de la máscara.

### 5.3 Borrar un bit

```c
register_value &= (uint8_t)~mask;
```

`~mask` invierte los bits. El objetivo queda a cero y todos los demás a uno;
AND conserva los demás y borra únicamente el objetivo.

### 5.4 Consultar un bit

```c
(register_value & mask) != 0U
```

AND elimina los bits ajenos. La comparación normaliza el resultado a `bool`:
`false` si el objetivo era cero y `true` si era uno.

### 5.5 Por qué se valida antes de desplazar

No se calcula `1U << pin` para cualquier valor recibido. Primero se determina
un rango válido y se obtiene una posición entre 0 y 7. Esto evita shifts fuera
del ancho útil y separa correctamente número de placa y posición de puerto.

---

## 6. La estructura de traducción

El tipo privado es:

```c
typedef struct
{
    volatile uint8_t *direction_register;
    volatile uint8_t *output_register;
    volatile uint8_t *input_register;
    uint8_t bit_mask;
    bool valid;
} avr_gpio_pin_mapping_t;
```

Una traducción válida contiene todo lo necesario para operar un pin. Una
traducción inválida contiene punteros nulos, máscara cero y `valid = false`.

### 6.1 Por qué se devuelven tres punteros

Los tres registros pertenecen al mismo puerto y comparten posición de bit. Si
se devolviera solo una enumeración, cada operación tendría que repetir un
`switch`. La estructura centraliza la decisión una vez por llamada.

### 6.2 Dirección frente a valor

Para `DDRD`:

```c
&DDRD  /* dirección del registro */
DDRD   /* valor leído o destino de escritura */
```

Después de guardar `&DDRD` en `direction_register`:

```c
mapping.direction_register   /* dirección */
*mapping.direction_register  /* byte del registro */
```

El asterisco de la declaración forma parte del tipo puntero. El asterisco de la
expresión desreferencia ese puntero.

### 6.3 Qué califica `volatile`

```c
volatile uint8_t *direction_register;
```

Se interpreta como puntero a un `uint8_t volatile`. El compilador debe emitir
los accesos al objeto apuntado y no sustituir una lectura nueva por una copia
antigua. Esto es necesario para registros de hardware.

`volatile` no significa:

- acceso atómico;
- exclusión mutua;
- barrera completa entre hilos;
- comprobación de que el puntero sea válido;
- protección frente a una interrupción.

### 6.4 Inicializadores designados

La construcción:

```c
const avr_gpio_pin_mapping_t mapping =
{
    .direction_register = &DDRD,
    .output_register = &PORTD,
    .input_register = &PIND,
    .bit_mask = 0x04U,
    .valid = true
};
```

asocia nombre y valor de forma explícita. El `const` impide modificar esa copia
local después de crearla; no vuelve constantes los registros apuntados.

---

## 7. Traducción de rangos

La función privada prueba tres regiones:

```text
0..7   → D, bit = pin
8..13  → B, bit = pin - 8
14..19 → C, bit = pin - 14
resto  → inválido
```

### 7.1 Ejemplo con el pin 3

```text
3 <= 7
→ DDRD, PORTD, PIND
→ bit_position = 3
→ mask = 0000 1000
```

### 7.2 Ejemplo con el pin 10

```text
8 <= 10 <= 13
→ DDRB, PORTB, PINB
→ bit_position = 10 - 8 = 2
→ mask = 0000 0100
```

### 7.3 Ejemplo con el pin 18

```text
14 <= 18 <= 19
→ DDRC, PORTC, PINC
→ bit_position = 18 - 14 = 4
→ mask = 0001 0000
```

### 7.4 Ejemplo con el pin 20

No coincide con ningún rango. Se devuelve `valid = false` antes de acceder a
registros. Las funciones `void` no hacen nada y la lectura devuelve `false`.

---

## 8. `static inline` en las ayudas privadas

Las tres funciones de construcción y traducción están declaradas como:

```c
static inline
```

`static`, usado a nivel de archivo, concede linkage interno. El nombre solo
pertenece a `hal_gpio_avr.c` y no forma parte de la API.

`inline` permite al compilador reemplazar una llamada por el cuerpo cuando lo
considere adecuado. No obliga a hacerlo y no cambia el resultado observable.
La razón de corrección es la función; el inlining es una decisión de código
generado.

Devolver la estructura por valor tampoco implica necesariamente una copia cara.
El optimizador puede mantener sus campos en registros o integrar por completo
la traducción.

---

## 9. Configuración de cada modo

La tabla completa para el bit objetivo es:

| Operación HAL | `DDRx` | `PORTx` | Resultado |
| --- | ---: | ---: | --- |
| Entrada | 0 | 0 | Alta impedancia, sin pull-up |
| Entrada pull-up | 0 | 1 | Entrada con pull-up interno |
| Salida | 1 | se conserva | Usa el latch previo |

### 9.1 Entrada sin pull-up

```c
*direction_register &= (uint8_t)~mask;
*output_register &= (uint8_t)~mask;
```

Borrar solo DDR no sería suficiente: si PORT estaba a uno, el pull-up seguiría
habilitado.

### 9.2 Entrada con pull-up

```c
*direction_register &= (uint8_t)~mask;
*output_register |= mask;
```

Es el modo usado por los pulsadores. En reposo el pin se lee alto y al pulsar se
conecta a masa, por lo que la lógica física es activa-baja.

### 9.3 Salida

```c
*direction_register |= mask;
```

La función histórica no cambia el latch. El llamador establece el nivel por
separado con `hal_gpio_write()`.

Esto conserva una política sencilla, pero obliga a pensar en el estado previo:
si un diseño necesitase evitar cualquier pulso transitorio al habilitar una
carga, podría fijar primero el latch seguro y después activar DDR. `v0.8` no
añade esa política a la interfaz.

---

## 10. Lectura y escritura

### 10.1 Leer

```c
return ((*input_register & bit_mask) != 0U);
```

La función devuelve nivel eléctrico lógico. No conoce si el pulsador es
activo-bajo ni si un LED se activa con HIGH o LOW. Esa interpretación pertenece
al módulo consumidor y a su configuración.

### 10.2 Escribir HIGH

```c
*output_register |= bit_mask;
```

### 10.3 Escribir LOW

```c
*output_register &= (uint8_t)~bit_mask;
```

Ambas expresiones conservan los bits de los otros pines del puerto. Asignar
directamente `PORTD = mask` destruiría el estado de todos los demás bits.

### 10.4 Escribir sobre un pin configurado como entrada

La HAL presupone un uso coherente por parte del consumidor. En el hardware, una
escritura sobre `PORTx` con `DDRx = 0` cambia el pull-up, no genera una salida.
El backend no mantiene un mapa de modos ni devuelve error por esa secuencia.

---

## 11. Read-modify-write

Una expresión compacta como:

```c
*register_pointer |= bit_mask;
```

representa conceptualmente:

1. Leer el byte completo.
2. Modificar un bit en la CPU.
3. Escribir el byte completo.

Si una interrupción modifica otro bit del mismo registro entre los pasos 1 y 3,
la escritura final podría restaurar el valor antiguo de ese otro bit y perder
su cambio.

### 11.1 Por qué `volatile` no basta

`volatile` obliga a que la lectura y la escritura ocurran. No convierte sus tres
pasos en una transacción indivisible. Incluso hacer más accesos visibles no
resuelve una carrera.

### 11.2 Protección usada por el proyecto

```c
const hal_critical_state_t previous_state = hal_critical_enter();

/* read-modify-write */

hal_critical_exit(previous_state);
```

La HAL crítica guarda `SREG`, ejecuta `cli()` y después restaura la fotografía
previa. Durante ese intervalo ninguna ISR del micro puede intercalar otra
actualización.

### 11.3 Por qué no se usa siempre `cli(); ...; sei();`

Si las interrupciones ya estaban deshabilitadas antes de entrar, ejecutar
`sei()` al salir alteraría el estado del llamador. Restaurar `SREG` permite
anidar regiones:

```text
exterior entra con I=1 → guarda 1 → deshabilita
interior entra con I=0 → guarda 0 → mantiene deshabilitadas
interior sale → restaura 0
exterior sale → restaura 1
```

### 11.4 Lectura de `PINx`

La lectura no modifica el registro y no se protege con una región crítica. Un
nivel externo puede cambiar inmediatamente después de leerlo, pero bloquear
interrupciones no inmoviliza el mundo eléctrico. La función entrega una muestra.

### 11.5 Coste y criterio

Las regiones críticas son breves, pero no gratuitas: aumentan la latencia de
interrupción. El diseño las limita a actualizaciones de DDR y PORT. El objetivo
es preservar registros compartidos, no envolver toda la aplicación.

---

## 12. Manejo de pines inválidos

La interfaz pública no devuelve un código de estado para configurar o escribir.
El backend adopta una política segura:

| Operación | Pin inválido |
| --- | --- |
| Configurar entrada | No hace nada |
| Configurar pull-up | No hace nada |
| Configurar salida | No hace nada |
| Escribir | No hace nada |
| Leer | Devuelve `false` |

La comprobación `mapping.valid` ocurre antes de desreferenciar los punteros. Los
punteros nulos de la traducción inválida son un valor centinela adicional, pero
la seguridad depende de respetar la bandera.

### 12.1 Ventaja

Un identificador corrupto no escribe una dirección arbitraria ni genera un
shift incontrolado.

### 12.2 Limitación

El llamador no recibe diagnóstico. `false` puede significar tanto LOW real como
pin no soportado. Cambiar esto exigiría ampliar el contrato, por ejemplo con un
código de estado y un parámetro de salida. La etapa conserva la API de `v0.6`.

---

## 13. Selección del backend con PlatformIO

En el entorno de producto aparece:

```ini
build_src_filter =
    +<*>
    -<hal_gpio_arduino.cpp>
```

La primera regla incluye todas las fuentes. La segunda excluye el backend
Arduino. `hal_gpio_avr.c` queda incluido automáticamente.

### 13.1 Desarrollo aislado

Antes de activarlo, un commit intermedio excluyó temporalmente el backend AVR.
Eso permitió añadir y revisar el archivo sin introducir todavía sus símbolos en
el firmware de producto. El commit de selección invirtió qué backend quedaba
fuera.

### 13.2 Por qué no se compilan ambos

Los dos archivos definen:

```text
hal_gpio_configure_input
hal_gpio_configure_input_pullup
hal_gpio_configure_output
hal_gpio_read
hal_gpio_write
```

Si se enlazaran juntos, el linker encontraría definiciones múltiples. Conservar
un backend como referencia no significa activarlo.

### 13.3 `default_envs`

```ini
[platformio]
default_envs = nanoatmega328new
```

Hace que `pio run` sin selección construya el firmware del Nano, no todos los
entornos native. No modifica qué ocurre al pedir expresamente `pio test -e ...`.

---

## 14. C, C++ y nombres enlazables

`hal_gpio_avr.c` se compila como C. Sus consumidores incluyen módulos C y C++.
La cabecera protege las declaraciones con:

```c
#ifdef __cplusplus
extern "C" {
#endif
```

Cuando la cabecera la procesa C++, `extern "C"` evita el name mangling de esas
funciones. Cuando la procesa C, el preprocesador omite esa sintaxis. Así el
símbolo definido por el archivo C coincide con el que solicita el archivo C++.

Esta es una frontera de lenguaje, no una conversión de implementación: el
backend sigue siendo C y la aplicación puede seguir siendo C++ procedural.

---

## 15. Qué prueban los tests nativos

Las cuatro suites de `v0.7` continúan sin cambios y pasan 56 casos:

| Suite | Casos | Código real bajo prueba |
| --- | ---: | --- |
| Botón | 10 | `button.cpp` |
| HX711 | 18 | `hx711_driver.c` |
| Nivel | 14 | `level_indicator.cpp` |
| Operaciones | 14 | `operation_indicator.cpp` |

Estos tests enlazan fakes. No ejecutan `hal_gpio_avr.c`, porque un programa del
PC no posee `DDRB`, `PORTD` ni el hardware del ATmega328P.

### 15.1 Qué sí aportan en esta migración

Demuestran que la lógica situada por encima del contrato sigue cumpliendo sus
reglas. Si cambiar el backend obligara a modificar esa lógica y rompiera una
suite, la regresión aparecería rápidamente.

### 15.2 Qué no aportan

No comprueban:

- que la tabla pin-puerto sea correcta en silicio;
- que los registros elegidos correspondan al Nano;
- que el compilador AVR genere el código esperado;
- que el pull-up funcione eléctricamente;
- que el HX711 cambie `DOUT` de verdad;
- que los LED estén cableados a los pines esperados.

La ausencia de un test nativo específico para el mapping es una limitación del
hito histórico, no una prueba de que el backend sea intrínsecamente
incomprobable.

---

## 16. Tres planos de validación

### 16.1 Regresión nativa

Resultado registrado:

```text
56 native tests passed
```

Protege lógica portable por encima de la HAL.

### 16.2 Build para Nano

```text
Nano firmware build passed
```

Comprueba que la toolchain AVR puede compilar y enlazar la combinación real de
fuentes. Detecta cabeceras inexistentes, símbolos duplicados o ausentes y
errores de tipos específicos del target. No ejecuta el firmware.

### 16.3 Prueba física

El registro histórico verifica:

- inicialización y lecturas del HX711;
- pulsadores, pull-ups, debounce, pulsación corta y larga;
- tres LED y aviso de nivel muy bajo;
- patrones de tara, calibración, éxito y error;
- flujo completo de calibración;
- carga de la calibración guardada.

Esta prueba recorre el backend con registros y señales reales. Sigue sin ser una
medición exhaustiva de timing eléctrico ni una prueba dedicada de cada pin 0–19.

---

## 17. Uso de memoria

Los resultados documentados son:

| Backend | SRAM estática | Flash |
| --- | ---: | ---: |
| Arduino GPIO | 744 bytes | 12 406 bytes |
| AVR directo | 744 bytes | 12 450 bytes |
| Diferencia | 0 bytes | +44 bytes |

### 17.1 Por qué directo no implica siempre más pequeño

Eliminar una llamada de alto nivel no garantiza reducir el binario. Influyen:

- qué funciones Arduino ya estaban enlazadas por otros módulos;
- inlining y optimización;
- estructura genérica de mapping;
- regiones críticas añadidas;
- deduplicación de código por el linker.

El objetivo principal de `v0.8` es controlar la implementación y eliminar la
dependencia GPIO, no ganar automáticamente cada byte.

### 17.2 Por qué la SRAM permanece igual

El mapping se crea como dato local y no añade buffers globales persistentes. Los
punteros y la estructura no implican necesariamente reservar una tabla global
en SRAM. El resultado final confirma 744 bytes en ambos builds.

---

## 18. El commit de finales de línea

`43533e3` no cambia el comportamiento del firmware. Amplía `.gitattributes`
para fijar LF en texto, conservar CRLF en scripts de Windows y marcar formatos
binarios.

Este commit aparece dentro de la etapa porque forma parte del historial real.
No debe inventarse una explicación funcional para él. Su valor es de
reproducibilidad:

- evita diffs completos por LF/CRLF;
- reduce ruido entre Windows y Linux;
- impide tratar ZIP e imágenes como texto;
- hace más fiables las revisiones posteriores.

La unidad pedagógica incluye también decisiones de ingeniería de repositorio
cuando afectaron al desarrollo real.

---

## 19. Errores frecuentes al leer el backend

### 19.1 Confundir pin con máscara

El pin 10 no usa `1U << 10`. Primero se traduce a PB2 y después se calcula
`1U << 2`.

### 19.2 Confundir `PORTx` con `PINx`

`PORTx` es latch/control de pull-up. `PINx` proporciona la lectura física.

### 19.3 Creer que `volatile` protege interrupciones

Hace visibles los accesos al compilador, pero no impide intercalados.

### 19.4 Asignar el registro completo

```c
PORTD = mask;
```

puede borrar los LED, el reloj del HX711 u otros bits del mismo puerto. El
backend usa OR o AND con máscara.

### 19.5 Activar ambos backends

Conservar dos implementaciones en el árbol exige que el build seleccione una.

### 19.6 Considerar finalizada la migración bare metal

Tiempo, consola, EEPROM y entry point continúan dependiendo de Arduino en
`v0.8`.

### 19.7 Interpretar un pin inválido como LOW confirmado

La lectura devuelve `false` en ambos casos. La API histórica no los distingue.

---

## 20. Diagnóstico razonado

### Síntoma: todos los pulsadores parecen pulsados

Comprobar:

1. Que DDR sea cero para esos pines.
2. Que PORT sea uno y habilite el pull-up.
3. Que el módulo interprete LOW como pulsado.
4. Que pin 4 se traduzca a PD4 y pin 8 a PB0.

### Síntoma: un LED funciona pero otro cambia también

Sospechar una escritura del registro completo o una máscara incorrecta. Revisar
que se use OR/AND y que la resta del rango B o C produzca el bit esperado.

### Síntoma: el linker informa de definiciones múltiples

Inspeccionar `build_src_filter`. Es probable que se compilen
`hal_gpio_arduino.cpp` y `hal_gpio_avr.c` simultáneamente.

### Síntoma: referencias indefinidas a `hal_gpio_*`

Puede no haberse incluido ningún backend, o puede existir una incompatibilidad
de linkage C/C++.

### Síntoma: native falla al incluir `<avr/io.h>`

Un test del host está compilando por error el backend físico. La suite debe
seleccionar el módulo real bajo prueba y aportar su fake.

### Síntoma: cambios esporádicos en otros pines

Revisar operaciones read-modify-write y regiones críticas. También comprobar si
otra parte escribe directamente el mismo PORT sin respetar la HAL.

---

## 21. Decisiones alternativas

### 21.1 `switch` dentro de cada función

Cada operación podría contener un gran `switch(pin)`. Evitaría punteros a
registros, pero repetiría el mapa cinco veces y aumentaría el riesgo de
inconsistencias.

### 21.2 Tabla constante de mappings

Una tabla de 20 entradas permitiría indexar directamente. Habría que estudiar
dónde se almacena, cómo se representan direcciones de E/S y qué coste tiene en
flash/SRAM en AVR. `v0.8` prefiere cálculo por rangos.

### 21.3 API con puerto y bit

La HAL podría recibir `(port, bit)` en vez de números Nano. Haría explícito el
hardware, pero filtraría detalles AVR hacia `config.h` y reduciría portabilidad.

### 21.4 Macros o plantillas por pin constante

Podrían favorecer instrucciones muy compactas, pero complicarían el contrato,
el enlace C/C++ y el uso con identificadores almacenados en estructuras.

### 21.5 Devolver errores

Una API con códigos de estado distinguiría pin inválido de LOW. Sería más
expresiva, pero obligaría a migrar todos los consumidores. La etapa prioriza
preservar el contrato ya probado.

---

## 22. Limitaciones de `v0.8`

El resultado es correcto para su hito, pero no pretende resolver todo:

- solo soporta el mapeo digital del Nano/ATmega328P;
- A6 y A7 no son GPIO digitales;
- no ofrece PWM ni entradas analógicas;
- no configura interrupciones de pin change;
- no devuelve errores de pin;
- no conserva un modelo de modo por pin;
- no prueba automáticamente los registros AVR en native;
- mantiene Arduino para tiempo, consola, EEPROM y entry point;
- no añade una prueba física dedicada de `power_down()`/`power_up()`.

La última deuda merece precisión: desde `v0.7` las funciones de potencia del
driver sí tienen tests automáticos con un fake. Lo pendiente sigue siendo una
comprobación física dedicada sobre el HX711 real.

---

## 23. Recorrido completo de dos operaciones

### 23.1 Pulsador de tara

Inicialización:

```text
button_init(pin 4)
→ hal_gpio_configure_input_pullup(4)
→ mapping: DDRD / PORTD / PIND / 0001 0000
→ DDRD bit 4 = 0
→ PORTD bit 4 = 1
```

Lectura:

```text
button_was_pressed()
→ hal_gpio_read(4)
→ PIND & 0001 0000
→ true en reposo, false al conectar el botón a GND
→ button.cpp aplica lógica activa-baja y debounce
```

### 23.2 LED medio

Inicialización y escritura:

```text
indicator_leds_init(pin 6)
→ hal_gpio_configure_output(6)
→ mapping: DDRD / PORTD / PIND / 0100 0000
→ DDRD bit 6 = 1

indicator_leds_set(...)
→ hal_gpio_write(6, true)
→ PORTD |= 0100 0000
```

El backend manipula un nivel; el indicador decide qué estado del producto debe
encender ese LED.

---

## 24. Prácticas recomendadas

### Práctica A — Traducir a mano

Para los pines 0, 7, 8, 13, 14 y 19, anota puerto, bit y máscara hexadecimal.
Comprueba el resultado en la tabla del Nano.

### Práctica B — Simular registros en papel

Parte de:

```text
DDRD  = 1010 0001
PORTD = 0011 1000
```

Aplica cada operación para el pin 5 sin tocar los demás bits.

### Práctica C — Provocar un backend duplicado

En una copia temporal, elimina la exclusión de `hal_gpio_arduino.cpp` y observa
el diagnóstico del linker. Después restaura la configuración.

### Práctica D — Inspeccionar el preprocesado

Localiza cómo `<avr/io.h>` convierte nombres como `DDRD` en accesos a direcciones
de E/S para el ATmega328P. Distingue la macro visible en C del registro físico.

### Práctica E — Diseñar tests del mapping

Sin modificar todavía producción, propone una frontera que permita verificar
los 20 identificadores y los pines inválidos en el host. Explica qué perdería o
ganaría frente a probar el archivo AVR con registros simulados.

---

## 25. Criterio de terminado histórico

La etapa queda cerrada porque:

- existe un backend C directo para AVR;
- se traducen de forma segura los pines 0–19;
- DDR, pull-up, lectura y escritura usan registros correctos;
- las actualizaciones preservan bits ajenos;
- las operaciones read-modify-write usan regiones críticas;
- el backend Arduino sigue disponible como referencia;
- PlatformIO selecciona una sola implementación;
- pasan 56 tests nativos;
- compila el firmware del Nano;
- la cadena GPIO se valida físicamente;
- se registran 744 bytes de RAM y 12 450 bytes de flash;
- ningún consumidor de GPIO necesita cambiar.

La ausencia de cambios en botón, LED, HX711, báscula y aplicación es una prueba
arquitectónica importante: la frontera creada en `v0.6` soportó el reemplazo
para el que fue diseñada.

---

## 26. Relación con la siguiente lección

Después de GPIO, aún queda este camino temporal:

```text
módulos → hal_time.h → hal_time_arduino.cpp → millis()/delayMicroseconds()
```

La Lección 10 comenzará en:

```text
6dfefc6 — docs: define AVR timebase strategy
```

y estudiará `v0.9-avr-timebase`. Allí aparecerán Timer1, interrupciones, un
contador de milisegundos compartido con una ISR, lecturas atómicas y una espera
de microsegundos sin usar la implementación temporal de Arduino.

Antes de avanzar conviene poder reconstruir sin mirar:

```text
pin HAL
→ rango Nano
→ puerto y posición
→ máscara
→ DDRx / PORTx / PINx
→ operación protegida cuando corresponde
```
