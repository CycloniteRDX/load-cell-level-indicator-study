# Lección 07 — Hardware Abstraction Layer

## Referencia histórica

Esta lección estudia la evolución real comprendida entre:

```text
v0.5-custom-hx711-driver
```

y:

```text
v0.6-project-hal
```

La referencia anterior exacta es:

```text
1db15cf6164c47b1c4d7a6f53b9a6f66b25849a4
```

La primera modificación de la etapa es:

```text
7f837ba7b68a05a633c9c93d0605625ce6bb54f8
```

La referencia final exacta es:

```text
d9076b47a251df0266a9e2e2ccee900773132030
```

El tag anotado `v0.6-project-hal` tiene como objeto:

```text
7dcbce548ac51ad99f57212bb06c1be6f43211a1
```

y apunta al commit final indicado arriba.

Hasta `v0.5`, el driver del HX711 ya era nuestro, pero su adaptador de
plataforma seguía llamando directamente a Arduino y AVR. Otros módulos también
usaban `pinMode()`, `digitalRead()`, `digitalWrite()` y `millis()`.

`v0.6` responde a esta pregunta:

```text
¿cómo hacemos que la lógica del proyecto pida operaciones de hardware sin
conocer todavía la implementación concreta de Arduino o del ATmega328P?
```

La respuesta se construye en diez commits:

| Orden | Commit | Papel en la etapa |
| ---: | --- | --- |
| 1 | `7f837ba` | Define alcance, interfaces, backends y validación |
| 2 | `5a4d3c1` | Añade la HAL de GPIO y su backend Arduino |
| 3 | `b0c690f` | Añade tiempo, regiones críticas y sus backends |
| 4 | `7e6b19d` | Conecta el adaptador HX711 con la HAL del proyecto |
| 5 | `99de459` | Migra la capa física de los LED a GPIO HAL |
| 6 | `d7d02fe` | Migra pulsadores a GPIO y tiempo HAL |
| 7 | `5d9c3f8` | Migra los dos indicadores al tiempo HAL |
| 8 | `c9aa4e5` | Migra la impresión periódica de la aplicación |
| 9 | `879c535` | Alinea tipos temporales y tipos de pin |
| 10 | `d9076b4` | Registra compilación, prueba física y limitaciones |

La idea arquitectónica fundamental es:

```text
antes de v0.6

módulo de proyecto
→ función Arduino o registro AVR
→ hardware

después de v0.6

módulo de proyecto
→ interfaz HAL
→ backend Arduino o AVR
→ hardware
```

El comportamiento visible no pretende cambiar. Cambia la dirección y la
concentración de las dependencias.

## Archivos de la lección

- `README.md`: explicación histórica, arquitectónica y técnica.
- `annotated-source/`: copia didáctica completa del firmware de
  `v0.6-project-hal`.
- `exercises.md`: ejercicios graduados.
- `solutions.md`: soluciones razonadas.

La fuente anotada conserva las mismas declaraciones, sentencias ejecutables y
configuración activa que el tag. Los comentarios didácticos no pertenecen al
firmware de producción.

---

## 1. Objetivos de aprendizaje

Al terminar esta lección deberíamos poder explicar:

1. Qué problema resuelve una HAL y qué problemas no resuelve.
2. Por qué una HAL no elimina automáticamente Arduino.
3. Qué diferencia existe entre interfaz, implementación y backend.
4. Qué diferencia existe entre driver, adaptador y HAL.
5. Por qué la dirección de dependencias importa.
6. Por qué el primer commit vuelve a ser documentación.
7. Por qué la HAL se limita a GPIO, tiempo y regiones críticas.
8. Por qué una HAL específica del proyecto puede ser mejor que una enorme.
9. Qué garantiza un contrato y qué deja deliberadamente sin especificar.
10. Cómo `hal_gpio_pin_t` aporta significado sin crear un tipo nominal nuevo.
11. Cómo se traducen `bool`, `HIGH` y `LOW` en el backend.
12. Qué diferencia existe entre nivel eléctrico y estado lógico de un botón.
13. Por qué el módulo de pulsadores deja de mencionar `LOW`.
14. Por qué `hal_time_millis()` devuelve `uint32_t`.
15. Cómo se conserva el comportamiento correcto durante rollover.
16. Por qué `hal_time_delay_us()` sigue siendo bloqueante.
17. Qué es una región crítica.
18. Por qué hay que restaurar el estado anterior de interrupciones.
19. Qué papel cumplen `uintptr_t`, cast y tipo opaco.
20. Por qué el backend crítico es AVR y no Arduino.
21. Por qué las cabeceras públicas no incluyen cabeceras de plataforma.
22. Cómo se mantiene compatibilidad entre C y C++.
23. Por qué el backend Arduino se compila como C++.
24. Para qué existe todavía `hx711_platform.c` si ya existe una HAL.
25. Qué módulos se migran y cuáles permanecen iguales.
26. Qué dependencias Arduino siguen presentes y por qué.
27. Por qué `framework = arduino` no se elimina en este hito.
28. Cómo se podrá sustituir un backend sin reescribir consumidores.
29. Qué significa probar una migración sin regresiones.
30. Qué no demuestran las pruebas físicas registradas.
31. Por qué la deuda de `power_down()`/`power_up()` sigue abierta.
32. Cómo prepara esta etapa las pruebas nativas de `v0.7`.

---

## 2. El problema: dependencias dispersas

### 2.1 Poseer un driver no basta

En `v0.5`, `hx711_driver.c` ya no dependía de Bogde. Sin embargo, el proyecto
contenía esta implementación:

```text
hx711_driver.c
→ hx711_platform_arduino.cpp
→ Arduino + AVR
→ HX711
```

El adaptador llamaba a:

- `pinMode()`.
- `digitalRead()`.
- `digitalWrite()`.
- `millis()`.
- `delayMicroseconds()`.
- `cli()`.
- `SREG`.

Además:

- `indicator_leds.cpp` usaba GPIO Arduino.
- `button.cpp` usaba GPIO y tiempo Arduino.
- `level_indicator.cpp` usaba `millis()`.
- `operation_indicator.cpp` usaba `millis()`.
- `app.cpp` usaba `millis()` para la salida periódica.

Si quisiéramos pasar a registros AVR, habría que editar muchos consumidores.
Si después quisiéramos portar a STM32, habría que volver a editarlos.

### 2.2 La dependencia correcta debe apuntar hacia abajo

Una capa superior expresa una necesidad. Una capa inferior decide cómo
satisfacerla:

```text
button
→ necesita leer un nivel y observar el tiempo

hal_gpio + hal_time
→ publican esas operaciones

backend Arduino
→ las implementa temporalmente
```

El sentido contrario sería problemático:

```text
HAL
→ conoce el botón de tara
→ conoce la calibración
→ conoce los umbrales
```

Eso convertiría la HAL en otra aplicación acoplada, no en una frontera de
hardware.

### 2.3 Una HAL es una costura de sustitución

La HAL crea un punto donde se puede cambiar la implementación:

```text
                        ┌→ backend Arduino
módulo → interfaz HAL ──┼→ backend AVR futuro
                        └→ backend falso para tests
```

El consumidor no elige el backend en cada llamada. El sistema de build enlaza
una implementación que ofrece los símbolos declarados por la interfaz.

---

## 3. Qué es y qué no es una HAL

### 3.1 Definición útil para este proyecto

Una Hardware Abstraction Layer es un conjunto de contratos mediante los cuales
el software solicita operaciones relacionadas con hardware sin depender de la
API o los registros concretos que las implementan.

En `v0.6`, esas operaciones son:

```text
GPIO
→ configurar entrada
→ configurar entrada con pull-up
→ configurar salida
→ leer nivel
→ escribir nivel

tiempo
→ observar contador de milisegundos
→ esperar microsegundos

región crítica
→ guardar estado y deshabilitar interrupciones
→ restaurar estado
```

### 3.2 No es una traducción automática de todo el microcontrolador

La HAL inicial no contiene:

- ADC general.
- PWM.
- UART.
- EEPROM.
- configuración de timers.
- interrupciones GPIO.
- SPI o I²C.
- watchdog.
- modos de bajo consumo.

No se añadieron interfaces hipotéticas. Se extrajeron operaciones que el
firmware ya necesitaba.

### 3.3 No es el driver del HX711

El driver conoce el protocolo del HX711:

- disponibilidad activa-baja de `DOUT`;
- 24 pulsos de datos;
- pulsos adicionales de ganancia;
- extensión de signo;
- timeout;
- power-down y power-up.

La HAL solo conoce operaciones generales como leer un pin o esperar unos
microsegundos. Meter `hal_hx711_read_raw()` en la HAL mezclaría una abstracción
de hardware general con un dispositivo concreto.

### 3.4 No es sinónimo del framework Arduino

Arduino ofrece abstracciones de hardware, pero es una plataforma externa y
mucho más amplia. La HAL del proyecto es el contrato que controlamos nosotros.
En esta versión, Arduino queda detrás como implementación provisional.

---

## 4. Interfaz, backend y adaptador

### 4.1 Interfaz

Una cabecera como `hal_gpio.h` declara:

```c
bool hal_gpio_read(hal_gpio_pin_t pin);
```

Esto define:

- nombre de la función;
- tipos de los parámetros;
- tipo devuelto;
- linkage esperado;
- significado documentado.

No define qué registro ni qué función de framework se usa.

### 4.2 Backend

`hal_gpio_arduino.cpp` contiene la definición:

```cpp
extern "C" bool hal_gpio_read(hal_gpio_pin_t pin)
{
    return digitalRead(pin) == HIGH;
}
```

Este backend traduce del contrato del proyecto a Arduino.

Una versión futura podrá definir el mismo símbolo en `hal_gpio_avr.c` mediante
`DDRx`, `PORTx` y `PINx`.

### 4.3 Adaptador

`hx711_platform.c` no es un backend de hardware final. Une dos interfaces:

```text
interfaz particular esperada por hx711_driver.c
                  ↓
             adaptador
                  ↓
interfaz general ofrecida por la HAL del proyecto
```

Por ejemplo:

```c
bool hx711_platform_read_pin(uint8_t pin)
{
    return hal_gpio_read((hal_gpio_pin_t)pin);
}
```

El adaptador permite conservar:

- el driver ya validado;
- una API de plataforma interna y fácil de falsear;
- una HAL general sin nombres específicos del HX711.

### 4.4 Tabla de responsabilidades

| Pieza | Conoce HX711 | Conoce Arduino | Conoce AVR | Conoce gramos |
| --- | ---: | ---: | ---: | ---: |
| `hx711_driver.c` | Sí | No | No | No |
| `hx711_platform.c` | Solo su puerto | No | No | No |
| `hal_gpio.h` | No | No | No | No |
| `hal_gpio_arduino.cpp` | No | Sí | No de forma directa | No |
| `hal_critical_avr.c` | No | No | Sí | No |
| `scale.cpp` | Usa su driver | No directamente | No | Sí |
| `app.cpp` | No | Aún Serial y `F()` | No | Sí |

---

## 5. Diseñar antes de implementar

El commit `7f837ba` añade solo `docs/hal-design-notes.md`. Define:

- propósito;
- objetivos y no objetivos;
- responsabilidades;
- fronteras;
- interfaces propuestas;
- estructura de archivos;
- migración del HX711;
- módulos que se migrarán;
- dependencias que permanecerán;
- orden de commits;
- plan de pruebas;
- limitaciones;
- criterio de terminado.

El documento evita que «crear una HAL» signifique una reescritura ilimitada.
La restricción principal es:

```text
cambiar acceso al hardware
sin cambiar comportamiento de producto
```

Esto es especialmente importante en una refactorización: el éxito no consiste
en obtener una función nueva, sino en conservar las anteriores a través de una
arquitectura distinta.

---

## 6. HAL de GPIO

### 6.1 Contrato público

`hal_gpio.h` publica cinco operaciones:

```c
void hal_gpio_configure_input(hal_gpio_pin_t pin);
void hal_gpio_configure_input_pullup(hal_gpio_pin_t pin);
void hal_gpio_configure_output(hal_gpio_pin_t pin);
bool hal_gpio_read(hal_gpio_pin_t pin);
void hal_gpio_write(hal_gpio_pin_t pin, bool level);
```

La interfaz distingue la intención de los tres modos. No obliga a los
consumidores a conocer constantes como `INPUT`, `INPUT_PULLUP` u `OUTPUT`.

### 6.2 `hal_gpio_pin_t`

La definición es:

```c
typedef uint8_t hal_gpio_pin_t;
```

`typedef` crea un alias, no una clase de tipo completamente incompatible. Su
valor principal aquí es semántico:

```text
uint8_t
→ entero sin signo de 8 bits

hal_gpio_pin_t
→ identificador de pin entendido por la HAL
```

La representación de ocho bits funciona con los identificadores Arduino del
Nano. No garantiza que sirva sin cambios para cualquier plataforma futura.

### 6.3 Backend Arduino

La traducción es directa:

| Operación HAL | Implementación actual |
| --- | --- |
| configurar entrada | `pinMode(pin, INPUT)` |
| entrada con pull-up | `pinMode(pin, INPUT_PULLUP)` |
| configurar salida | `pinMode(pin, OUTPUT)` |
| leer | `digitalRead(pin) == HIGH` |
| escribir | `digitalWrite(pin, level ? HIGH : LOW)` |

`HIGH`, `LOW`, `INPUT` y `OUTPUT` no atraviesan la frontera pública. Se quedan
en el backend.

### 6.4 Nivel lógico frente a estado funcional

La HAL devuelve:

```text
true  → nivel eléctrico alto
false → nivel eléctrico bajo
```

No devuelve:

```text
true  → botón pulsado
false → botón liberado
```

Con `INPUT_PULLUP`, la interpretación funcional es inversa:

| Estado físico | Nivel | Resultado HAL | Interpretación en `button` |
| --- | --- | --- | --- |
| liberado | HIGH | `true` | no pulsado |
| pulsado | LOW | `false` | pulsado |

Por eso `button.cpp` pasa de:

```cpp
button->stable_state == LOW
```

a:

```cpp
!button->stable_state
```

La política activa-baja pertenece al módulo de botón, no a la HAL general.

---

## 7. HAL de tiempo

### 7.1 Contador de milisegundos

La interfaz declara:

```c
uint32_t hal_time_millis(void);
```

No promete una fecha ni una duración ilimitada. Devuelve una fotografía de un
contador modular.

Para medir tiempo transcurrido se conserva:

```c
elapsed = now - start;
```

con operandos `uint32_t`.

### 7.2 Rollover

Si el contador pasa por su máximo:

```text
start = 0xFFFFFFF0
now   = 0x00000018
```

la aritmética sin signo módulo \(2^{32}\) produce:

\[
\text{elapsed} = 0x28 = 40\ \text{ms}
\]

La HAL no elimina el rollover. Define un tipo para que los consumidores puedan
aplicar correctamente la técnica ya estudiada.

### 7.3 `uint32_t` frente a `unsigned long`

En AVR con la toolchain usada, `unsigned long` tiene 32 bits. En otras
plataformas C/C++ su anchura no tiene por qué ser la misma.

`uint32_t` expresa exactamente la intención del contrato. El commit `879c535`
alinea:

- tiempos de `button`;
- tiempos de `level_indicator`;
- tiempos de `operation_indicator`;
- impresión periódica de `app`;
- constantes temporales de `config.h`.

### 7.4 Espera en microsegundos

La interfaz también publica:

```c
void hal_time_delay_us(uint16_t microseconds);
```

El backend llama a `delayMicroseconds()`. La abstracción cambia quién conoce la
función Arduino; no transforma una espera bloqueante en una máquina de estados.

Es apropiada para pulsos muy cortos del HX711. No debería usarse para esperar
segundos dentro de la aplicación.

---

## 8. HAL de regiones críticas

### 8.1 Qué se protege

Durante la lectura del HX711, un pulso `PD_SCK` no debe permanecer HIGH más de
lo permitido por culpa de una interrupción larga. El driver necesita una
secuencia temporalmente protegida.

La interfaz es:

```c
hal_critical_state_t hal_critical_enter(void);
void hal_critical_exit(hal_critical_state_t previous_state);
```

### 8.2 Guardar antes de deshabilitar

El backend AVR hace:

```c
const uint8_t previous_state = SREG;
cli();
return (hal_critical_state_t)previous_state;
```

El orden importa. Si se leyese `SREG` después de `cli()`, la copia diría siempre
que las interrupciones estaban deshabilitadas y se perdería el estado previo.

### 8.3 Restaurar no es habilitar

Salir mediante `sei()` sería incorrecto en una llamada anidada:

```text
interrupciones ya deshabilitadas
→ entrar en la HAL
→ salir con sei()
→ interrupciones activadas accidentalmente
```

Restaurar `SREG` conserva la situación original.

### 8.4 Tipo opaco

La interfaz define:

```c
typedef uintptr_t hal_critical_state_t;
```

Para el consumidor, el contenido significa únicamente:

```text
valor devuelto por enter
→ conservar sin interpretar
→ entregar a exit
```

En AVR transporta un byte de `SREG`. Una arquitectura ARM podría necesitar
otra representación sin cambiar la idea de la API.

### 8.5 Dependencia deliberadamente AVR

El archivo se llama `hal_critical_avr.c`. El sufijo no es un fracaso de la HAL:
explicita dónde vive la dependencia concreta. Lo portable es el contrato; cada
backend necesariamente conoce su plataforma.

---

## 9. Cabeceras portables y backends concretos

Las cabeceras públicas de la HAL incluyen solo cabeceras estándar:

```text
stdbool.h
stdint.h
```

No incluyen:

```text
Arduino.h
avr/io.h
avr/interrupt.h
```

Esas dependencias aparecen únicamente en:

```text
hal_gpio_arduino.cpp
hal_time_arduino.cpp
hal_critical_avr.c
```

Esto permite que un módulo compile contra el contrato sin instalar todas las
cabeceras de la plataforma. Será fundamental para las pruebas nativas.

---

## 10. C y C++ en la HAL

### 10.1 Cabeceras consumibles desde ambos lenguajes

Cada cabecera usa:

```c
#ifdef __cplusplus
extern "C" {
#endif
```

En C, `__cplusplus` no existe y el compilador ignora el bloque C++.

En C++, las declaraciones obtienen linkage C. Así las funciones pueden:

- ser llamadas desde `.c`;
- ser llamadas desde `.cpp`;
- estar implementadas en `.c`;
- estar implementadas en `.cpp` con el mismo símbolo enlazado.

### 10.2 Backend Arduino en C++

`Arduino.h` y sus funciones se consumen naturalmente desde una unidad `.cpp`.
Por eso las definiciones se escriben como:

```cpp
extern "C" void hal_gpio_configure_output(...)
```

El cuerpo sigue siendo C++. `extern "C"` no cambia el lenguaje del cuerpo;
cambia el linkage del símbolo.

### 10.3 Backend AVR en C

`hal_critical_avr.c` se compila directamente como C. La misma cabecera funciona
porque los marcadores C++ quedan excluidos.

La HAL permite una migración gradual, no obliga a convertir todo el proyecto a
un único lenguaje en un solo paso.

---

## 11. Migración del HX711

### 11.1 Antes

```text
hx711_driver.c
→ hx711_platform_arduino.cpp
→ Arduino + SREG/cli
```

El adaptador mezclaba:

- contrato interno del driver;
- API Arduino;
- detalle AVR.

### 11.2 Después

```text
hx711_driver.c
→ hx711_platform.c
→ hal_gpio / hal_time / hal_critical
→ backends
```

`hx711_platform.c` se compila como C y no incluye cabeceras concretas de la
plataforma.

### 11.3 Por qué no llamar a la HAL directamente desde el driver

Podría reescribirse `hx711_driver.c` para llamar a `hal_gpio_*`. No se hace por
tres razones:

1. El driver ya estaba validado y no necesitaba cambiar su lógica.
2. Su puerto particular facilita tests unitarios aislados.
3. El adaptador documenta explícitamente la traducción entre contratos.

La capa adicional es pequeña y tiene una responsabilidad clara.

### 11.4 Cast entre tipos de pin

El adaptador usa:

```c
(hal_gpio_pin_t)pin
```

En esta versión, ambos tipos se representan mediante `uint8_t`. El cast hace
visible la frontera semántica. No valida que un identificador sea físicamente
válido; solo convierte la representación.

### 11.5 Cast del estado crítico

También convierte:

```text
hal_critical_state_t
↔ hx711_platform_critical_state_t
```

Ambos son contenedores opacos. El adaptador no debe modificar el valor entre
la entrada y la salida.

---

## 12. Migración de los LED

`indicator_leds.cpp` es la capa física compartida. Antes incluía `Arduino.h` y
llamaba directamente a GPIO Arduino.

Después:

```cpp
hal_gpio_configure_output(LOW_LEVEL_LED_PIN);
hal_gpio_write(pin, led_on);
```

Los módulos superiores siguen enviando tres booleanos. No cambian:

- polaridad activa-alta;
- asignación de pines;
- representación LOW, MEDIUM y HIGH;
- parpadeo VERY_LOW;
- patrones de calibración;
- prioridad de los indicadores.

La refactorización sustituye el mecanismo físico, no la política visual.

---

## 13. Migración del botón

`button.cpp` pasa a depender de:

```text
button.h
hal_gpio.h
hal_time.h
```

Deja de incluir `Arduino.h`.

Las equivalencias son:

| Antes | Después |
| --- | --- |
| `pinMode(pin, INPUT_PULLUP)` | `hal_gpio_configure_input_pullup(pin)` |
| `digitalRead(pin)` | `hal_gpio_read(pin)` |
| `millis()` | `hal_time_millis()` |
| `state == LOW` | `!state` |
| `state != LOW` | `state` |

La última pareja no es un cambio de comportamiento. Sustituye una constante
Arduino por la interpretación booleana del contrato HAL.

Permanecen iguales:

- reinicio del temporizador ante una transición bruta;
- aceptación tras el intervalo de debounce;
- un evento por nueva pulsación estable;
- un evento de hold por pulsación;
- resta sin signo para tiempo transcurrido;
- uso de `nullptr` para proteger punteros inválidos.

---

## 14. Migración de los indicadores temporales

### 14.1 Indicador de nivel

`level_indicator.cpp` conserva:

- estados `UNKNOWN`, `VERY_LOW`, `LOW`, `MEDIUM`, `HIGH`;
- umbrales;
- histéresis;
- fase visual del parpadeo;
- periodo de 250 ms entre cambios.

Solo sustituye la fuente temporal:

```text
millis()
→ hal_time_millis()
```

### 14.2 Indicador de operaciones

`operation_indicator.cpp` conserva:

- modos persistentes;
- patrones de éxito y error;
- conteo de destellos;
- modo al que se regresa;
- actualización cooperativa.

También alinea sus variables con `uint32_t`.

### 14.3 Aplicación

`app.cpp` usa la HAL para decidir cuándo imprimir peso. Sin embargo, sigue
incluyendo `Arduino.h` porque aún utiliza:

- `Serial`;
- macro `F()`;
- `delay()` en el bucle fatal de inicialización;
- entorno Arduino que llama a `setup()` y `loop()`.

Que un archivo use una parte de la HAL no implica que ya sea completamente
portable.

---

## 15. Evolución commit a commit

### 15.1 `7f837ba` — Diseño

No cambia el binario. Fija qué se abstraerá y qué permanecerá.

### 15.2 `5a4d3c1` — GPIO

Añade interfaz y backend, pero todavía ningún consumidor. Es posible comprobar
primero que los símbolos nuevos compilan antes de migrar comportamiento.

### 15.3 `b0c690f` — Tiempo y región crítica

Añade dos contratos y dos backends. La región crítica ya es AVR; el tiempo
sigue siendo Arduino.

### 15.4 `7e6b19d` — HX711

Elimina `hx711_platform_arduino.cpp` y crea `hx711_platform.c`. El driver de
protocolo no cambia.

### 15.5 `99de459` — LED físicos

Concentra los accesos de salida digital detrás de la HAL.

### 15.6 `d7d02fe` — Pulsadores

Migra entrada, pull-up y tiempo. Explicita la semántica activa-baja mediante
booleanos.

### 15.7 `5d9c3f8` — Indicadores

Elimina las consultas directas a `millis()` de las dos máquinas visuales.

### 15.8 `c9aa4e5` — Aplicación

Migra la temporización de salida periódica, no la consola.

### 15.9 `879c535` — Tipos

Homogeneiza `uint32_t` y elimina casts de pin innecesarios allí donde la
configuración ya ofrece `uint8_t` compatible.

### 15.10 `d9076b4` — Validación

Registra arquitectura final, dependencias restantes y prueba física sin
regresiones observadas.

---

## 16. Árbol final de dependencias

La ruta del HX711 queda:

```text
app.cpp
→ scale.cpp
→ hx711_driver.c
→ hx711_platform.c
→ hal_gpio.h / hal_time.h / hal_critical.h
→ hal_gpio_arduino.cpp / hal_time_arduino.cpp / hal_critical_avr.c
→ Arduino Core / registros AVR
→ ATmega328P
→ HX711
```

La ruta del botón es más corta:

```text
app.cpp
→ button.cpp
→ hal_gpio + hal_time
→ backends
→ hardware
```

Una capa se usa cuando aporta una frontera real; no todos los caminos necesitan
el mismo número de niveles.

---

## 17. Qué sigue dependiendo directamente de Arduino

`v0.6` no es bare-metal. Permanecen:

| Archivo | Dependencia directa |
| --- | --- |
| `main.cpp` | `setup()` y `loop()` del runtime Arduino |
| `app.cpp` | `Serial`, `F()` y `delay()` |
| `calibration_storage.cpp` | `EEPROM` de Arduino |
| `hal_gpio_arduino.cpp` | GPIO Arduino, por diseño |
| `hal_time_arduino.cpp` | tiempo Arduino, por diseño |
| `platformio.ini` | `framework = arduino` |

El backend crítico depende directamente de AVR. Esa dependencia también es
concreta, pero está aislada y nombrada.

---

## 18. Por qué no se elimina `framework = arduino`

El framework todavía aporta:

- inicialización previa a `setup()`;
- temporización usada por el backend;
- GPIO usado por el backend;
- `Serial`;
- `EEPROM`;
- `delay()`;
- entorno y reglas de build correspondientes.

Quitar la línea de PlatformIO en `v0.6` rompería dependencias que aún son
intencionadas. La HAL crea el camino para sustituirlas una a una en versiones
posteriores.

---

## 19. Cómo se selecciona un backend

Las cabeceras no contienen una variable que diga «usar Arduino». Los módulos
llaman a símbolos como:

```text
hal_gpio_write
hal_time_millis
hal_critical_enter
```

El backend seleccionado se decide por las unidades incluidas en el build. En
`v0.6` se compilan los archivos Arduino/AVR existentes en `src/`.

En una etapa futura no pueden compilarse simultáneamente dos definiciones del
mismo símbolo para un mismo entorno:

```text
hal_gpio_arduino.cpp
+
hal_gpio_avr.c
→ definición múltiple
```

PlatformIO usará filtros o entornos distintos para elegir una sola familia.

---

## 20. HAL específica frente a HAL universal

Una HAL enorme puede parecer más preparada, pero introduce contratos sin
consumidores reales. Eso tiene costes:

- más API que diseñar;
- más backends que mantener;
- semánticas hipotéticas;
- más tests;
- mayor riesgo de crear una abstracción incorrecta.

`v0.6` aplica una regla incremental:

```text
añadir una operación
solo cuando una dependencia real necesita atravesar esa frontera
```

Por eso UART y almacenamiento se posponen hasta sus propias lecciones.

---

## 21. Costes y límites de la abstracción

### 21.1 Llamadas adicionales

Una capa puede introducir una llamada más. El compilador puede inlinear algunas
funciones, pero la interfaz no lo garantiza. En este firmware el beneficio de
aislamiento supera ese coste pequeño.

### 21.2 Abstracción con pérdida

Una API demasiado genérica puede ocultar capacidades especiales de una
plataforma. La solución no es exponer todos los registros en el contrato, sino
diseñar interfaces según necesidades reales y revisar cuándo una operación no
encaja.

### 21.3 Tipos provisionales

`hal_gpio_pin_t = uint8_t` funciona ahora. Un STM32 podría necesitar codificar
puerto y pin, usar una estructura o separar ambos parámetros. El alias reduce
la propagación de la representación, pero no hace mágica la portabilidad.

### 21.4 Semántica que debe documentarse

Dos backends solo son intercambiables si interpretan igual:

- `true` y `false`;
- pull-up;
- unidades temporales;
- overflow;
- rango de los argumentos;
- entrada y salida de regiones críticas.

La misma firma con distinta semántica no constituye una sustitución correcta.

---

## 22. Validación registrada

El cierre de `v0.6` documenta:

- compilación limpia;
- carga en el Arduino Nano;
- inicio normal;
- inicialización del HX711;
- tara inicial;
- lectura y respuesta al peso;
- regreso cerca de cero al retirar la carga;
- tara física;
- debounce;
- entrada en calibración mediante pulsación larga;
- parpadeo VERY_LOW;
- niveles LOW, MEDIUM y HIGH;
- patrones de operación;
- impresión periódica;
- carga de calibración persistente;
- funcionamiento normal del HX711 a través de la nueva cadena HAL.

La comprobación busca regresiones: las operaciones conocidas deben seguir
funcionando tras cambiar la arquitectura.

---

## 23. Qué no demuestra esa validación

Una prueba física satisfactoria no demuestra automáticamente:

- todos los caminos de error;
- todas las combinaciones de estados;
- todos los instantes alrededor del rollover;
- comportamiento en cualquier microcontrolador;
- equivalencia formal de los backends;
- ausencia total de defectos;
- funcionamiento dedicado de cada función del driver.

En particular, la deuda histórica de `v0.5` permanece:

```text
power_down() y power_up()
→ implementados
→ marcados erróneamente como completados en una checklist
→ sin prueba física dedicada registrada
```

`v0.6` no cambia `hx711_driver.c`. Verificar lecturas normales a través de la
HAL no sustituye la prueba específica pendiente. La corregiremos como trabajo
posterior al recorrido histórico, tal como se ha acordado.

---

## 24. Relación con las pruebas nativas

Antes de la HAL, probar `button.cpp` en un PC obligaría a proporcionar
`Arduino.h`, `digitalRead()` y `millis()` o a modificar el módulo.

Después de la HAL puede enlazarse:

```text
button.cpp
→ fake_hal
→ valores y tiempo controlados por el test
```

Un fake puede:

- decidir el nivel que devuelve un pin;
- avanzar el tiempo cuando el test quiera;
- registrar escrituras a LED;
- contar entradas en regiones críticas;
- simular el HX711 listo o no listo.

Esta capacidad será el centro de `v0.7-native-unit-tests`.

---

## 25. Recorrido temporal de un ciclo

### 25.1 Pulsador sin actividad

```text
app_update()
→ button_was_pressed()
→ button_update_state()
→ hal_time_millis()
→ hal_gpio_read()
→ nivel HIGH / true
→ no hay transición estable
→ retorno rápido
```

### 25.2 Parpadeo VERY_LOW

```text
level_indicator_update_visual()
→ hal_time_millis()
→ calcula elapsed
→ todavía no toca: retorna

llamadas posteriores
→ elapsed alcanza 250 ms
→ invierte very_low_led_on
→ indicator_leds_set()
→ hal_gpio_write()
→ backend Arduino
→ cambia el pin físico
```

### 25.3 Lectura HX711

```text
scale_read_weight()
→ hx711_read_raw()
→ hx711_platform_*
→ HAL
→ backend
→ pines y tiempo reales
→ cuentas de 24 bits
→ scale convierte a gramos
```

---

## 26. Errores frecuentes de comprensión

### 26.1 «Ya no usamos Arduino»

Incorrecto. Los consumidores migrados ya no llaman directamente a ciertas
funciones Arduino; los backends y otros módulos todavía lo hacen.

### 26.2 «La HAL hace el código portable sin cambios»

La HAL reduce y localiza los cambios. Un port real todavía exige backends,
configuración de build, inicialización y validación de semántica.

### 26.3 «Todo acceso al HX711 debería vivir en la HAL»

No. El protocolo pertenece al driver. La HAL ofrece primitivas generales.

### 26.4 «`typedef` impide pasar otro `uint8_t`»

No en C/C++ con este alias. Aporta intención y un punto central de cambio, pero
no seguridad nominal fuerte.

### 26.5 «Entrar y salir equivale a `cli(); sei();`»

No. Hay que restaurar el estado previo, especialmente con regiones anidadas o
llamadores que ya tenían interrupciones deshabilitadas.

### 26.6 «Una espera en una HAL deja de bloquear»

No. `hal_time_delay_us()` conserva la espera bloqueante de su backend.

### 26.7 «Si compila, cualquier backend es equivalente»

No. El enlazador comprueba símbolos; los tests y pruebas físicas comprueban
parte de la semántica.

---

## 27. Diagnóstico por capas

Cuando aparece un fallo después de una migración HAL, conviene seguir la ruta:

### 27.1 El módulo pide la operación correcta

Comprobar parámetros, polaridad y momento de la llamada.

### 27.2 El adaptador traduce correctamente

Especialmente casts, unidades y devolución del estado crítico.

### 27.3 El backend respeta el contrato

Comprobar modo de pin, niveles, temporización y restauración.

### 27.4 El build selecciona una implementación

Una referencia indefinida indica ausencia; una definición múltiple suele
indicar que dos backends se compilaron a la vez.

### 27.5 El hardware responde

Finalmente revisar cableado, niveles eléctricos, alimentación y señales con
instrumentación si procede.

Separar capas no elimina los fallos; reduce dónde buscarlos.

---

## 28. Criterio de terminado de `v0.6`

La etapa puede considerarse cerrada porque:

- existen interfaces C-compatibles de GPIO, tiempo y región crítica;
- las cabeceras públicas no dependen de Arduino ni AVR;
- existen backends concretos;
- el adaptador HX711 usa la HAL;
- el driver de protocolo permanece independiente;
- LED, botón, indicadores y temporización periódica están migrados;
- el comportamiento anterior se probó físicamente;
- las dependencias restantes están documentadas;
- el framework Arduino se conserva deliberadamente.

No forman parte del criterio:

- backend GPIO AVR;
- base de tiempo AVR;
- HAL serie;
- HAL de almacenamiento;
- punto de entrada propio;
- retirada del framework.

---

## 29. Cómo estudiar la fuente anotada

Recorre los archivos en este orden:

```text
1. hal_gpio.h
2. hal_gpio_arduino.cpp
3. hal_time.h
4. hal_time_arduino.cpp
5. hal_critical.h
6. hal_critical_avr.c
7. hx711_platform.h
8. hx711_platform.c
9. hx711_driver.c
10. indicator_leds.cpp
11. button.cpp
12. level_indicator.cpp
13. operation_indicator.cpp
14. app.cpp
15. config.h
16. platformio.ini
```

En cada pareja interfaz/backend, responde:

1. ¿Qué promete la cabecera?
2. ¿Qué no promete?
3. ¿Qué dependencia concreta aparece en la implementación?
4. ¿Qué consumidor llama a la operación?
5. ¿Qué tendría que conservar otro backend?

---

## 30. Prácticas físicas recomendadas

### 30.1 Regresión funcional

Compila y carga `v0.6`; comprueba peso, tara, calibración, LED y botones con el
mismo montaje usado en `v0.5`.

### 30.2 Observar GPIO

Con analizador lógico u osciloscopio, observa `PD_SCK` durante una lectura. La
introducción de la HAL no debe cambiar el número ni el orden de pulsos.

### 30.3 Comprobar pull-up

Mide el pin de un pulsador liberado y pulsado. Relaciona la tensión con
`true`/`false` y con la interpretación funcional.

### 30.4 Fallo controlado

Desconecta de forma segura `DOUT` con el sistema sin alimentación, vuelve a
encender y observa el timeout. Reconecta solo después de cortar alimentación.

La prueba dedicada de potencia del HX711 se pospone al cierre del repositorio
de estudio, para no alterar ahora la reconstrucción histórica.

---

## 31. Preguntas de comprobación

Antes de pasar a los ejercicios, deberíamos poder contestar sin mirar:

1. ¿Por qué `v0.6` sigue siendo Arduino?
2. ¿Qué diferencia hay entre `hal_gpio.h` y `hal_gpio_arduino.cpp`?
3. ¿Por qué `hx711_platform.c` no sobra?
4. ¿Qué significa que una cabecera sea C-compatible?
5. ¿Por qué el botón pulsado corresponde a `false`?
6. ¿Por qué se usa `uint32_t` para milisegundos?
7. ¿Por qué se devuelve un estado al entrar en región crítica?
8. ¿Qué módulos se migraron?
9. ¿Qué dependencias directas quedan?
10. ¿Qué permitirá hacer la HAL en la siguiente lección?

---

## 32. Relación con la siguiente lección

La siguiente etapa comienza en:

```text
7dcaf4e — docs: define native unit test strategy
```

y termina en:

```text
v0.7-native-unit-tests
```

La pregunta siguiente será:

```text
si los módulos ya dependen de contratos propios,
¿podemos sustituir el hardware por implementaciones falsas y comprobar el
comportamiento automáticamente en el PC?
```

`v0.7` usará esa costura para probar botón, driver HX711, indicador de nivel e
indicador de operaciones. La HAL no es solo preparación para registros AVR;
también es infraestructura de testabilidad.

---

## 33. Resumen

```text
v0.5
→ driver propio
→ adaptador todavía Arduino/AVR
→ varios módulos llaman directamente al framework

v0.6
→ contratos propios de GPIO, tiempo y regiones críticas
→ backends concretos aislados
→ adaptador HX711 sobre la HAL
→ consumidores migrados sin cambiar su política
→ Arduino sigue presente como backend y runtime

consecuencia
→ será posible sustituir hardware por fakes en tests
→ después se sustituirán backends Arduino por registros AVR
```

La lección fundamental no es «poner `hal_` delante de unas funciones». Es
aprender a decidir dónde termina una política de aplicación, dónde empieza una
necesidad de hardware, qué contrato une ambas y cómo se puede cambiar una
implementación sin reescribir a todos sus consumidores.
