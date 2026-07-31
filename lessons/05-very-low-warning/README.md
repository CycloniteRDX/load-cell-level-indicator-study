# Lección 05 — Aviso crítico y tiempo no bloqueante

## Referencia histórica

Esta lección estudia la evolución real comprendida entre:

```text
v0.3-persistent-calibration
```

y:

```text
v0.4-very-low-warning
```

La referencia anterior exacta es:

```text
7efcc392636e7167481e037a486102bb8ea67aa3
```

La primera modificación de la etapa es:

```text
50e3c54552365c592f193c80de716f072dd2bca5
```

La referencia final exacta es:

```text
10c4f212bd565145e62c6aea1e7bb692d3dbd74d
```

El tag `v0.4-very-low-warning` es un tag anotado cuyo objeto Git apunta a ese
último commit.

`v0.3` ya podía medir, clasificar el nivel, tarar, calibrar y conservar el
factor en EEPROM. Sin embargo, solo existían tres estados de producto:

```text
LOW
MEDIUM
HIGH
```

Un recipiente prácticamente vacío recibía la misma indicación que cualquier
nivel bajo ordinario. `v0.4` responde a esta pregunta:

```text
¿cómo distinguir un nivel críticamente bajo usando los mismos tres LED
y sin bloquear la medida, los botones, la consola ni la calibración?
```

La secuencia histórica completa es corta y muy clara:

| Orden | Commit | Papel en la etapa |
| ---: | --- | --- |
| 1 | `50e3c54` | Añade el estado lógico `VERY_LOW` y su histéresis |
| 2 | `4b06ca0` | Convierte su LED fijo en un parpadeo no bloqueante |
| 3 | `10c4f21` | Documenta el hito y actualiza la memoria del proyecto |

Aunque solo hay tres commits, aparecen varias ideas fundamentales de sistemas
embebidos:

- Un número de estados lógicos no tiene que coincidir con el número de salidas.
- Estado lógico y representación visual son responsabilidades diferentes.
- Un efecto periódico necesita recordar fase y tiempo.
- No bloquear no significa ejecutar en paralelo.
- La llamada frecuente a pequeñas funciones permite cooperación entre tareas.
- La histéresis convierte una clasificación instantánea en una máquina con
  memoria.
- Varios comportamientos pueden compartir LED si existe una prioridad clara.

## Archivos de la lección

- `README.md`: explicación histórica, técnica y temporal.
- `annotated-source/`: copia didáctica completa del firmware de
  `v0.4-very-low-warning`.
- `exercises.md`: ejercicios graduados.
- `solutions.md`: soluciones razonadas.

La fuente anotada conserva las mismas sentencias ejecutables y la misma
configuración activa que el tag. Los comentarios didácticos añadidos no forman
parte del firmware de producción.

---

## 1. Objetivos de aprendizaje

Al terminar esta lección deberíamos poder explicar:

1. Por qué `VERY_LOW` es un estado nuevo y no únicamente otro nombre para
   `LOW`.
2. Cómo cuatro estados pueden representarse con tres LED.
3. Qué diferencia existe entre un estado lógico y su fase visual.
4. Por qué el primer commit introduce un LED fijo antes del parpadeo.
5. Cómo se amplía una máquina de estados con histéresis.
6. Por qué las transiciones dependen del estado anterior.
7. Qué ocurre exactamente en `80`, `100`, `120`, `480`, `500`, `520`, `980`,
   `1000` y `1020 g`.
8. Por qué se permiten saltos directos entre estados no adyacentes.
9. Qué significa inicializar sin histéresis desde `LEVEL_UNKNOWN`.
10. Por qué `select_initial_level()` no puede usar por sí sola toda la lógica de
    actualización.
11. Qué datos mínimos necesita un parpadeo no bloqueante.
12. Qué representan `very_low_led_on` y
    `last_very_low_blink_change_ms`.
13. Por qué el aviso comienza con el LED encendido.
14. Qué hace el operador lógico `!` sobre un `bool`.
15. Por qué un intervalo de cambio de `250 ms` produce un ciclo completo de
    `500 ms`.
16. Qué diferencia hay entre esperar con `delay(250)` y comprobar `millis()`.
17. Por qué `level_indicator_update_visual()` debe llamarse repetidamente.
18. Por qué esa función debe devolver el control cuando aún no venció el
    intervalo.
19. Cómo funciona la resta modular con `unsigned long` al desbordarse
    `millis()`.
20. Por qué se guarda `now` como nuevo instante de referencia.
21. Qué jitter y deriva temporal admite este diseño.
22. Por qué `start_level_visual()` solo se ejecuta cuando cambia el nivel.
23. Qué ocurriría si se reiniciase el patrón con cada muestra.
24. Cómo `app` asigna prioridad entre calibración, resultados temporales y
    nivel normal.
25. Por qué `level_indicator.cpp` vuelve a incluir `Arduino.h`.
26. Qué estado reside en SRAM y qué constantes residen conceptualmente en el
    programa.
27. Qué limitaciones funcionales y de prueba permanecen en `v0.4`.
28. Cómo validar el comportamiento con una secuencia física o simulada de
    pesos.

La idea central es:

```text
consultar el tiempo
→ comprobar si corresponde actuar
→ modificar un paso del estado
→ devolver inmediatamente el control
```

---

## 2. El problema de producto

### 2.1 Tres niveles no expresaban urgencia

En `v0.3`, cualquier masa inferior a `500 g` terminaba en `LOW`. Dos situaciones
muy diferentes compartían salida:

```text
450 g → LOW
 10 g → LOW
```

Si el indicador representa un recipiente que alimenta un proceso, el segundo
caso puede requerir reposición inmediata. La cantidad no solo es baja; está
cerca de agotarse.

### 2.2 Un nuevo significado no exige nuevo hardware

El montaje dispone de tres LED:

```text
LED LOW
LED MEDIUM
LED HIGH
```

Añadir un cuarto estado no obliga automáticamente a añadir una cuarta salida.
Una señal puede codificar información mediante más dimensiones que su posición:

- Qué LED está activo.
- Si está fijo o intermitente.
- Frecuencia del parpadeo.
- Número de destellos.
- Secuencia de varios LED.

`v0.4` elige:

| Estado lógico | Representación normal |
| --- | --- |
| `VERY_LOW` | LED LOW intermitente |
| `LOW` | LED LOW fijo |
| `MEDIUM` | LED MEDIUM fijo |
| `HIGH` | LED HIGH fijo |

### 2.3 Estado y representación no son lo mismo

`VERY_LOW` es el significado interno:

```text
el nivel se considera críticamente bajo
```

El parpadeo es su representación:

```text
durante una fase el LED está encendido
durante la siguiente está apagado
```

Cuando el LED está apagado a mitad del patrón, el estado no deja de ser
`VERY_LOW`. Esta separación evita interpretar la salida física instantánea como
si fuese todo el estado del sistema.

### 2.4 El requisito temporal

El aviso debe cambiar el LED cada `250 ms`, pero el firmware también debe:

- Leer el HX711.
- Actualizar la medida.
- Detectar botones.
- Procesar comandos serie.
- Mantener la calibración.
- Actualizar otros patrones visuales.
- Imprimir periódicamente.

El requisito completo no es solo «hacer parpadear un LED». Es:

```text
hacerlo mientras el resto del sistema continúa progresando
```

---

## 3. Primer commit: añadir `LEVEL_VERY_LOW`

### 3.1 Referencia

```text
50e3c54 — Add very-low level state
```

Modifica:

```text
src/app.cpp
src/config.h
src/level_indicator.cpp
src/level_indicator.h
```

Todavía no crea el parpadeo. `VERY_LOW` usa provisionalmente el LED LOW fijo.

### 3.2 Por qué separar significado y efecto

El commit demuestra primero que la clasificación es correcta:

```text
peso
→ estado VERY_LOW
→ nombre mostrado por Serial
→ salida física provisional
```

Después, un segundo commit añade el comportamiento temporal. Esta división
reduce el número de variables que cambian a la vez:

1. Primero se verifica la máquina de niveles.
2. Después se verifica la máquina visual.

### 3.3 Nuevo umbral

`config.h` incorpora:

```cpp
static const float VERY_LOW_LOW_THRESHOLD_GRAMS =
    100.0F;
```

El nombre codifica los dos estados separados por la frontera:

```text
VERY_LOW ↔ LOW
```

La unidad también aparece en el nombre:

```text
_GRAMS
```

Eso reduce el riesgo de mezclar gramos, kilogramos o cuentas del ADC.

### 3.4 La enumeración crece

La enumeración privada pasa de:

```cpp
LEVEL_UNKNOWN,
LEVEL_LOW,
LEVEL_MEDIUM,
LEVEL_HIGH
```

a:

```cpp
LEVEL_UNKNOWN,
LEVEL_VERY_LOW,
LEVEL_LOW,
LEVEL_MEDIUM,
LEVEL_HIGH
```

Los valores numéricos subyacentes cambian para los estados posteriores, pero
eso no rompe una interfaz externa porque la enumeración vive en
`level_indicator.cpp` y no se persiste ni se transmite.

### 3.5 La interfaz textual también cambia

`level_indicator_get_state_name()` añade:

```cpp
case LEVEL_VERY_LOW:
    return "VERY_LOW";
```

La consola puede mostrar el nuevo significado aunque la enumeración siga
privada. El módulo expone texto, no el detalle de representación interna.

---

## 4. Clasificación inicial sin histéresis

### 4.1 Por qué existe `LEVEL_UNKNOWN`

Después del arranque, una tara o un reinicio del indicador, todavía no hay un
nivel anterior válido:

```text
current_level = LEVEL_UNKNOWN
```

La histéresis responde a una pregunta que incluye historia:

```text
¿venimos desde abajo o desde arriba?
```

En `UNKNOWN` no existe esa historia. La primera medida debe clasificarse
directamente.

### 4.2 `select_initial_level()`

El primer commit extrae la selección inicial:

```cpp
static level_state_t select_initial_level(
    float weight_grams
)
```

Sus decisiones son:

```text
peso < 100   → VERY_LOW
peso < 500   → LOW
peso < 1000  → MEDIUM
en otro caso → HIGH
```

Las condiciones se evalúan en orden. Llegar al segundo `if` implica que el
primero fue falso.

### 4.3 Límites exactos al inicializar

| Peso inicial | Estado |
| ---: | --- |
| `99.99 g` | `VERY_LOW` |
| `100.00 g` | `LOW` |
| `499.99 g` | `LOW` |
| `500.00 g` | `MEDIUM` |
| `999.99 g` | `MEDIUM` |
| `1000.00 g` | `HIGH` |

El operador `<` hace que el valor exactamente igual al umbral pertenezca al
estado superior.

### 4.4 Por qué no se aplica la banda completa al inicio

Entre `80` y `120 g`, la histéresis permite conservar `VERY_LOW` o `LOW` según
el estado previo. Desde `UNKNOWN` ambos serían posibles. El firmware necesita
una regla determinista y usa el umbral nominal `100 g`.

---

## 5. La histéresis como memoria

### 5.1 Un único umbral oscilaría

Sin histéresis:

```text
99.9 g  → VERY_LOW
100.1 g → LOW
99.8 g  → VERY_LOW
100.2 g → LOW
```

Ruido, vibración y resolución de medida podrían cambiar el estado continuamente.

### 5.2 Dos fronteras para una transición

La configuración mantiene:

```cpp
static const float LEVEL_HYSTERESIS_GRAMS = 20.0F;
```

Para la frontera nominal de `100 g`:

```text
VERY_LOW → LOW: 100 + 20 = 120 g o más
LOW → VERY_LOW: 100 - 20 = 80 g o menos
```

Entre `80` y `120 g` se conserva el estado previo.

### 5.3 La salida ya no es una función solo del peso

Con histéresis no basta con escribir:

```text
nivel = f(peso)
```

La relación real es:

```text
nivel_nuevo = f(peso_actual, nivel_anterior)
```

Por eso `current_level` debe permanecer en SRAM entre llamadas.

### 5.4 Bandas completas

| Umbral | Bajada | Subida | Banda de memoria |
| ---: | ---: | ---: | ---: |
| `100 g` | `≤ 80 g` | `≥ 120 g` | `(80, 120)` |
| `500 g` | `≤ 480 g` | `≥ 520 g` | `(480, 520)` |
| `1000 g` | `≤ 980 g` | `≥ 1020 g` | `(980, 1020)` |

Los extremos se incluyen en la transición porque el código usa `<=` y `>=`.

---

## 6. Tabla completa de transiciones

La máquina no solo permite pasar al vecino. Puede saltar directamente cuando
la carga cambia de forma grande.

| Estado actual | Condición comprobada | Estado siguiente |
| --- | --- | --- |
| `VERY_LOW` | `peso >= 1020` | `HIGH` |
| `VERY_LOW` | `peso >= 520` | `MEDIUM` |
| `VERY_LOW` | `peso >= 120` | `LOW` |
| `VERY_LOW` | cualquier otro valor | se conserva |
| `LOW` | `peso >= 1020` | `HIGH` |
| `LOW` | `peso >= 520` | `MEDIUM` |
| `LOW` | `peso <= 80` | `VERY_LOW` |
| `LOW` | cualquier otro valor | se conserva |
| `MEDIUM` | `peso >= 1020` | `HIGH` |
| `MEDIUM` | `peso <= 80` | `VERY_LOW` |
| `MEDIUM` | `peso <= 480` | `LOW` |
| `MEDIUM` | cualquier otro valor | se conserva |
| `HIGH` | `peso <= 80` | `VERY_LOW` |
| `HIGH` | `peso <= 480` | `LOW` |
| `HIGH` | `peso <= 980` | `MEDIUM` |
| `HIGH` | cualquier otro valor | se conserva |

### 6.1 El orden de los `if` importa

Desde `HIGH`, un peso de `50 g` cumple simultáneamente:

```text
peso <= 80
peso <= 480
peso <= 980
```

La condición más extrema se comprueba primero, por lo que el resultado es
`VERY_LOW`. Si se comprobase primero `peso <= 980`, la máquina se detendría en
`MEDIUM`, aunque casi toda la carga hubiese desaparecido.

### 6.2 Saltos directos

Una máquina de niveles no debe obligar a pasar una iteración por cada estado:

```text
50 g → 1100 g
```

puede convertirse directamente en:

```text
VERY_LOW → HIGH
```

Eso hace que la salida represente la medida actual en la misma actualización.

### 6.3 Ejemplos con historia

```text
estado previo VERY_LOW + 110 g → conserva VERY_LOW
estado previo LOW      + 110 g → conserva LOW
```

Mismo peso, distinto resultado. No es una contradicción: es la definición de
histéresis.

---

## 7. Del nivel lógico a los LED

### 7.1 `set_level_leds()`

Esta función privada traduce estado y fase a la interfaz física común:

```cpp
indicator_leds_set(low_on, medium_on, high_on);
```

No conoce pines ni llama directamente a `digitalWrite()`. Esa responsabilidad
permanece en `indicator_leds`.

### 7.2 Primera versión provisional

En `50e3c54`, `VERY_LOW` y `LOW` comparten el mismo bloque del `switch`:

```cpp
case LEVEL_VERY_LOW:
case LEVEL_LOW:
    indicator_leds_set(true, false, false);
    break;
```

Es sintaxis válida: ambos `case` conducen al mismo conjunto de sentencias.

### 7.3 Qué podía comprobarse ya

Aunque físicamente los dos estados parecían iguales, la consola podía mostrar:

```text
Level: VERY_LOW
```

Eso permitía validar por separado:

- Umbral inicial.
- Transiciones.
- Histéresis.
- Nombre del estado.
- Saltos directos.

El segundo commit solo tendría que cambiar la dimensión temporal de la salida.

---

## 8. Segundo commit: parpadeo no bloqueante

### 8.1 Referencia

```text
4b06ca0 — Add blinking very-low warning
```

Modifica los mismos cuatro archivos y añade:

- Periodo del aviso.
- Fase visual.
- Instante del último cambio.
- Inicialización visual al entrar en un nivel.
- Actualización periódica del efecto.
- Llamada cooperativa desde `app_update()`.

### 8.2 Configuración temporal

```cpp
static const unsigned long
    VERY_LOW_BLINK_PERIOD_MS = 250UL;
```

El comentario de producción aclara que el LED cambia de estado cada `250 ms`.
Por tanto:

```text
250 ms encendido
+ 250 ms apagado
= 500 ms por ciclo completo
```

El nombre contiene `PERIOD`, pero técnicamente el valor funciona como tiempo
entre transiciones o semiperiodo del ciclo completo.

### 8.3 Frecuencias diferenciadas

`v0.4` contiene tres escalas visuales:

| Uso | Tiempo entre cambios | Significado |
| --- | ---: | --- |
| `VERY_LOW` | `250 ms` | Aviso normal crítico |
| Espera de calibración | `500 ms` | Sistema esperando al usuario |
| Resultado de operación | `150 ms` | Destellos temporales de éxito/error |

La frecuencia ayuda a distinguir significados incluso cuando se reutiliza el
mismo LED.

---

## 9. Estado mínimo de un parpadeo

Un efecto periódico no bloqueante necesita responder tres preguntas:

```text
¿está activo?
¿en qué fase está?
¿cuándo cambió por última vez?
```

### 9.1 Actividad

No se crea otro `bool` para indicar actividad. Se reutiliza:

```cpp
current_level == LEVEL_VERY_LOW
```

El propio estado lógico decide si el patrón debe ejecutarse.

### 9.2 Fase

```cpp
static bool very_low_led_on = false;
```

Significa:

```text
true  → fase encendida
false → fase apagada
```

No significa que el nivel esté o no muy bajo.

### 9.3 Referencia temporal

```cpp
static unsigned long
    last_very_low_blink_change_ms = 0UL;
```

Guarda el valor de `millis()` cuando la fase cambió por última vez. No es un
reloj independiente ni un temporizador de hardware reservado al módulo: es una
fotografía de una base de tiempo compartida.

### 9.4 Por qué son `static`

Las variables deben sobrevivir al retorno de la función y permanecer privadas
en el archivo. Unas variables automáticas locales se destruirían lógicamente al
salir y no podrían recordar la fase siguiente.

No son `volatile` porque el código del módulo las lee y escribe desde el flujo
principal, no desde una interrupción. El contador interno usado por `millis()`
sí requiere tratamiento especial dentro del core Arduino.

---

## 10. Entrar en un estado visual

### 10.1 `start_level_visual()`

La función privada se ejecuta al entrar en un nivel nuevo:

```cpp
static void start_level_visual(level_state_t level)
```

Si el nivel es `VERY_LOW`:

1. Coloca la fase en encendida.
2. Guarda el tiempo actual.
3. Aplica inmediatamente la salida.

Si es otro nivel:

1. Limpia la fase intermitente.
2. Aplica la salida fija correspondiente.

### 10.2 Comenzar encendido

```cpp
very_low_led_on = true;
```

Entrar en `VERY_LOW` produce una indicación inmediata. Si comenzase apagado, el
usuario podría pasar hasta `250 ms` sin ver ninguna salida justo cuando aparece
la condición crítica.

### 10.3 Reiniciar el origen temporal

```cpp
last_very_low_blink_change_ms = millis();
```

El primer intervalo se mide desde la transición real a `VERY_LOW`. Un valor
antiguo podría hacer que la primera fase se apagase casi inmediatamente.

### 10.4 Limpiar al abandonar `VERY_LOW`

```cpp
very_low_led_on = false;
```

Los niveles fijos no usan la fase, pero reiniciarla conserva una invariante
sencilla:

```text
si current_level != VERY_LOW
→ very_low_led_on == false
```

La lógica no depende estrictamente de esa igualdad, pero facilita razonar y
diagnosticar el estado interno.

---

## 11. Detectar una transición real

### 11.1 Fotografía del estado anterior

Antes del `switch` aparece:

```cpp
const level_state_t previous_level =
    current_level;
```

`const` impide modificar accidentalmente la copia. Después de evaluar las
transiciones se compara:

```cpp
if (current_level != previous_level)
```

### 11.2 Reiniciar solo cuando cambia

Solo entonces se ejecuta:

```cpp
start_level_visual(current_level);
```

Si la medida permanece en `VERY_LOW`, la clasificación no reinicia el patrón.
La función temporal puede acumular los `250 ms` necesarios.

### 11.3 El error sutil que se evita

Supongamos que el HX711 entrega una muestra cada pocos milisegundos y cada una
ejecuta:

```cpp
very_low_led_on = true;
last_change = millis();
```

El origen temporal se movería constantemente hacia el presente:

```text
tiempo transcurrido ≈ 0
```

La condición del parpadeo nunca vencería y el LED quedaría fijo. Distinguir
«actualizar el estado» de «entrar en el estado» evita ese fallo.

### 11.4 `UNKNOWN` es un caso especial

Al recibir la primera medida no existe `previous_level` útil. La rama inicial:

```cpp
select_initial_level()
→ start_level_visual()
→ return
```

clasifica e inicia la salida en una única operación.

---

## 12. `level_indicator_update_visual()` paso a paso

### 12.1 Filtrar estados sin efecto temporal

```cpp
if (current_level != LEVEL_VERY_LOW)
{
    return;
}
```

Un retorno temprano evita trabajo innecesario. `LOW`, `MEDIUM`, `HIGH` y
`UNKNOWN` no necesitan modificar periódicamente su salida.

### 12.2 Capturar el instante

```cpp
const unsigned long now = millis();
```

Se consulta una vez y se guarda en una variable local inmutable. Así todas las
operaciones de esta actualización usan la misma fotografía temporal.

### 12.3 Comprobar, no esperar

```cpp
if ((now - last_very_low_blink_change_ms) <
    VERY_LOW_BLINK_PERIOD_MS)
{
    return;
}
```

Si faltan milisegundos, la función no los consume. Devuelve el control a
`app_update()`. En futuras iteraciones volverá a comprobar.

### 12.4 Registrar el cambio

```cpp
last_very_low_blink_change_ms = now;
```

El instante actual se convierte en referencia para la fase siguiente.

### 12.5 Invertir la fase

```cpp
very_low_led_on = !very_low_led_on;
```

El operador `!` es negación lógica:

```text
!true  → false
!false → true
```

### 12.6 Aplicar la salida

```cpp
set_level_leds(current_level);
```

La fase solo vive en SRAM hasta esta llamada. `set_level_leds()` la traduce a
una orden física mediante `indicator_leds_set()`.

---

## 13. Bloqueante frente a no bloqueante

### 13.1 Solución bloqueante mínima

Un ejemplo aislado podría usar:

```cpp
digitalWrite(LOW_LEVEL_LED_PIN, HIGH);
delay(250);
digitalWrite(LOW_LEVEL_LED_PIN, LOW);
delay(250);
```

El LED parpadearía, pero el flujo principal permanecería dentro de esas esperas.

### 13.2 Qué se retrasa

Durante los `500 ms` del ejemplo, la aplicación no podría avanzar por sus
llamadas ordinarias a:

- `process_serial_commands()`.
- `button_was_pressed()`.
- `scale_read_weight()`.
- `print_weight_periodically()`.
- `operation_indicator_update()`.

Las interrupciones habilitadas pueden seguir ejecutándose durante `delay()`,
pero eso no hace que el código normal de `app_update()` progrese.

### 13.3 Solución cooperativa

El patrón real hace:

```text
si no venció el intervalo
→ return

si venció
→ cambiar una fase
→ return
```

Cada función avanza un paso pequeño y entrega el procesador al siguiente trabajo.

### 13.4 No es paralelismo

El ATmega328P sigue ejecutando una instrucción del flujo principal cada vez. La
apariencia de simultaneidad surge porque las tareas se atienden con frecuencia:

```text
patrón de operación
→ comandos
→ botones
→ medida
→ parpadeo de nivel
→ impresión
→ repetir
```

No hay hilos, sistema operativo ni un segundo núcleo.

### 13.5 No todo `v0.4` es no bloqueante

La mejora se limita al aviso `VERY_LOW`. Continúan existiendo operaciones
bloqueantes heredadas, por ejemplo:

- La espera de arranque `delay(3000)`.
- La tara de varias muestras.
- Algunas lecturas agrupadas del HX711.
- Los bucles de error fatal con `delay(1000)`.

Por tanto, la afirmación exacta es:

```text
el parpadeo VERY_LOW es no bloqueante
```

No:

```text
todo el firmware es completamente no bloqueante
```

---

## 14. Cómo funciona `millis()` conceptualmente

### 14.1 Base de tiempo compartida

En el core Arduino para AVR, un temporizador de hardware genera interrupciones
periódicas. El código del core acumula el paso del tiempo y `millis()` devuelve
los milisegundos transcurridos desde que comenzó el programa.

El módulo no configura directamente ese temporizador. Consume el servicio que
proporciona Arduino.

### 14.2 Tipo devuelto

La API devuelve `unsigned long`. En el AVR usado por este proyecto es un entero
sin signo de `32 bits`:

```text
0 ... 4 294 967 295
```

Después vuelve a cero por aritmética modular.

### 14.3 Tiempo aproximado hasta el rollover

```text
4 294 967 296 ms
÷ 1000
÷ 60
÷ 60
÷ 24
≈ 49.71 días
```

Un equipo encendido continuamente puede alcanzar ese punto; no es un caso
puramente teórico.

### 14.4 Lectura consistente

En un AVR de 8 bits, leer una cantidad de 32 bits requiere varias operaciones.
La implementación del core protege su fotografía frente a la interrupción que
actualiza el contador. El módulo recibe un valor coherente sin tener que acceder
a la variable interna.

### 14.5 Resolución no implica precisión perfecta

Que la interfaz exprese milisegundos no garantiza que cada llamada ocurra
exactamente en el milisegundo deseado. La ejecución de otras funciones,
interrupciones, latencia de medida y granularidad del temporizador introducen
variación.

---

## 15. Resta modular y desbordamiento

### 15.1 La comparación insegura

Un enfoque tentador sería:

```cpp
if (now >= last_change + period)
```

La suma puede desbordarse cerca del máximo y producir una fecha numéricamente
pequeña, complicando la comparación absoluta.

### 15.2 Patrón utilizado

```cpp
if ((now - last_change) < period)
{
    return;
}
```

Los enteros sin signo realizan la resta módulo `2^32`. Si el contador cruza de
su máximo a cero, la diferencia todavía representa el tiempo corto transcurrido.

### 15.3 Ejemplo reducido de ocho bits

Imaginemos un contador `uint8_t` que solo llega a `255`:

```text
last = 250
now  = 5 después del rollover
```

En aritmética modular:

```text
5 - 250 mod 256 = 11
```

Han transcurrido exactamente once ticks:

```text
250 → 251 → 252 → 253 → 254 → 255 → 0 → 1 → 2 → 3 → 4 → 5
```

### 15.4 Condición de validez práctica

El método presupone que se comprueba con suficiente frecuencia y que no se
intenta distinguir un retraso superior a una vuelta completa del contador. Un
periodo de `250 ms` está inmensamente lejos de ese límite.

### 15.5 Por qué no se usa `abs()`

El rollover no es un valor negativo que deba corregirse. Convertir a un tipo
con signo o aplicar valor absoluto puede introducir overflow y destruir la
propiedad modular. La resta se mantiene en el mismo tipo sin signo de
`millis()`.

---

## 16. Periodo, frecuencia y ciclo de trabajo

### 16.1 Tiempo entre cambios

El código alterna cada:

```text
250 ms = 0.25 s
```

### 16.2 Periodo del ciclo completo

Una secuencia completa necesita dos fases:

```text
ON  durante 250 ms
OFF durante 250 ms
```

Por tanto:

```text
T = 0.25 s + 0.25 s = 0.5 s
```

### 16.3 Frecuencia

La frecuencia del ciclo completo es:

```text
f = 1 / T = 1 / 0.5 s = 2 Hz
```

El código realiza cuatro cambios de fase por segundo, pero el patrón completo
se repite dos veces por segundo.

### 16.4 Ciclo de trabajo

El LED permanece encendido la mitad del ciclo:

```text
duty cycle = 250 / 500 = 0.5 = 50 %
```

No se usa PWM. Es una conmutación lenta controlada por software.

### 16.5 El nombre puede inducir a error

`VERY_LOW_BLINK_PERIOD_MS` vale `250`, aunque el periodo matemático completo es
`500 ms`. La documentación de producción elimina la ambigüedad diciendo «changes
state every 250 ms». Un nombre más exacto podría haber sido:

```text
VERY_LOW_BLINK_TOGGLE_INTERVAL_MS
```

No se cambia aquí porque la lección estudia el código histórico real.

---

## 17. Jitter, retraso y deriva

### 17.1 La función no se ejecuta exactamente al vencer

Si el plazo vence a `1250 ms`, pero `app_update()` llega a la comprobación a
`1263 ms`, el cambio ocurre `13 ms` tarde.

Esto es jitter o variación temporal alrededor del instante ideal.

### 17.2 Política de `last = now`

El firmware registra:

```cpp
last_very_low_blink_change_ms = now;
```

El siguiente cambio se programa conceptualmente `250 ms` después del instante
real, no del instante ideal anterior.

Ejemplo:

```text
ideal:  1000, 1250, 1500, 1750...
real:   1000, 1263, 1517, 1771...
```

Los retrasos pueden desplazar lentamente la fase.

### 17.3 Alternativa `last += interval`

Otra política sería:

```cpp
last_change += interval;
```

Conserva la rejilla temporal ideal y reduce deriva media, pero si el código
llega muy tarde puede necesitar recuperar pasos perdidos. Una implementación
debe decidir si:

- Ejecuta varios cambios para ponerse al día.
- Ejecuta uno y conserva atraso.
- Omite fases antiguas.

`v0.4` elige explícitamente una reanudación simple desde `now`. Para un aviso
humano lento es una decisión razonable.

### 17.4 No hay garantía de tiempo real duro

El patrón requiere respuesta visual aproximada, no un flanco con deadline
industrial estricto. Si una tarea bloquea durante más de `250 ms`, el LED
cambiará tarde. La arquitectura no garantiza una latencia máxima formal.

### 17.5 No se recuperan todas las fases perdidas

Si transcurrieron `900 ms`, la siguiente llamada invierte una sola vez. No
ejecuta tres o cuatro conmutaciones rápidas. Eso evita una ráfaga visual y
reanuda el patrón desde el presente.

---

## 18. Integración en `app_update()`

### 18.1 Punto de llamada

Al final del flujo normal se añade:

```cpp
update_weight_measurement();
level_indicator_update_visual();
print_weight_periodically();
```

`update_weight_measurement()` puede cambiar el nivel. Inmediatamente después,
la actualización visual atiende la fase temporal que corresponda.

### 18.2 Clasificación y efecto son dos llamadas

Dentro de la medida:

```text
scale_read_weight()
→ level_indicator_update(peso)
```

Luego:

```text
level_indicator_update_visual()
```

La primera llamada decide «qué nivel». La segunda pregunta «si la
representación temporal de ese nivel debe avanzar ahora».

### 18.3 Se llama incluso si no llegó una muestra nueva

Si `scale_read_weight()` devuelve `false`, `update_weight_measurement()` retorna,
pero `app_update()` continúa hasta `level_indicator_update_visual()`.

Si ya existía un estado `VERY_LOW`, el LED puede seguir parpadeando aunque esa
iteración concreta no haya producido una medida. El efecto no depende de recibir
una muestra exactamente cada `250 ms`.

### 18.4 Orden respecto a la impresión

La actualización visual ocurre antes de `print_weight_periodically()`. Una
impresión serie larga puede retrasar la siguiente iteración, pero el cambio que
ya correspondía se aplica primero.

---

## 19. Propiedad y prioridad de los LED

### 19.1 Un único hardware, varios significados

Los tres pines físicos pueden representar:

- Nivel normal.
- Tara en progreso.
- Espera del cero de calibración.
- Espera de masa patrón.
- Resultado de éxito.
- Resultado de error.

`indicator_leds` es el escritor físico común, pero no decide cuál de esos
significados tiene prioridad.

### 19.2 La prioridad está codificada por retornos

El orden simplificado de `app_update()` es:

```text
1. actualizar operation_indicator
2. si hay resultado temporal → return
3. procesar Serial
4. si comenzó resultado temporal → return
5. si hay calibración activa → atenderla y return
6. atender botones normales
7. medir
8. actualizar visual normal de nivel
9. imprimir
```

Los retornos impiden que el nivel normal sobrescriba los LED mientras otra
operación los posee.

### 19.3 Prioridad conceptual

```text
resultado temporal de operación
        ↓ prioridad mayor
flujo activo de calibración/tara
        ↓
indicación normal del nivel
```

No existe un árbitro genérico ni un objeto de exclusión. `app` coordina el orden
porque conoce el modo global de operación.

### 19.4 Qué ocurre durante calibración

La rama activa de calibración retorna antes de llegar a
`level_indicator_update_visual()`. El patrón de nivel queda pausado y el
`operation_indicator` controla los LED.

Además, los flujos de calibración reinician el indicador de nivel cuando la
medida anterior deja de ser válida. Al reanudar, la próxima medida selecciona
un nivel inicial y arranca su representación desde una fase conocida.

### 19.5 Compartir el LED LOW no mezcla estados

El LED LOW puede parpadear por al menos dos razones:

```text
VERY_LOW
espera del cero de calibración
```

Las frecuencias son distintas y, más importante, la aplicación solo permite
que un productor escriba en cada momento. La salida física por sí sola no es
la fuente de verdad; lo son los estados internos de los módulos.

---

## 20. Dependencias y arquitectura

### 20.1 Dependencias de `level_indicator`

En `v0.4`:

```text
level_indicator
├── config
├── indicator_leds
└── Arduino.h / millis()
```

El módulo conoce política, salida física abstracta dentro del proyecto y base
de tiempo Arduino.

### 20.2 `Arduino.h` reaparece

En el primer commit se elimina `#include <Arduino.h>` de
`level_indicator.cpp`, porque ya no escribe pines directamente. El segundo debe
reintroducirlo para declarar `millis()`.

Esto muestra que eliminar una dependencia GPIO no elimina automáticamente toda
dependencia de plataforma.

### 20.3 La futura HAL

Más adelante el proyecto introducirá una interfaz de tiempo. Conceptualmente:

```text
v0.4
level_indicator → millis() de Arduino

etapa HAL
level_indicator → hal_time_millis()
                     ↓
               backend Arduino o AVR
```

La necesidad futura ya puede observarse aquí, pero no debe reescribirse el
historial para anticiparla.

### 20.4 Responsabilidad que permanece bien separada

`level_indicator` no conoce:

- Pines D5, D6 o D7.
- `digitalWrite()`.
- Calibración EEPROM.
- Protocolo HX711.
- Comandos serie.

Solo clasifica nivel y controla su representación normal mediante la interfaz
de LED compartida.

---

## 21. Qué ocurre en memoria

### 21.1 Estado estático

El módulo añade en SRAM:

```cpp
static bool very_low_led_on;
static unsigned long last_very_low_blink_change_ms;
```

Conceptualmente son al menos un byte y cuatro bytes de datos, aunque el mapa
final depende de alineación, optimización y de cómo el enlazador coloque las
secciones.

### 21.2 Estado lógico existente

```cpp
static level_state_t current_level;
```

La enumeración representa un valor entero. Su tamaño exacto es decisión del
compilador y sus opciones; no debe asumirse únicamente por contar estados.

### 21.3 Variables automáticas

Dentro de las funciones aparecen:

```cpp
const level_state_t previous_level;
const unsigned long now;
```

Tienen duración automática durante la llamada. El optimizador puede mantenerlas
en registros o evitar materializarlas en SRAM como posiciones independientes.

### 21.4 Constantes temporales

`VERY_LOW_BLINK_PERIOD_MS` y los umbrales son `static const` en `config.h`.
Cada unidad de traducción que los use ve su propia definición con linkage
interno, aunque el compilador puede incorporarlos como inmediatos sin reservar
una variable accesible en SRAM.

### 21.5 No hay asignación dinámica

El aviso no usa:

- `new`.
- `malloc()`.
- `String` dinámico.
- Contenedores de tamaño variable.

Su estado tiene tamaño fijo y conocido en compilación.

---

## 22. Recorrido temporal completo

Supongamos que el sistema estaba en `LOW` y la nueva medida baja a `70 g`.

### 22.1 Transición

```text
level_indicator_update(70)
previous_level = LOW
70 <= 80
current_level = VERY_LOW
current_level != previous_level
```

### 22.2 Inicio visual

```text
very_low_led_on = true
last_change = millis()
LED LOW = ON
```

### 22.3 Iteraciones antes del plazo

Durante las siguientes llamadas:

```text
elapsed < 250
→ return
```

El LED permanece encendido y el resto de la aplicación continúa.

### 22.4 Primer cambio

Cuando:

```text
elapsed >= 250
```

ocurre:

```text
last_change = now
very_low_led_on = false
LED LOW = OFF
```

### 22.5 Segundo cambio

Al vencer otros `250 ms`:

```text
very_low_led_on = true
LED LOW = ON
```

Se ha completado un ciclo de aproximadamente `500 ms`.

### 22.6 Salida de `VERY_LOW`

Si el peso sube a `130 g`:

```text
130 >= 120
→ LOW
→ very_low_led_on = false
→ LED LOW = ON fijo
```

El mismo LED deja de alternar sin necesidad de apagarlo visiblemente durante
la transición.

---

## 23. Secuencias de prueba de la histéresis

### 23.1 Entrada inicial

```text
reset
90  → VERY_LOW
```

### 23.2 Subida alrededor de 100 g

```text
90  → VERY_LOW
100 → VERY_LOW
119 → VERY_LOW
120 → LOW
```

### 23.3 Bajada alrededor de 100 g

```text
130 → LOW
100 → LOW
81  → LOW
80  → VERY_LOW
```

### 23.4 Salto grande ascendente

```text
50 → VERY_LOW
600 → MEDIUM
1100 → HIGH
```

Cada muestra puede saltar directamente al estado compatible.

### 23.5 Salto grande descendente

```text
1100 → HIGH
450  → LOW
50   → VERY_LOW
```

### 23.6 Igual valor con historia distinta

```text
reset + 100 → LOW
VERY_LOW + 100 → VERY_LOW
LOW + 100 → LOW
```

La primera línea usa clasificación inicial; las otras usan histéresis.

---

## 24. Errores conceptuales que debemos evitar

### 24.1 «Cuatro estados necesitan cuatro LED»

Falso. Una salida puede codificar más de un significado mediante patrón y
tiempo.

### 24.2 «Cuando el LED está apagado, ya no estamos en `VERY_LOW`»

Falso. Apagado es una fase visual dentro del mismo estado lógico.

### 24.3 «`250 ms` es el periodo completo»

En este código es el tiempo entre cambios. El ciclo ON/OFF completo dura
aproximadamente `500 ms`.

### 24.4 «No bloqueante significa paralelo»

Falso. Las tareas cooperan en un único flujo y se intercalan mediante llamadas
cortas.

### 24.5 «`millis()` nunca desborda»

Falso. El contador de 32 bits vuelve a cero aproximadamente cada `49.71 días`.

### 24.6 «Al desbordarse, hay que reiniciar el microcontrolador»

Falso. La resta sin signo permite medir intervalos cortos a través del rollover.

### 24.7 «La histéresis es sumar 20 g siempre»

Falso. Se suma al subir y se resta al bajar; la dirección depende del estado
anterior.

### 24.8 «Un peso de 100 g siempre produce el mismo estado»

Falso después de inicializar: puede conservar `VERY_LOW` o `LOW` según la
historia.

### 24.9 «`level_indicator_update()` debe escribir siempre los LED»

Falso en `v0.4`. Si el estado no cambia, reiniciar la representación rompería
el temporizador del parpadeo.

### 24.10 «La variable de fase debería ser `volatile`»

No en esta arquitectura. Solo la manipula el flujo ordinario del módulo. Usar
`volatile` no convierte una variable en segura ni necesaria para interrupciones.

### 24.11 «Todos los patrones visuales se ejecutan simultáneamente»

Falso. `app` establece prioridad y retorna antes de actualizar el nivel cuando
una operación posee los LED.

### 24.12 «El commit documental no pertenece a la versión»

Sí pertenece al hito histórico porque el tag final apunta al commit que deja
registrado el estado y la siguiente etapa, aunque no altere el binario.

---

## 25. Diagnóstico de fallos frecuentes

### 25.1 `VERY_LOW` aparece por Serial, pero el LED queda fijo

Comprobar:

1. Que se incorporó `4b06ca0`, no solo `50e3c54`.
2. Que `app_update()` llama a `level_indicator_update_visual()`.
3. Que no hay calibración u otro patrón activo.
4. Que el bucle principal continúa ejecutándose.

### 25.2 El LED se queda siempre encendido

Una causa posible es llamar a `start_level_visual()` en cada medida. Eso vuelve
a colocar `very_low_led_on = true` y reinicia el instante antes de vencer.

### 25.3 El LED cambia demasiado lento o de forma irregular

Buscar operaciones bloqueantes largas, lecturas del HX711 que esperen,
impresiones serie excesivas o llamadas poco frecuentes a `app_update()`.

### 25.4 Oscila entre `VERY_LOW` y `LOW`

Verificar que las transiciones sean:

```text
subir: >= 120
bajar: <= 80
```

y que `current_level` no se reinicie a `UNKNOWN` con cada muestra.

### 25.5 Entra en `LOW` al arrancar con exactamente 100 g

Es el comportamiento histórico esperado: la selección inicial usa `< 100` para
`VERY_LOW`; la igualdad pasa a `LOW`.

### 25.6 Después de calibrar no vuelve inmediatamente al patrón anterior

La calibración invalida la medida y reinicia el nivel. Debe llegar una nueva
medida para seleccionar el estado y arrancar su representación.

### 25.7 El patrón de nivel pisa los destellos de error

Revisar los retornos tempranos de `app_update()`. Mientras
`operation_indicator_is_temporary_active()` sea verdadero, el código no debe
llegar a `level_indicator_update_visual()`.

### 25.8 Error de compilación: `millis` no está declarado

`level_indicator.cpp` necesita la declaración aportada por `Arduino.h` en esta
etapa. La futura HAL cambiará la dependencia, pero `v0.4` todavía usa Arduino.

### 25.9 Funciona al principio y falla tras muchos días

Buscar comparaciones de tiempo absolutas introducidas durante modificaciones.
El código histórico usa resta de `unsigned long`, que soporta el rollover para
estos intervalos.

---

## 26. Limitaciones y deuda técnica

### 26.1 Umbrales provisionales

Los valores `100`, `500` y `1000 g` están compilados. Todavía no existe una
configuración persistente o una interfaz de usuario para cambiarlos.

### 26.2 Un peso negativo se clasifica como `VERY_LOW`

La selección solo compara magnitudes. Una lectura negativa grande por deriva,
montaje o tara incorrecta activa el aviso crítico; no existe estado específico
de medida inválida o under-range.

### 26.3 Dependencia directa de Arduino

La llamada a `millis()` impide compilar el módulo como lógica completamente
independiente sin proporcionar el core o un sustituto. Esta deuda motiva la HAL
posterior.

### 26.4 Sin pruebas nativas todavía

El repositorio de producción aún no contiene la infraestructura que aparecerá
en `v0.7-native-unit-tests`. Las fronteras, saltos y rollover se validan mediante
revisión, compilación y pruebas físicas/manuales en esta etapa.

### 26.5 Tiempo consultado internamente

Como la función llama a `millis()` por sí misma, una prueba determinista no
puede pasarle directamente un instante. Una interfaz de tiempo o un parámetro
harían más sencillo simular secuencias exactas.

### 26.6 Política visual distribuida

El nivel y el indicador de operaciones poseen máquinas temporales separadas;
`app` coordina prioridad mediante control de flujo. Funciona para esta escala,
pero aumentar muchos productores de patrones podría justificar un árbitro o
compositor visual más explícito.

### 26.7 Operaciones bloqueantes heredadas

El parpadeo coopera, pero otras llamadas aún pueden retrasarlo. La etapa futura
`v0.15-remove-arduino-delay` eliminará otra dependencia de espera, pero incluso
eso no convierte automáticamente todas las lecturas en tiempo real duro.

### 26.8 `period` frente a `toggle interval`

El nombre de la constante podría describir con más precisión el semiperiodo.
La documentación compensa la ambigüedad, pero un nombre exacto reduce carga
mental.

---

## 27. Tercer commit y cierre del hito

### 27.1 Referencia

```text
10c4f21 — Update project seed. v0.4: very low warning level added.
```

Solo modifica:

```text
docs/project-seed.md
```

### 27.2 Qué registra

Documenta:

- Cuatro estados de nivel.
- Histéresis entre todos ellos.
- Parpadeo no bloqueante.
- Frecuencias visuales diferenciadas.
- Prioridad de operaciones sobre nivel normal.
- Umbrales provisionales.
- Fronteras exactas de `80` y `120 g`.
- Próxima gran etapa educativa.

### 27.3 Tag anotado

El objeto del tag es:

```text
d4b0da9364dd4a565eb0c4e2106972dc9f3b514d
```

y apunta al commit:

```text
10c4f212bd565145e62c6aea1e7bb692d3dbd74d
```

Esta diferencia ilustra que un tag anotado es un objeto Git propio; el árbol de
fuentes corresponde al commit al que apunta.

### 27.4 La siguiente necesidad

Una vez cerrado el comportamiento de producto, el roadmap pasa al control de
dependencias. La siguiente lección estudia:

```text
v0.5-custom-hx711-driver
```

y comienza en:

```text
63ffd9b — docs: define custom HX711 driver design
```

El objetivo será sustituir la biblioteca de Bogde por una implementación propia
basada en el protocolo del HX711.

---

## 28. Mapa de llamadas de `v0.4`

Durante operación normal:

```text
loop()
└── app_update()
    ├── operation_indicator_update()
    ├── process_serial_commands()
    ├── process_calibration_button()
    ├── button_was_pressed()
    ├── update_weight_measurement()
    │   ├── scale_read_weight()
    │   └── level_indicator_update(weight)
    │       ├── select_initial_level() [si UNKNOWN]
    │       └── start_level_visual() [si cambia]
    ├── level_indicator_update_visual()
    │   └── set_level_leds() [si vence el intervalo]
    │       └── indicator_leds_set()
    └── print_weight_periodically()
```

La relación importante es:

```text
medida decide estado
tiempo decide fase
fase decide salida física
```

---

## 29. Fuente anotada: orden de estudio

La carpeta `annotated-source/` contiene el árbol completo de `v0.4`. Un orden
útil es:

1. `config.h`
2. `indicator_leds.h`
3. `indicator_leds.cpp`
4. `level_indicator.h`
5. `level_indicator.cpp`
6. `app.cpp`
7. `operation_indicator.h`
8. `operation_indicator.cpp`
9. Resto de módulos heredados
10. `main.cpp`
11. `platformio.ini`

### 29.1 `config.h`

Localiza:

- `VERY_LOW_BLINK_PERIOD_MS`.
- `VERY_LOW_LOW_THRESHOLD_GRAMS`.
- `LEVEL_HYSTERESIS_GRAMS`.
- Los otros periodos visuales para compararlos.

### 29.2 `level_indicator.cpp`

Separa mentalmente cuatro bloques:

```text
estado
→ transición lógica
→ fase temporal
→ escritura de salida
```

### 29.3 `app.cpp`

No intentes leer primero las más de 800 líneas en orden. Empieza por
`app_update()` y sigue únicamente las llamadas relevantes al nivel. Después
vuelve a `app_init()` para ver los mensajes y la inicialización.

### 29.4 Archivos sin cambios funcionales

La copia incluye los módulos de calibración, botón, báscula e indicadores para
que el tag pueda estudiarse como programa completo. No significa que todos se
modificasen en esta etapa. El historial exacto limita el cambio funcional a
cuatro archivos y el cierre documental a `project-seed.md`.

---

## 30. Validación histórica y técnica

### 30.1 Historia

Comprobar:

```bash
git log --reverse --oneline \
  v0.3-persistent-calibration..v0.4-very-low-warning
```

Debe mostrar los tres commits de la tabla inicial.

### 30.2 Diferencia total

```bash
git diff --stat \
  v0.3-persistent-calibration..v0.4-very-low-warning
```

El cambio histórico afecta a:

```text
docs/project-seed.md
src/app.cpp
src/config.h
src/level_indicator.cpp
src/level_indicator.h
```

### 30.3 Inspección por commit

```bash
git show 50e3c54
git show 4b06ca0
git show 10c4f21
```

No debemos atribuir el parpadeo al primer commit ni los cambios de firmware al
tercero.

### 30.4 Compilación

En una copia del repositorio de producción recuperada desde el tag:

```bash
git switch --detach v0.4-very-low-warning
pio run -e nanoatmega328new
```

Conviene hacerlo en una rama temporal o worktree si existe trabajo no guardado.

### 30.5 Prueba lógica manual

Aplicar pesos a ambos lados de cada límite y anotar:

```text
peso
estado anterior
estado nuevo
salida LED
```

La secuencia debe verificar tanto subida como bajada.

### 30.6 Prueba temporal

En `VERY_LOW`, grabar al menos diez cambios de LED. Comprobar aproximadamente:

```text
250 ms por fase
500 ms por ciclo
```

No debe exigirse exactitud de laboratorio a una observación visual. Para medir
mejor pueden usarse osciloscopio o analizador lógico sobre el pin del LED.

### 30.7 Prueba de capacidad de respuesta

Mientras parpadea:

- Accionar el botón de tara.
- Enviar comandos por Serial.
- Observar que siguen apareciendo medidas.
- Iniciar la calibración.

El aviso no debe congelar esas actividades por introducir una espera propia.

### 30.8 Prueba de prioridad

Con el nivel en `VERY_LOW`, iniciar calibración. Los LED deben mostrar el patrón
de calibración, no alternar entre dos propietarios. Al abandonar el flujo y
obtener una medida nueva, debe reaparecer el patrón normal correspondiente.

### 30.9 Rollover

Esperar `49.71 días` no es práctico para cada prueba. Más adelante, una base de
tiempo inyectable permitirá colocar el contador artificialmente cerca del
máximo. En esta etapa se puede revisar la expresión y, si se crea un ejemplo
aislado, simularla con `uint8_t`.

### 30.10 Fuente anotada

La validación didáctica debe comparar tokens o sentencias tras eliminar solo
comentarios y espacio. No basta con que «parezca igual», porque una cadena, un
operador de comparación o el orden de una condición pueden alterar límites.

---

## 31. Práctica guiada con Git

### 31.1 Observar el nuevo estado sin parpadeo

```bash
git diff v0.3-persistent-calibration..50e3c54 \
  -- src/level_indicator.cpp src/config.h
```

Busca:

- Nueva enumeración.
- Umbral de `100 g`.
- Selección inicial.
- Transiciones directas.
- `VERY_LOW` compartiendo salida con `LOW`.

### 31.2 Aislar únicamente el tiempo

```bash
git diff 50e3c54..4b06ca0 \
  -- src/level_indicator.cpp src/app.cpp src/config.h
```

Relaciona cada dato nuevo con una pregunta:

```text
very_low_led_on           → ¿qué fase?
last_..._change_ms        → ¿desde cuándo?
VERY_LOW_BLINK_PERIOD_MS  → ¿cuánto esperar?
update_visual()           → ¿corresponde cambiar ahora?
```

### 31.3 Comparar tags

```bash
git diff --name-status \
  v0.3-persistent-calibration..v0.4-very-low-warning
```

Todos los resultados son modificaciones; no se añaden módulos nuevos.

### 31.4 Examinar el tag anotado

```bash
git cat-file -t v0.4-very-low-warning
git cat-file -p v0.4-very-low-warning
git rev-list -n 1 v0.4-very-low-warning
```

Esto separa objeto tag y commit referenciado.

### 31.5 Volver sin alterar trabajo

Después de inspeccionar un tag en detached HEAD:

```bash
git switch -
```

No hagas cambios importantes sin crear antes una rama, porque un commit creado
desde detached HEAD no queda asociado automáticamente a una rama ordinaria.

---

## 32. Criterio para terminar la lección

Podemos considerar dominada esta etapa cuando seamos capaces de:

1. Explicar por qué se introduce `VERY_LOW`.
2. Dibujar cuatro estados sobre tres LED.
3. Calcular las seis fronteras con histéresis.
4. Predecir el resultado de una secuencia de pesos con memoria.
5. Justificar el orden de condiciones para saltos directos.
6. Diferenciar clasificación inicial y actualización con historia.
7. Separar nivel lógico, fase visual y salida física.
8. Describir los tres datos de un patrón periódico.
9. Calcular periodo, frecuencia y duty cycle.
10. Explicar línea por línea la comprobación basada en `millis()`.
11. Demostrar con un ejemplo pequeño por qué la resta soporta rollover.
12. Explicar por qué `start_level_visual()` no se llama en cada muestra.
13. Razonar qué ocurre cuando una iteración llega tarde.
14. Distinguir `last = now` de `last += interval`.
15. Seguir la prioridad de LED dentro de `app_update()`.
16. Identificar qué partes de `v0.4` todavía bloquean.
17. Señalar la dependencia de Arduino introducida por `millis()`.
18. Proponer una prueba física para límites, tiempo y prioridad.
19. Recuperar y comparar los tres commits mediante Git.
20. Relacionar esta deuda con la siguiente fase del roadmap.

---

## 33. Fuentes primarias y referencias

### Historial del proyecto

- Repositorio de producción:
  [CycloniteRDX/load-cell-level-indicator](https://github.com/CycloniteRDX/load-cell-level-indicator).
- Primer commit de la etapa:
  [`50e3c54`](https://github.com/CycloniteRDX/load-cell-level-indicator/commit/50e3c54552365c592f193c80de716f072dd2bca5).
- Parpadeo no bloqueante:
  [`4b06ca0`](https://github.com/CycloniteRDX/load-cell-level-indicator/commit/4b06ca052e6c143a2c811f3618c49d9c15ed2111).
- Cierre documental:
  [`10c4f21`](https://github.com/CycloniteRDX/load-cell-level-indicator/commit/10c4f212bd565145e62c6aea1e7bb692d3dbd74d).

### Arduino y AVR

- [Referencia oficial de `millis()`](https://docs.arduino.cc/language-reference/en/functions/time/millis/).
- [Ejemplo oficial Blink Without Delay](https://docs.arduino.cc/built-in-examples/digital/BlinkWithoutDelay/).
- [Implementación de tiempo en ArduinoCore-avr](https://github.com/arduino/ArduinoCore-avr/blob/master/cores/arduino/wiring.c).
- [Datasheet del ATmega328P](https://ww1.microchip.com/downloads/en/DeviceDoc/Atmel-42735-8-bit-AVR-Microcontroller-ATmega328-328P_Datasheet.pdf).

Las fuentes externas explican la API y el hardware. El comportamiento exacto
de esta lección lo determina el código recuperado del tag histórico.

---

## 34. Resumen

`v0.4` resuelve una necesidad visible con un cambio pequeño de arquitectura:

```text
tres niveles
→ cuatro estados lógicos
→ tres LED reutilizados
→ VERY_LOW representado mediante tiempo
```

El primer commit amplía la máquina de niveles y conserva histéresis en todas las
fronteras. El segundo añade otra memoria de estado: fase visual e instante del
último cambio. El tercero documenta el resultado y cierra el hito.

El patrón no bloqueante puede resumirse así:

```text
no esperar
→ recordar
→ comprobar
→ actuar solo cuando corresponde
→ devolver el control
```

La lección también revela una tensión que será importante después:

```text
level_indicator ya no conoce digitalWrite()
pero vuelve a conocer millis()
```

La modularización ha separado GPIO, pero todavía no toda la plataforma. La
siguiente etapa comienza a recuperar control sobre otra dependencia importante:
el driver del HX711.
