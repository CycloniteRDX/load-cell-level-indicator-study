# Lección 08 — Pruebas unitarias nativas

## Referencia histórica

Esta lección estudia la evolución real comprendida entre:

```text
v0.6-project-hal
```

y:

```text
v0.7-native-unit-tests
```

La referencia anterior exacta es:

```text
d9076b47a251df0266a9e2e2ccee900773132030
```

La primera modificación de la etapa es:

```text
7dcaf4ea557e4291d262335211c178d0dda88fb3
```

La referencia final exacta es:

```text
c30da2124cdcccef167075bf0b41067b45e07c42
```

El tag anotado `v0.7-native-unit-tests` tiene como objeto:

```text
193e3ac4d80d615be2a7d2935925e081f5842b2c
```

y apunta al commit final indicado arriba.

En `v0.6`, los módulos de lógica ya pedían GPIO, tiempo y regiones críticas a
través de contratos propios. En `v0.7` se aprovecha esa frontera para responder
a esta pregunta:

```text
¿podemos ejecutar el código real del botón, del driver y de los indicadores en
el PC, sustituyendo únicamente el hardware por un mundo simulado y controlable?
```

La respuesta se construye en ocho commits:

| Orden | Commit | Papel en la etapa |
| ---: | --- | --- |
| 1 | `7dcaf4e` | Define estrategia, alcance, orden y criterio de terminado |
| 2 | `dae4449` | Crea el entorno y el fake inicial del botón |
| 3 | `10afc08` | Completa debounce, rebotes, hold y rollover del botón |
| 4 | `0bad2ef` | Crea el modelo de plataforma y tests básicos del HX711 |
| 5 | `1874422` | Completa errores, ganancias, pulsos y control de potencia |
| 6 | `f8abf31` | Prueba estados, histéresis y parpadeo del nivel |
| 7 | `e660f8a` | Prueba modos y patrones del indicador de operaciones |
| 8 | `c30da21` | Registra 56 tests superados y límites de la validación |

El cambio histórico tiene una propiedad muy valiosa:

```text
código de producción de v0.6
→ no se modifica

infraestructura y código de prueba
→ 56 casos automatizados
```

No se reescribe el producto para hacer pasar los tests. Se demuestra que las
fronteras creadas en `v0.6` ya permiten sustituir dependencias durante el build.

## Archivos de la lección

- `README.md`: explicación histórica y técnica.
- `annotated-source/`: firmware de `v0.7`, configuración de PlatformIO y cuatro
  suites anotadas.
- `exercises.md`: ejercicios graduados.
- `solutions.md`: soluciones razonadas.

La fuente anotada conserva las mismas declaraciones, sentencias ejecutables y
configuración activa que el tag. Los comentarios didácticos no pertenecen al
repositorio de producción.

---

## 1. Objetivos de aprendizaje

Al terminar esta lección deberíamos poder explicar:

1. Qué es una prueba unitaria y qué significa `native` en este proyecto.
2. Qué diferencia hay entre probar en el PC y probar sobre el Nano.
3. Por qué una HAL crea una costura útil para las pruebas.
4. Qué código es el sistema bajo prueba y qué código es soporte del test.
5. Qué es un test double y qué papel cumple un fake.
6. Por qué un fake no es necesariamente una simulación física completa.
7. Cómo el enlazador conecta producción con un backend falso.
8. Por qué no deben compilarse simultáneamente los backends real y falso.
9. Para qué sirven los cuatro entornos nativos de PlatformIO.
10. Qué hacen `test_filter`, `test_build_src` y `build_src_filter`.
11. Qué papel tiene `-Isrc` y por qué no compila archivos por sí solo.
12. Cómo trabaja Unity con `setUp()`, `tearDown()` y `RUN_TEST()`.
13. Cómo se estructura un caso Arrange-Act-Assert.
14. Por qué cada test debe comenzar desde un estado conocido.
15. Cómo se simulan niveles GPIO sin pines físicos.
16. Cómo se avanza el tiempo sin esperar realmente.
17. Cómo se fuerza un rollover de `uint32_t` de forma determinista.
18. Cómo se prueban debounce y pulsaciones largas.
19. Cómo el fake HX711 entrega 24 bits MSB-first.
20. Cómo se comprueban extensión de signo y valores límite.
21. Cómo se cuentan 25, 26 y 27 pulsos de reloj.
22. Cómo se comprueba una región crítica sin deshabilitar interrupciones reales.
23. Cómo se prueban timeout y caminos de error.
24. Qué demuestran los tests de `power_down()` y `power_up()`.
25. Qué prueba todavía falta sobre el control de potencia.
26. Cómo se verifican umbrales e histéresis.
27. Cómo se verifican máquinas de estados temporales.
28. Por qué 56 tests no equivalen a una cobertura absoluta.
29. Qué defectos eléctricos, temporales y mecánicos quedan fuera.
30. Cómo usar un fallo de test para localizar una regresión.
31. Por qué la compilación AVR sigue siendo una validación independiente.
32. Cómo esta red de seguridad prepara el backend GPIO AVR de `v0.8`.

---

## 2. Qué significa probar una unidad

### 2.1 La unidad no tiene un tamaño universal

Una unidad es la porción de comportamiento que decidimos aislar. En esta etapa
las unidades principales son módulos completos:

- `button.cpp`.
- `hx711_driver.c`.
- `level_indicator.cpp`.
- `operation_indicator.cpp`.

No se prueba cada función de ayuda privada por separado. Se llama a la interfaz
pública y se observan resultados públicos o efectos sobre las dependencias.

Por ejemplo, `button_update_state()` es `static` y no se invoca desde el test.
Los casos llaman a:

```cpp
button_was_pressed(&button);
button_was_held(&button, hold_ms);
```

La función privada queda ejercitada a través del contrato real del módulo.

### 2.2 Aislar no significa borrar todas las colaboraciones

El botón necesita leer un GPIO y consultar un reloj. El indicador de nivel
necesita tiempo y una salida LED. El driver necesita una plataforma que se
comporte, en ciertos aspectos, como el HX711.

El test conserva esas colaboraciones, pero sustituye su implementación:

```text
producción
button.cpp → HAL → Arduino → ATmega328P → pulsador

test nativo
button.cpp → HAL → fake en memoria → instrucciones del propio test
```

La unidad sigue hablando con el mismo contrato. Lo que cambia es quién responde.

### 2.3 Unidad frente a integración

| Prueba | Integra | Aísla o sustituye | Puede encontrar |
| --- | --- | --- | --- |
| Botón nativo | `button.cpp` | GPIO y reloj | Error de debounce o hold |
| HX711 nativo | Driver C | Chip, GPIO y tiempo | Bits, pulsos o estados |
| Build AVR | Programa | No ejecuta hardware | Error de compilación o enlace |
| Prueba física | Sistema completo | Casi nada | Cableado, ruido o mecánica |

Ninguna fila sustituye a todas las demás. Cada una responde preguntas distintas.

---

## 3. Qué significa `native`

En PlatformIO, la plataforma `native` genera un programa para el ordenador que
ejecuta las herramientas:

```text
código C/C++ del proyecto
→ compilador GCC del host
→ ejecutable del sistema operativo
→ Unity ejecuta los casos
```

No se genera código máquina AVR y no se carga nada por USB al Nano.

### 3.1 Consecuencias útiles

- El ciclo compilar-ejecutar es rápido.
- No hace falta conectar la placa.
- No se esperan 250 ms para probar un parpadeo.
- Un timeout puede simularse haciendo avanzar un contador.
- Se pueden repetir exactamente los mismos estímulos.
- Un fallo devuelve un código de salida no nulo a PlatformIO.

### 3.2 Consecuencias peligrosas si se olvidan

El PC y el ATmega328P no son la misma plataforma:

- tienen distinto procesador;
- pueden usar tamaños y alineamientos distintos;
- poseen toolchains diferentes;
- el PC no reproduce registros AVR;
- el scheduler del sistema operativo no reproduce timing de microsegundos;
- un `bool` guardado en un array no reproduce una tensión eléctrica;
- no aparecen ruido, rebotes analógicos ni fallos de alimentación reales.

Un test nativo que pasa prueba lógica portable dentro de su modelo. No certifica
el sistema físico completo.

---

## 4. La HAL como costura de sustitución

Una costura es un punto donde una implementación puede reemplazarse sin editar
el consumidor. `v0.6` creó esta costura:

```text
módulo → cabecera HAL → implementación seleccionada al enlazar
```

El compilador de `button.cpp` solo necesita conocer declaraciones como:

```cpp
bool hal_gpio_read(hal_gpio_pin_t pin);
uint32_t hal_time_millis(void);
```

No sabe si las definiciones finales proceden de:

```text
hal_gpio_arduino.cpp
hal_time_arduino.cpp
```

o de:

```text
test/test_button/fake_hal.cpp
```

### 4.1 La sustitución ocurre durante el build

Para el test del botón se compilan aproximadamente:

```text
button.cpp
fake_hal.cpp
test_main.cpp
Unity
```

Después, el enlazador resuelve las llamadas de `button.cpp` contra las
definiciones de `fake_hal.cpp`.

### 4.2 Por qué no se incluyen ambos backends

Si también se compilase `hal_gpio_arduino.cpp`, existirían dos definiciones de
`hal_gpio_read()`. El resultado normal sería un error de símbolo duplicado.

Incluso si el enlazador permitiera elegir una, el test dejaría de controlar qué
implementación se usa. La selección de fuentes forma parte de la arquitectura.

### 4.3 No hay `#ifdef TEST` en producción

Los módulos no contienen una bifurcación como:

```cpp
#ifdef TEST
    fake_read();
#else
    digitalRead(pin);
#endif
```

El mismo `button.cpp` se compila en ambos mundos. Esto reduce el riesgo de probar
un camino distinto del que se entrega.

---

## 5. Fake, stub, mock y simulador

Estos términos se usan de formas algo diferentes según el equipo. Para esta
lección basta una distinción práctica:

| Doble | Idea principal | Ejemplo posible |
| --- | --- | --- |
| Stub | Devuelve una respuesta prefijada | `hal_time_millis()` devuelve 100 |
| Fake | Implementación pequeña y funcional | Pines y reloj controlables |
| Spy | Registra cómo fue llamado | Contador de regiones críticas |
| Mock | Verifica interacciones | Exigir una secuencia de llamadas |
| Simulador | Modelo de mayor fidelidad | Modelo temporal del chip |

Los archivos de `v0.7` se llaman fakes, pero contienen también comportamiento de
stub y spy:

- devuelven entradas programadas;
- mantienen estado;
- cuentan pulsos y llamadas;
- registran el valor restaurado de la región crítica.

No son simuladores eléctricos completos del HX711.

---

## 6. Dos caras de un fake

Un fake suele ofrecer dos interfaces distintas.

### 6.1 Cara consumida por producción

Usa exactamente los nombres del contrato real:

```cpp
bool hal_gpio_read(hal_gpio_pin_t pin);
uint32_t hal_time_millis(void);
```

El módulo bajo prueba llama a esta cara.

### 6.2 Cara consumida por el test

Permite preparar y observar el mundo:

```cpp
fake_hal_set_pin_input(TEST_BUTTON_PIN, false);
fake_hal_advance_time_ms(40U);
fake_hal_get_pin_mode(TEST_BUTTON_PIN);
```

El código de producción no conoce estos nombres.

### 6.3 Flujo completo

```text
test
→ prepara el fake
→ llama al módulo real
→ el módulo llama al contrato HAL
→ el fake responde o registra
→ el test consulta y compara
```

Separar ambas caras evita contaminar la API de producto con operaciones como
«avanza el tiempo simulado».

---

## 7. PlatformIO: cinco entornos, cinco productos de build

`platformio.ini` conserva el entorno del Nano y añade cuatro nativos:

| Entorno | Suite | Fuente real seleccionada |
| --- | --- | --- |
| `nanoatmega328new` | Firmware | Árbol normal de `src/` |
| `native_button` | `test_button` | `button.cpp` |
| `native_hx711` | `test_hx711_driver` | `hx711_driver.c` |
| `native_level_indicator` | `test_level_indicator` | `level_indicator.cpp` |
| `native_operation_indicator` | Suite de operaciones | Módulo de operaciones |

### 7.1 `test_framework = unity`

Indica que PlatformIO debe integrar Unity como framework de prueba. Unity aporta:

- macros de aserción;
- registro de casos;
- salida legible;
- resumen de tests superados y fallidos;
- código de salida para automatización.

### 7.2 `test_filter`

Selecciona el directorio de suite que corresponde a ese entorno:

```ini
test_filter = test_button
```

No es un filtro de archivos de producción. Selecciona qué suite se ejecuta.

### 7.3 `test_build_src = yes`

Autoriza a incluir fuentes de `src/` en el ejecutable de test. Sin esta opción,
la suite podría compilar sus propios archivos, pero no necesariamente el módulo
real que se desea probar.

### 7.4 `build_src_filter`

Cada entorno parte de excluir todos los archivos de `src/` y reincorpora uno:

```ini
build_src_filter =
    -<*>
    +<button.cpp>
```

Así no entran `main.cpp`, `app.cpp`, los backends Arduino ni otros módulos que
añadirían dependencias o símbolos innecesarios.

### 7.5 `-Isrc`

Añade `src/` a las rutas donde el preprocesador busca cabeceras:

```ini
build_flags =
    -Isrc
```

Esto permite `#include "button.h"`, pero no ordena compilar `button.cpp`. Incluir
cabeceras y seleccionar unidades de traducción son operaciones diferentes.

### 7.6 Por qué existen cuatro entornos

Una única configuración nativa tendría que elegir qué fuentes y dobles enlazar
para cada suite. Separar entornos hace explícita la matriz:

```text
suite concreta ↔ módulo real concreto ↔ fake concreto
```

Hay repetición en `platformio.ini`, pero también aislamiento y diagnóstico
sencillo. Una refactorización común podría hacerse después, no dentro del hito.

---

## 8. Unity y el ciclo de un test

Cada ejecutable define su propio `main()`:

```c
int main(void)
{
    UNITY_BEGIN();
    RUN_TEST(test_example);
    return UNITY_END();
}
```

### 8.1 `UNITY_BEGIN()`

Inicializa el estado interno del runner.

### 8.2 `RUN_TEST()`

Registra y ejecuta un caso. Unity llama alrededor del caso a:

```text
setUp()
→ función test_...
→ tearDown()
```

### 8.3 `setUp()`

Restaura el estado inicial antes de cada caso. En estas suites reinicia:

- arrays de pines;
- niveles de entrada y salida;
- reloj simulado;
- contadores de pulsos;
- estado de los indicadores;
- estado interno reiniciable del módulo.

### 8.4 `tearDown()`

Está vacío porque no se reserva memoria dinámica, no se abren archivos y no se
posee hardware que liberar. Aun así, Unity espera esa función como parte del
contrato habitual.

### 8.5 Aserciones

Ejemplos del proyecto:

```c
TEST_ASSERT_TRUE(condition);
TEST_ASSERT_FALSE(condition);
TEST_ASSERT_EQUAL_UINT8(expected, actual);
TEST_ASSERT_EQUAL_UINT32(expected, actual);
TEST_ASSERT_EQUAL_INT32(expected, actual);
TEST_ASSERT_EQUAL_STRING(expected, actual);
```

Elegir una macro tipada mejora el mensaje de error y evita comparar valores con
una interpretación inadecuada.

---

## 9. Arrange, Act, Assert

Un caso suele dividirse conceptualmente en tres fases.

### 9.1 Arrange: preparar

```cpp
button_t button = {};
button_init(&button, TEST_BUTTON_PIN, 40U);
fake_hal_set_time_ms(100U);
fake_hal_set_pin_input(TEST_BUTTON_PIN, false);
```

### 9.2 Act: actuar

```cpp
const bool pressed = button_was_pressed(&button);
```

### 9.3 Assert: comprobar

```cpp
TEST_ASSERT_FALSE(pressed);
```

No siempre aparecen comentarios `Arrange`, `Act` y `Assert`. Lo importante es
que la preparación, la acción y la expectativa sean distinguibles.

### 9.4 Un test puede contener varias aserciones

«Un test, una aserción» no es una ley universal. El caso de inicialización del
botón verifica varias propiedades del mismo comportamiento:

- modo pull-up;
- pin guardado;
- estado inicial;
- debounce configurado;
- flag de hold limpio.

Separarlas en cinco ejecuciones repetiría mucha preparación sin aislar mejor el
concepto. Lo importante es que, al fallar, el nombre y la aserción localicen el
problema.

---

## 10. Estado compartido y aislamiento

Los fakes usan variables `static` de duración de programa:

```cpp
static bool pin_input_levels[32];
static uint32_t current_time_ms;
```

Ese estado sobrevive entre llamadas y, si no se limpia, también entre tests del
mismo ejecutable. Por eso `setUp()` llama siempre a una función `reset()`.

### 10.1 Qué ocurriría sin reset

Un test podría dejar el reloj en 1000 ms o un LED encendido. El siguiente caso
pasaría o fallaría dependiendo del orden de `RUN_TEST()`. Eso se denomina
dependencia entre tests.

### 10.2 Propiedad deseada

Cada caso debe poder ejecutarse:

- solo;
- antes o después de cualquier otro;
- repetidamente;
- con el mismo resultado.

El determinismo hace que un fallo sea reproducible.

---

## 11. Tiempo simulado

Esperar tiempo real dentro de un test sería lento y poco preciso. Los fakes
guardan el tiempo como dato:

```cpp
static uint32_t current_time_ms;
```

El test decide cuándo cambiarlo:

```cpp
fake_hal_set_time_ms(100U);
fake_hal_advance_time_ms(39U);
fake_hal_advance_time_ms(1U);
```

### 11.1 Ventaja en fronteras

Para un debounce de 40 ms se prueban exactamente:

| Instante | Expectativa |
| ---: | --- |
| 39 ms transcurridos | Todavía no hay evento |
| 40 ms transcurridos | Se acepta la transición |

Esperar con el reloj del PC introduciría jitter y haría más difícil alcanzar
una frontera exacta.

### 11.2 Rollover

El test puede situar el contador cerca de su máximo:

```cpp
fake_hal_set_time_ms(UINT32_MAX - 20U);
fake_hal_advance_time_ms(40U);
```

La suma sin signo se desborda con la misma aritmética modular que espera el
firmware. No hace falta mantener una placa encendida casi 49,7 días.

### 11.3 El fake HX711 y el avance por consulta

El driver espera activamente a que el chip esté listo. Su fake puede aumentar el
reloj cada vez que se llama a `hx711_platform_millis()`:

```c
returned_time = current_time_ms;
current_time_ms += millis_step_ms;
return returned_time;
```

Así el bucle de espera alcanza el timeout de forma finita dentro del test.

---

## 12. Suite del botón: 10 tests

La suite enlaza:

```text
test_main.cpp + fake_hal.cpp + button.cpp + Unity
```

### 12.1 Qué modela `fake_hal.cpp`

- 32 modos de pin.
- 32 niveles de entrada.
- 32 niveles de salida.
- un reloj `uint32_t`.
- las cinco operaciones de GPIO HAL.
- las dos operaciones de tiempo HAL.

El valor de entrada por defecto es `true`, que representa `HIGH`: pulsador
liberado cuando se usa pull-up.

### 12.2 Casos cubiertos

| Grupo | Caso |
| --- | --- |
| Robustez | Puntero nulo no provoca acceso inválido |
| Inicialización | Configura pull-up y estado liberado |
| Debounce | No acepta antes de 40 ms |
| Debounce | Acepta una vez al llegar a 40 ms |
| Rebote | Varias transiciones producen un solo evento |
| Rearme | Soltar permite una nueva pulsación |
| Hold | Se informa al alcanzar el tiempo requerido |
| Hold | Solo se informa una vez mientras sigue pulsado |
| Rearme hold | Soltar permite una nueva pulsación larga |
| Rollover | Debounce funciona al desbordarse milisegundos |

### 12.3 Lo que el test realmente verifica

Al programar una entrada `false`, no se reproduce un contacto eléctrico. Se
verifica cómo reacciona `button.cpp` cuando su contrato de GPIO devuelve nivel
bajo en determinados instantes.

### 12.4 Rebote como secuencia, no como ruido analógico

El test de rebote construye una cronología controlada de `HIGH` y `LOW`. Esto
permite demostrar que el temporizador se reinicia con cada cambio bruto y que
solo una estabilidad completa genera el evento.

No mide el perfil real de rebote de un pulsador concreto.

---

## 13. Suite HX711: 18 tests

La suite enlaza:

```text
test_main.c + fake_hx711_platform.c + hx711_driver.c + Unity
```

Todo el camino se compila como C. Esto prueba además que el driver y su contrato
no dependen accidentalmente de construcciones C++.

### 13.1 Qué modela el fake

El fake mantiene:

- modo y salida de 32 pines;
- pin `DOUT` configurado;
- pin `PD_SCK` configurado;
- estado ready/not-ready;
- palabra simulada de 24 bits;
- índice del próximo bit;
- nivel del reloj;
- estado de región crítica;
- pulsos actuales y últimos;
- reloj y paso automático;
- estado crítico que debe restaurarse;
- número de entradas y salidas críticas;
- llamadas y duración solicitada a `delay_us`.

### 13.2 Entrega MSB-first

Durante la región crítica, cuando el reloj está alto, el fake calcula:

```c
bit_position = 23 - data_bit_index;
bit_value = (simulated_raw_24 >> bit_position) & 1;
```

Cada lectura devuelve el siguiente bit desde el más significativo al menos
significativo. Así se prueba el bucle real de reconstrucción.

### 13.3 Conteo de pulsos

El fake cuenta flancos de bajo a alto de `PD_SCK` dentro de la lectura protegida.
El último conteo permite distinguir:

| Selección siguiente | Pulsos totales |
| --- | ---: |
| Canal A, ganancia 128 | 25 |
| Canal B, ganancia 32 | 26 |
| Canal A, ganancia 64 | 27 |

Los primeros 24 desplazan datos. Los adicionales programan canal y ganancia de
la conversión siguiente.

### 13.4 Casos cubiertos

| Grupo | Casos principales |
| --- | --- |
| Inicio | Pines, reloj bajo, estado initialized y ganancia por defecto |
| Ready | Refleja correctamente `DOUT` |
| Timeout | Termina con estado explícito |
| Datos | Valor positivo y dos negativos representativos |
| Protocolo | 25 pulsos y región crítica restaurada |
| Argumentos | Punteros, timeouts y ganancias inválidas |
| Estado | Rechaza dispositivo no inicializado |
| Error | Timeout no modifica la salida ni entra en región crítica |
| Ganancia | No descarta lectura si ya está seleccionada |
| Ganancia | 26 y 27 pulsos para las alternativas |
| Rollback | Recupera ganancia anterior si falla el cambio |
| Potencia | Reloj alto tras al menos 60 microsegundos |
| Potencia | Power-up por defecto baja el reloj sin lectura |
| Potencia | Power-up reaplica ganancia no predeterminada |

### 13.5 Extensión de signo

Los tests usan, entre otros:

```text
0x00123456 → positivo
0x00FFFFFF → -1 en complemento a dos de 24 bits
0x00800000 → mínimo negativo de 24 bits
```

Así se prueban el camino ordinario y la frontera del bit de signo.

### 13.6 Región crítica

El test programa un valor opaco como estado anterior. Después comprueba:

- una entrada;
- una salida;
- restauración del mismo valor;
- conteo de pulsos dentro de la zona protegida.

No deshabilita interrupciones del PC. Verifica que el driver respeta el contrato
de la plataforma.

---

## 14. Power-down y power-up: qué deuda se cierra

En `v0.5` quedó una contradicción documental: la narrativa decía correctamente
que no se había realizado una prueba física dedicada, mientras una checklist
los marcaba como completados.

`v0.7` añade tres pruebas automáticas reales:

1. `power_down()` deja `PD_SCK` alto tras solicitar 70 microsegundos.
2. `power_up()` con ganancia por defecto baja el reloj sin forzar lectura.
3. `power_up()` reaplica una ganancia no predeterminada.

Por tanto:

```text
prueba lógica automatizada del control de potencia
→ sí existe desde v0.7

prueba física dedicada sobre HX711 real
→ sigue pendiente
```

Los tests corrigen la ausencia de cobertura automatizada, pero no convierten
retroactivamente la validación física histórica en una prueba realizada.

---

## 15. Suite del indicador de nivel: 14 tests

La suite enlaza:

```text
test_main.cpp
+ fake_level_indicator_support.cpp
+ level_indicator.cpp
+ Unity
```

El soporte sustituye `hal_time_millis()` e `indicator_leds_*()`.

### 15.1 Salida observable

Las órdenes dirigidas a los tres LED se guardan como booleanos:

```cpp
low_led_on
medium_led_on
high_led_on
```

El helper `assert_leds()` compara el triplete esperado. Otro helper compara el
nombre del estado lógico.

### 15.2 Casos cubiertos

| Grupo | Comportamiento |
| --- | --- |
| Init | Estado `UNKNOWN` y LED apagados |
| Clasificación | Valor inicial menor de 100 es `VERY_LOW` |
| Fronteras | 100, 500 y 1000 entran en el nivel superior |
| Histéresis | `VERY_LOW` sale a 120 |
| Histéresis | `LOW` cambia en 80 y 520 |
| Histéresis | `MEDIUM` cambia en 480 y 1020 |
| Histéresis | `HIGH` baja en 980 |
| Saltos | Permite transiciones entre niveles distantes |
| Parpadeo | No cambia antes de 250 ms |
| Parpadeo | Alterna cada 250 ms |
| Salida | Al abandonar `VERY_LOW` deja de parpadear |
| Salida | Otros niveles ignoran actualización visual temporal |
| Reset | Limpia estado y salidas |
| Rollover | Parpadeo correcto al desbordarse milisegundos |

### 15.3 Por qué probar ambos lados de una frontera

No basta con probar «un peso bajo» y «un peso alto». La histéresis depende del
estado anterior y de comparaciones exactas. Los casos contrastan, por ejemplo:

```text
119 g → todavía VERY_LOW
120 g → LOW
```

y:

```text
81 g → todavía LOW
80 g → VERY_LOW
```

Esto detecta errores de `<` frente a `<=` que una prueba central no encontraría.

---

## 16. Suite del indicador de operaciones: 14 tests

La suite enlaza el módulo real con reloj y LED simulados.

### 16.1 Modos persistentes

Se prueban:

- `NONE`.
- `TARE`.
- `CALIBRATION_ZERO`.
- `CALIBRATION_MASS`.
- un valor de enum inválido.

### 16.2 Patrones temporales

Se prueban:

- éxito: todos los LED parpadean dos veces;
- error: LED alto parpadea tres veces;
- retorno al modo de cero;
- retorno a tara;
- retorno a ninguno;
- cancelación mediante `clear()`;
- cancelación al establecer otro modo;
- finalización del estado temporal;
- rollover en patrón persistente;
- rollover en patrón temporal.

### 16.3 Avanzar y actualizar son acciones distintas

El helper hace:

```cpp
fake_operation_indicator_advance_time_ms(elapsed_ms);
operation_indicator_update();
```

Avanzar el reloj no ejecuta automáticamente el firmware. Esto representa el
modelo cooperativo del superloop: el tiempo puede haber transcurrido, pero el
módulo procesa el cambio cuando recibe su siguiente llamada `update()`.

### 16.4 Pruebas de secuencia

Un patrón no puede verificarse solo por su estado inicial y final. Los tests
observan cada transición:

```text
encendido → apagado → encendido → apagado → fin
```

También comprueban el flag `temporary_active`. Así se valida la máquina de
estados, no solo una captura aislada de los LED.

---

## 17. Evolución commit a commit

### 17.1 `7dcaf4e` — Diseñar la estrategia

Crea `docs/native-unit-test-notes.md`. Define herramientas, arquitectura,
orden, no objetivos, comandos y criterio de terminado antes de modificar el
build.

### 17.2 `dae4449` — Fundación del botón

Añade el primer entorno native, el fake GPIO/tiempo y casos iniciales. Esta
integración valida la costura de `v0.6` con el módulo más simple.

### 17.3 `10afc08` — Completar comportamiento temporal

Añade rebote, eventos únicos, liberación, hold y rollover. La suite pasa de
demostrar infraestructura a describir el contrato temporal del botón.

### 17.4 `0bad2ef` — Fundación HX711

Crea un entorno C aislado y un fake específico del puerto del driver. Modelar
el protocolo es más complejo que devolver un nivel GPIO fijo.

### 17.5 `1874422` — Errores, ganancia y potencia

Amplía tanto el fake como los casos. Verifica caminos negativos, rollback,
conteos de pulsos y las funciones de potencia.

### 17.6 `f8abf31` — Nivel

Añade reloj y LED falsos locales a la suite. Prueba tabla de estados, fronteras,
histéresis, parpadeo y rollover.

### 17.7 `e660f8a` — Operaciones

Prueba modos persistentes y máquinas de estados temporales, incluidas
cancelación, restauración y entradas inválidas.

### 17.8 `c30da21` — Registrar el resultado

Documenta 10 + 18 + 14 + 14 = 56 tests, los comandos que pasaron, la compilación
del Nano y las limitaciones físicas.

---

## 18. El plan y la implementación no tienen que coincidir literalmente

El diseño inicial proponía un directorio común:

```text
test/support/fake_hal.*
```

La implementación final usa soporte local por suite:

```text
test/test_button/fake_hal.*
test/test_hx711_driver/fake_hx711_platform.*
test/test_level_indicator/fake_level_indicator_support.*
test/test_operation_indicator/fake_operation_indicator_support.*
```

No es un error. Al avanzar se descubrió que:

- el botón necesita una HAL GPIO/tiempo general;
- el driver necesita modelar bits, pulsos y regiones críticas;
- los indicadores necesitan sobre todo reloj y captura de LED;
- compartir un fake universal habría creado una dependencia grande entre suites.

La documentación de diseño guía; el código final puede refinar la estructura si
mantiene el objetivo y registra el resultado.

---

## 19. Qué significa cobertura en este hito

La frase «cobertura de tests» se usa aquí para enumerar comportamientos
comprobados. No consta una medida automática de cobertura de líneas, ramas o
condiciones.

### 19.1 Conteo conocido

| Suite | Tests |
| --- | ---: |
| Botón | 10 |
| HX711 | 18 |
| Indicador de nivel | 14 |
| Indicador de operaciones | 14 |
| **Total** | **56** |

### 19.2 Lo que el número no dice

Dos suites con 14 casos pueden tener profundidades muy diferentes. Un test puede
recorrer varias transiciones y otro una sola condición. El número no indica:

- porcentaje de líneas ejecutadas;
- porcentaje de decisiones;
- calidad de las expectativas;
- fidelidad de los fakes;
- defectos que nadie imaginó.

### 19.3 El contrato como criterio útil

Para este hito importa que estén representadas:

- rutas ordinarias;
- fronteras;
- estado anterior relevante;
- entradas inválidas;
- errores y timeouts;
- rollover;
- efectos sobre colaboradores.

Eso aporta más información que perseguir un porcentaje aislado.

---

## 20. Qué no se prueba en `v0.7`

No existen todavía tests nativos para:

- `scale`;
- almacenamiento de calibración;
- EEPROM;
- consola y Serial;
- aplicación completa;
- integración de todos los indicadores;
- inicialización completa del firmware.

Tampoco se prueba físicamente:

- tensión de `DOUT` y `PD_SCK`;
- duración real de los pulsos;
- inmunidad a interrupciones y jitter;
- ruido del ADC;
- calibración real de una célula;
- precisión en gramos;
- rebote eléctrico de un pulsador concreto;
- corriente, transición y recuperación real de power-down;
- cableado de los LED;
- persistencia real de EEPROM;
- mecánica de la célula y del recipiente.

Estos límites no reducen la utilidad de los tests. Definen qué evidencia aportan.

---

## 21. Por qué compilar el Nano después de los tests

Los tests nativos usan GCC del host y seleccionan solo algunas fuentes. Un error
podría no aparecer hasta compilar para AVR:

- dependencia accidental de un tamaño del host;
- incompatibilidad con avr-gcc;
- símbolo necesario en el firmware completo;
- error en un backend excluido de native;
- configuración dañada del entorno Arduino.

Por eso la definición de terminado incluye dos familias de comandos:

```bash
pio test -e native_button
pio test -e native_hx711
pio test -e native_level_indicator
pio test -e native_operation_indicator
```

y:

```bash
pio run -e nanoatmega328new
```

Los cuatro primeros validan comportamiento aislado en el host. El último valida
que el producto sigue construyéndose para su target.

---

## 22. Por qué pasar los tests no prueba que el fake sea correcto

El fake también es software y puede contener errores. Si modelo y test comparten
la misma interpretación equivocada, una suite puede pasar.

Ejemplo:

```text
driver genera 26 pulsos cuando deberían ser 25
fake y expectativa creen también que 26 es correcto
→ test verde, protocolo incorrecto
```

La defensa es contrastar expectativas con fuentes independientes:

- datasheet;
- observación mediante analizador lógico;
- pruebas físicas;
- revisión del modelo;
- casos límite conocidos.

Un fake debe ser lo bastante fiel para la pregunta y lo bastante pequeño para
poder comprenderlo y revisarlo.

---

## 23. Errores frecuentes de comprensión

### 23.1 «Unit test significa probar una sola función»

No necesariamente. Aquí la unidad es normalmente un módulo y se usa su interfaz
pública.

### 23.2 «Native significa que corre directamente en el Nano»

En este contexto significa nativo del ordenador anfitrión, no del AVR.

### 23.3 «El fake es el código que estamos verificando»

El objetivo principal es el módulo de producción. El fake es infraestructura,
aunque también necesita revisión.

### 23.4 «`-Isrc` compila todo `src/`»

Solo añade una ruta de búsqueda de cabeceras.

### 23.5 «Una cabecera incluye automáticamente su `.cpp`»

No. La cabecera declara; la configuración selecciona unidades que se compilan y
el enlazador une definiciones.

### 23.6 «56 tests significan 56 funciones probadas»

Los casos representan comportamientos, fronteras y secuencias, no una función
por caso.

### 23.7 «Si no se usa hardware, no se prueba el driver»

Se prueba la lógica de protocolo del driver contra un contrato simulado. No se
prueba la capa física real.

### 23.8 «Los tests sustituyen la prueba física»

Son complementarios.

### 23.9 «Avanzar el tiempo falso ejecuta el módulo»

No. Hay que llamar a su función de actualización, igual que el superloop debe
darle tiempo de CPU.

### 23.10 «El test de power-down cierra toda la deuda»

Cierra la cobertura lógica automatizada. Falta la validación física dedicada.

---

## 24. Diagnóstico de un test fallido

### 24.1 Leer primero el caso y la aserción

El nombre debe decir qué contrato se esperaba. Después se comparan valor
esperado, valor real y línea del fallo.

### 24.2 Clasificar la zona probable

| Síntoma | Zona probable |
| --- | --- |
| No enlaza `hal_time_millis` | Fake ausente o filtro incorrecto |
| Símbolo HAL duplicado | Backend real y fake compilados juntos |
| Todos los casos heredan un LED encendido | Reset incompleto |
| Solo falla en 40 ms exactos | Comparador de frontera |
| Solo falla en rollover | Tipo o resta temporal |
| Valor HX711 tiene bits invertidos | Orden MSB/LSB o modelo |
| Pulsos incorrectos | Ganancia, conteo de flancos o región crítica |
| Native pasa, hardware falla | Backend real, timing o capa física |

### 24.3 No modificar producción automáticamente

Un test rojo no demuestra por sí solo que el producto esté mal. Puede fallar:

- la expectativa;
- la preparación;
- el fake;
- la selección de fuentes;
- el módulo real.

Antes de corregir se debe localizar la contradicción con el contrato.

### 24.4 Crear la reproducción mínima

Ejecuta una suite aislada:

```bash
pio test -e native_button
```

Si hace falta, filtra o comenta temporalmente registros de casos en una rama de
diagnóstico, sin convertir el orden en una dependencia.

---

## 25. Qué aprendemos sobre diseño a partir de los tests

### 25.1 Las dependencias explícitas son sustituibles

Como botón e indicadores piden operaciones mediante cabeceras propias, pueden
recibir otra implementación sin modificar su política.

### 25.2 El estado global dificulta, pero no impide, probar

Los indicadores conservan estado interno `static`. Sus funciones `init()` o
`reset()` son esenciales para aislar casos. Una API sin forma de restaurar el
estado habría complicado la suite.

### 25.3 El tiempo como consulta es más testeable que una espera escondida

Los módulos comparan marcas temporales. El test controla el reloj y puede probar
fronteras. Una función que durmiera internamente haría la suite lenta.

### 25.4 Los códigos de estado hacen observables los errores

El driver devuelve `HX711_STATUS_TIMEOUT`, `INVALID_ARGUMENT` u otros valores.
El test puede distinguir causas sin analizar texto ni bloquearse.

### 25.5 Un parámetro de salida permite comprobar no modificación

En un timeout, el test inicializa el valor de salida y comprueba que permanece
igual. Esto valida no solo el estado devuelto, sino la garantía sobre los datos.

---

## 26. Costes y límites de la infraestructura

`v0.7` añade unas 3700 líneas, principalmente tests y documentación. Ese volumen
acarrea mantenimiento:

- adaptar expectativas si cambia deliberadamente el contrato;
- conservar fakes coherentes con interfaces;
- evitar duplicación entre suites;
- ejecutar tests con regularidad;
- distinguir refactor seguro de cambio de comportamiento;
- revisar que un test siga aportando información.

Sin embargo, el beneficio acumulado crece en las ramas siguientes. Cada
sustitución de Arduino por registros AVR podrá comprobar que la lógica superior
conserva su contrato.

---

## 27. Criterio de terminado de `v0.7`

La etapa puede considerarse cerrada porque:

- existen cuatro entornos native aislados;
- Unity ejecuta en el PC;
- hay fakes de GPIO, tiempo, LED, plataforma HX711 y región crítica;
- debounce, rebote, hold y rollover están cubiertos;
- reconstrucción y signo de 24 bits están cubiertos;
- timeout, argumentos, ganancia y rollback están cubiertos;
- 25, 26 y 27 pulsos están comprobados;
- la lógica de power-down y power-up está cubierta;
- umbrales, histéresis y parpadeo están cubiertos;
- modos, éxito, error, cancelación y retorno están cubiertos;
- los 56 tests pasan en el historial registrado;
- el firmware del Nano continúa compilando;
- el código de producción no cambió;
- los límites físicos están documentados.

No forman parte del criterio:

- CI remota;
- cobertura automática de líneas o ramas;
- tests de `scale` y almacenamiento;
- backend GPIO AVR;
- eliminación del framework Arduino;
- validación física dedicada del control de potencia.

---

## 28. Cómo estudiar la fuente anotada

Orden recomendado:

```text
1. platformio.ini

2. test/test_button/fake_hal.h
3. test/test_button/fake_hal.cpp
4. button.h y button.cpp
5. test/test_button/test_main.cpp

6. test/test_hx711_driver/fake_hx711_platform.h
7. test/test_hx711_driver/fake_hx711_platform.c
8. hx711_platform.h
9. hx711_driver.h y hx711_driver.c
10. test/test_hx711_driver/test_main.c

11. test/test_level_indicator/fake_level_indicator_support.*
12. level_indicator.h y level_indicator.cpp
13. test/test_level_indicator/test_main.cpp

14. test/test_operation_indicator/fake_operation_indicator_support.*
15. operation_indicator.h y operation_indicator.cpp
16. test/test_operation_indicator/test_main.cpp
```

Para cada test, identifica:

1. Qué estado inicial establece `setUp()`.
2. Qué parte es Arrange.
3. Qué llamada es Act.
4. Qué propiedad comprueba Assert.
5. Qué dependencia se ha sustituido.
6. Qué fallo real detectaría.
7. Qué fallo físico no podría detectar.

Los archivos de firmware heredados se conservan en `annotated-source/` para
mostrar el ejecutable completo de cada suite. Los módulos no relacionados no se
enlazan en el entorno nativo correspondiente.

---

## 29. Prácticas recomendadas

### 29.1 Ejecutar una suite

```bash
pio test -e native_button
```

Lee el nombre de cada caso y el resumen de Unity.

### 29.2 Ejecutar las cuatro

```bash
pio test -e native_button
pio test -e native_hx711
pio test -e native_level_indicator
pio test -e native_operation_indicator
```

### 29.3 Introducir una regresión controlada

En una rama temporal, cambia una comparación de 40 ms o un límite de histéresis.
Predice qué caso fallará, ejecuta la suite y restaura el cambio sin mezclarlo con
el historial de estudio.

### 29.4 Añadir un caso

Propón un valor de entrada inválido o una frontera no representada. Explica antes
qué contrato nuevo documentaría el test.

### 29.5 Validar el producto

```bash
pio run -e nanoatmega328new
```

Esto debe seguir pasando después de cualquier cambio de tests o configuración.

### 29.6 Prueba física de potencia pendiente

Al cerrar el repositorio de estudio, diseña una comprobación segura de corriente,
`PD_SCK`, ready y recuperación de lectura sobre el módulo real. Registra equipo,
procedimiento y resultados sin alterar la historia de `v0.5`.

---

## 30. Preguntas de comprobación

Antes de consultar los ejercicios, deberíamos poder contestar:

1. ¿Qué código real se ejecuta en `native_button`?
2. ¿Por qué `fake_hal.cpp` define funciones con nombres de la HAL?
3. ¿Qué diferencia hay entre la API de control del fake y su cara de producción?
4. ¿Qué hace `-Isrc` y qué no hace?
5. ¿Por qué se excluyen casi todos los archivos de `src/`?
6. ¿Cómo puede probarse un debounce de 40 ms instantáneamente?
7. ¿Cómo se entrega un dato de 24 bits MSB-first?
8. ¿Qué representan 25, 26 y 27 pulsos?
9. ¿Qué se comprueba de una región crítica en el PC?
10. ¿Qué cubren ahora los tests de potencia?
11. ¿Qué validación de potencia sigue pendiente?
12. ¿Por qué el número 56 no demuestra cobertura total?
13. ¿Por qué sigue siendo necesario compilar para AVR?
14. ¿Qué diferencia hay entre test nativo y prueba física?
15. ¿Cómo prepara `v0.7` el backend AVR siguiente?

---

## 31. Relación con la siguiente lección

La siguiente etapa comienza en:

```text
1c07787 — docs: define AVR GPIO backend strategy
```

y termina en:

```text
v0.8-avr-gpio-backend
```

La pregunta siguiente será:

```text
si los consumidores ya dependen de hal_gpio.h,
¿podemos sustituir digitalRead(), digitalWrite() y pinMode() por DDRx, PORTx y
PINx sin cambiar la lógica del botón, los LED ni el driver HX711?
```

`v0.7` no prueba el backend GPIO AVR que todavía no existe. Sí protege las reglas
de los módulos superiores mientras ese backend se desarrolla.

---

## 32. Resumen

```text
v0.6
→ contratos HAL propios
→ backends Arduino/AVR reales
→ costuras de sustitución

v0.7
→ cuatro builds nativos aislados
→ Unity como runner
→ fakes controlables y observables
→ 10 tests de botón
→ 18 tests de HX711
→ 14 tests de nivel
→ 14 tests de operaciones
→ 56 tests en total
→ ningún cambio en módulos de producción

evidencia obtenida
→ lógica portable y contratos comprobados en el PC
→ compilación del firmware AVR conservada

evidencia no obtenida
→ funcionamiento eléctrico, temporal, analógico y mecánico real
```

La enseñanza central no es simplemente «añadir Unity». Es comprender que un
módulo se vuelve comprobable cuando sus entradas, su tiempo y sus efectos están
expresados mediante contratos sustituibles. Los tests convierten secuencias que
antes exigían pulsar botones, esperar, observar LED o conectar un ADC en
experimentos rápidos, exactos y repetibles, sin confundir ese modelo con el
hardware completo.
