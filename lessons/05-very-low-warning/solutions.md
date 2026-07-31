# Soluciones — Lección 05

## 1. Historia y propósito

### Solución 1.1

Inicial: `v0.3-persistent-calibration`. Final:
`v0.4-very-low-warning`.

### Solución 1.2

```text
50e3c54 → añade el estado lógico, umbral e histéresis
4b06ca0 → añade el parpadeo no bloqueante
10c4f21 → documenta y cierra el hito
```

### Solución 1.3

`LOW` agrupaba cualquier masa inferior a `500 g`. No diferenciaba un nivel
bajo ordinario de un recipiente prácticamente agotado que necesita atención
urgente.

### Solución 1.4

Permite probar clasificación, límites, saltos e interfaz textual antes de
añadir estado temporal. Separa dos fuentes de error: máquina lógica y efecto
visual.

### Solución 1.5

Cuatro: `src/app.cpp`, `src/config.h`, `src/level_indicator.cpp` y
`src/level_indicator.h`. El tercer commit modifica además
`docs/project-seed.md`, pero no firmware.

### Solución 1.6

Registra el comportamiento terminado, las frecuencias, límites, prioridad y
siguiente etapa. El tag final apunta a ese commit; la documentación forma parte
del estado reproducible del proyecto aunque el binario no cambie.

### Solución 1.7

`d4b0da9` es un objeto Git de tipo tag con metadatos propios. Ese objeto apunta
al commit `10c4f21`, que posee el árbol de archivos y un padre. Resolver el tag
con `^{}` entrega el commit.

### Solución 1.8

Muestra la causalidad. Primero se valida el significado `VERY_LOW` con salida
fija; luego se añade fase y tiempo. En el tag final ambas máquinas aparecen
mezcladas y es más difícil saber qué problema resuelve cada variable.

---

## 2. Estado lógico y representación

### Solución 2.1

```text
LEVEL_UNKNOWN
LEVEL_VERY_LOW
LEVEL_LOW
LEVEL_MEDIUM
LEVEL_HIGH
```

### Solución 2.2

```text
VERY_LOW → LOW intermitente
LOW      → LOW fijo
MEDIUM   → MEDIUM fijo
HIGH     → HIGH fijo
```

`UNKNOWN` apaga todos.

### Solución 2.3

Sí. `current_level` sigue siendo `LEVEL_VERY_LOW`. El apagado solo significa que
`very_low_led_on` está en la fase `false` del patrón.

### Solución 2.4

Se usa posición más comportamiento temporal. El LED LOW fijo significa `LOW`;
el mismo LED alternando significa `VERY_LOW`. Los otros dos LED representan sus
estados de forma fija.

### Solución 2.5

Devuelve un puntero al literal `"VERY_LOW"`.

### Solución 2.6

Es un detalle interno. La cabecera publica operaciones, no valores numéricos ni
la representación. Así otros módulos no quedan acoplados al orden del `enum`.

### Solución 2.7

Ejemplo: `VERY_LOW` con LOW+MEDIUM fijos simultáneos. Ventaja: no necesita
tiempo ni llamadas periódicas. Desventaja: puede confundirse con fallo o patrón
de operación y rompe la idea de un solo LED por nivel.

### Solución 2.8

Los pines muestran una fase instantánea, pueden estar controlados temporalmente
por calibración y no conservan por sí mismos el significado. Durante el OFF de
`VERY_LOW`, inferiríamos falsamente `UNKNOWN`.

---

## 3. Clasificación inicial y límites

### Solución 3.1

La histéresis necesita dirección o estado previo. `LEVEL_UNKNOWN` indica que no
existe una historia válida, así que se usan umbrales nominales.

### Solución 3.2

```text
-5      → VERY_LOW
0       → VERY_LOW
99.99   → VERY_LOW
100     → LOW
499.99  → LOW
500     → MEDIUM
999.99  → MEDIUM
1000    → HIGH
1500    → HIGH
```

### Solución 3.3

La igualdad no pertenece al estado inferior. Exactamente `100`, `500` y
`1000 g` pasan al nivel inmediatamente superior durante selección inicial.

### Solución 3.4

Tras reset se compara con el umbral nominal: `100 < 100` es falso y resulta
`LOW`. Desde `VERY_LOW`, no se sale hasta `>= 120`, por lo que `100` conserva el
estado anterior.

### Solución 3.5

`select_initial_level()`. Es `static`, por lo que tiene linkage interno y solo
puede llamarse desde `level_indicator.cpp`.

### Solución 3.6

La salida podría mostrar un destello `VERY_LOW` incorrecto durante una
iteración, el estado textual sería temporalmente falso y la corrección dependería
de recibir otra llamada. La selección directa evita ese estado intermedio.

### Solución 3.7

Todas las comparaciones ordenadas con `NaN` son falsas. Se llegaría al `return
LEVEL_HIGH`. Es una limitación: el módulo presupone una medida numérica válida.

### Solución 3.8

Podría conservarse el último nivel persistido antes del reset o usarse la
dirección/tendencia de varias muestras. Requeriría historia adicional válida;
sin ella, elegir uno de los dos estados es una política arbitraria.

---

## 4. Histéresis

### Solución 4.1

Es usar fronteras diferentes según la dirección para que pequeñas variaciones
alrededor de un umbral no cambien repetidamente la salida. El estado anterior
actúa como memoria.

### Solución 4.2

```text
100 g:  bajar ≤ 80,  subir ≥ 120
500 g:  bajar ≤ 480, subir ≥ 520
1000 g: bajar ≤ 980, subir ≥ 1020
```

### Solución 4.3

Desde `VERY_LOW`, `110 < 120`, por lo que se conserva `VERY_LOW`. Desde `LOW`,
`110 > 80` y `< 520`, por lo que se conserva `LOW`.

### Solución 4.4

Desde `LOW`, `80 g` activa `LOW → VERY_LOW` porque se usa `<=`. Desde
`VERY_LOW`, `120 g` activa `VERY_LOW → LOW` porque se usa `>=`.

### Solución 4.5

Dentro de cada banda de memoria, el mismo peso puede corresponder a dos estados.
Solo el estado anterior determina qué lado de la transición está activo.

### Solución 4.6

Se perdería toda la memoria y cada muestra usaría umbrales nominales. Cerca de
las fronteras, el ruido podría hacer alternar estados como si no existiese
histéresis.

### Solución 4.7

No. El ruido produce `95–105 g`, lejos de `80` y `120`. Una máquina ya en uno
de los estados no cruza la frontera requerida para salir.

### Solución 4.8

Aumenta inmunidad a ruido y oscilación, pero también retrasa cambios legítimos:
harían falta `150 g` para subir y `50 g` para bajar alrededor de la frontera de
`100 g`.

---

## 5. Transiciones y saltos directos

### Solución 5.1

```text
50   → VERY_LOW
119  → VERY_LOW
120  → LOW
510  → LOW
520  → MEDIUM
1010 → MEDIUM
1020 → HIGH
```

### Solución 5.2

```text
1100 → HIGH
990  → HIGH
980  → MEDIUM
500  → MEDIUM
480  → LOW
90   → LOW
80   → VERY_LOW
```

### Solución 5.3

Una carga puede cambiar bruscamente. Obligar a atravesar un estado por
iteración produciría una salida temporalmente falsa. Los saltos directos
clasifican la nueva magnitud en una sola actualización.

### Solución 5.4

El `if` de `<= 80` aparece antes que `<= 480` y `<= 980`. Al cumplirse, los
`else if` restantes no se evalúan.

### Solución 5.5

Si se comprobase primero `<= 480`, `50 g` terminaría en `LOW` y nunca alcanzaría
la condición de `VERY_LOW` durante esa llamada.

### Solución 5.6

Reiniciando en `MEDIUM` cada vez:

```text
1030 → HIGH
500  → MEDIUM
470  → LOW
90   → LOW
70   → VERY_LOW
```

### Solución 5.7

Para cualquier `float` finito ordinario, cada rama conserva o asigna uno de los
cuatro estados válidos. El caso especial problemático es `NaN`, cuyas
comparaciones son falsas, pero desde un estado válido eso conserva el estado,
no lo invalida.

### Solución 5.8

El diagrama debe incluir saltos directos. Las guardas son las de la tabla de la
lección: ascensos `120/520/1020` y descensos `80/480/980`, seleccionando primero
el destino más extremo que corresponda.

---

## 6. Estado visual

### Solución 6.1

`very_low_led_on` y `last_very_low_blink_change_ms`.

### Solución 6.2

El nivel indica el significado estable. El `bool` solo representa una fase
momentánea de ese nivel y alterna sin cambiar `current_level`.

### Solución 6.3

Empieza encendido (`true`) para ofrecer una señal inmediata al entrar en la
condición crítica, sin esperar el primer intervalo.

### Solución 6.4

```text
very_low_led_on = true
last_change = millis()
set_level_leds(VERY_LOW)
→ LED LOW encendido
```

### Solución 6.5

Coloca `very_low_led_on = false` y llama a `set_level_leds(LOW)`, que enciende
el LED LOW de forma fija y apaga los demás.

### Solución 6.6

Cada muestra volvería a encender la fase y pondría `last_change` al tiempo
actual. Si las muestras llegan antes de `250 ms`, el tiempo transcurrido nunca
alcanza el intervalo.

### Solución 6.7

Es una fotografía inmutable del nivel antes del `switch`. Permite detectar si
hubo transición y reiniciar la representación solo entonces. `const` evita
alterarla por accidente.

### Solución 6.8

Para niveles fijos sería funcional pero redundante. Para `VERY_LOW`, llamar a
`set_level_leds()` no reinicia por sí solo el tiempo y podría reflejar la fase;
sin embargo, al entrar no establecería necesariamente fase encendida ni un
origen temporal nuevo. No sustituye el contrato de `start_level_visual()`.

---

## 7. Tiempo no bloqueante

### Solución 7.1

`delay(250)` retiene el flujo ordinario durante ese tiempo. Con `millis()` se
consulta cuánto transcurrió; si no corresponde actuar, se retorna y otras tareas
pueden ejecutarse.

### Solución 7.2

La diferencia es menor que `250`; la función retorna sin cambiar tiempo, fase
ni LED.

### Solución 7.3

`250 < 250` es falso. Guarda `now`, invierte el `bool` y aplica la nueva salida.

### Solución 7.4

```text
!true  = false
!false = true
```

### Solución 7.5

```text
periodo completo = 500 ms = 0.5 s
frecuencia = 1 / 0.5 = 2 Hz
duty cycle = 250 / 500 = 50 %
```

### Solución 7.6

El valor no mide una repetición ON→OFF→ON completa. Mide el intervalo entre dos
conmutaciones consecutivas; por eso el periodo completo es el doble.

### Solución 7.7

Se entra a `1000 ms` con ON y `last=1000`:

```text
1000 → no cambia, ON
1100 → no cambia, ON
1260 → cambia, OFF; last=1260
1400 → no cambia, OFF
1520 → cambia, ON; last=1520
```

### Solución 7.8

El código sigue siendo secuencial y depende de volver con frecuencia a la
función. Otras tareas pueden retrasarlo; no existe un deadline formal ni otro
hilo/núcleo ejecutando el efecto.

---

## 8. Rollover, jitter y deriva

### Solución 8.1

Aproximadamente cada `49.71 días`.

### Solución 8.2

```text
5 - 250 mod 256 = 11
```

### Solución 8.3

La resta de enteros sin signo se realiza módulo `2^N`. Tras cruzar por cero, el
resultado corto sigue siendo el número de ticks transcurridos.

### Solución 8.4

`last + interval` puede volver a un número pequeño. Una comparación absoluta
con `now` puede considerarse cumplida o no en el lado incorrecto del rollover.

### Solución 8.5

Es la variación entre el instante ideal del cambio y el instante real en que la
aplicación alcanza la comprobación y conmuta el LED.

### Solución 8.6

`last = now` reanuda desde el instante real, omite atraso y puede acumular deriva.
`last += interval` conserva la rejilla ideal, pero debe decidir cómo recuperar
uno o varios periodos perdidos.

### Solución 8.7

Una sola vez. La condición es un `if`, se actualiza `last` a `now` y no existe
un bucle de recuperación.

### Solución 8.8

La conversión con signo puede desbordar o interpretar mal la mitad del rango;
`abs()` no restaura la aritmética modular. Mantener ambos operandos sin signo es
el patrón correcto para intervalos.

---

## 9. Integración y prioridad

### Solución 9.1

En `app_update()`, después de `update_weight_measurement()` y antes de
`print_weight_periodically()`.

### Solución 9.2

La medida puede cambiar el estado. El efecto temporal debe atender la
representación del estado más reciente, no del anterior.

### Solución 9.3

Sí. Si la lectura falla, `update_weight_measurement()` retorna a `app_update()`,
que continúa y llama a `level_indicator_update_visual()`. El estado anterior
permanece disponible.

### Solución 9.4

`indicator_leds`, mediante `indicator_leds_set()` y finalmente las llamadas GPIO
de esta etapa.

### Solución 9.5

```text
resultado temporal
→ calibración/operación activa
→ nivel normal
```

### Solución 9.6

Los dos bloques:

```cpp
if (operation_indicator_is_temporary_active())
{
    return;
}
```

Uno se ejecuta después de actualizar el patrón y otro después de procesar un
comando que puede iniciarlo.

### Solución 9.7

La rama de calibración retorna antes de actualizar el nivel; el
`operation_indicator` muestra su patrón. La medida se invalida y el nivel se
resetea. Al reanudar y recibir una medida, se clasifica desde `UNKNOWN` y se
inicia de nuevo el patrón que corresponda.

### Solución 9.8

Ese módulo solo conoce tres salidas booleanas. No sabe si el sistema está
calibrando, mostrando error o midiendo. La prioridad depende del modo global
que coordina `app`.

---

## 10. C, C++ y memoria

### Solución 10.1

`bool` es un tipo booleano. Aquí `true` significa fase LED encendida y `false`
fase apagada.

### Solución 10.2

`UL` tipa el literal como `unsigned long`, el mismo dominio usado por
`millis()` y las restas temporales.

### Solución 10.3

La duración es estática: existen durante toda la ejecución. El linkage es
interno: otros archivos no pueden enlazar directamente esos nombres.

### Solución 10.4

Solo las accede el flujo principal; ninguna ISR ni hardware las modifica de
forma asíncrona. `volatile` no es necesario ni aportaría atomicidad.

### Solución 10.5

```text
current_level → estado estático, normalmente SRAM
very_low_led_on → estado estático, normalmente SRAM
now → automático durante la llamada; registro o pila según compilación
código de función → flash
factor persistente → EEPROM; su copia activa se carga en SRAM/objeto scale
```

### Solución 10.6

No de forma portable. Influyen tamaño real de `bool` y `unsigned long`,
alineación, secciones, optimización y si algún dato puede eliminarse. Hay que
consultar el mapa o informe del build.

### Solución 10.7

El módulo comienza a llamar a `millis()`. Necesita su declaración del core
Arduino aunque la escritura de pines siga delegada.

### Solución 10.8

`static` en la cabecera da linkage interno a cada definición. Cada unidad que la
incluye posee su identidad privada, por lo que el enlazador no ve varios símbolos
externos con el mismo nombre. El compilador puede además sustituir el valor.

---

## 11. Diagnóstico y diseño

### Solución 11.1

Comprobar que está el commit `4b06ca0`, que `app_update()` llama a
`update_visual()`, que no hay otro patrón con prioridad y que ninguna operación
bloquea o detiene el bucle principal. También revisar que no se reinicie el
patrón en cada muestra.

### Solución 11.2

Buscar esperas bloqueantes, lectura del HX711 lenta, demasiada salida serie,
calibración activa, baja frecuencia de `app_update()` o cambios que reinicien
`last_change`.

### Solución 11.3

Cualquier negativo se considera `VERY_LOW`, aunque pueda representar tara
incorrecta o under-range. Podría añadirse `LEVEL_INVALID`/`LEVEL_UNDER_RANGE`
tras validar rango y calidad de medida antes de clasificar nivel.

### Solución 11.4

Ejemplo:

```cpp
void level_indicator_update_visual(unsigned long now_ms);
```

La aplicación o una HAL proporciona el tiempo; una prueba pasa valores exactos.

### Solución 11.5

Crear una estructura/configuración de umbrales validada que el clasificador
consuma, manteniendo `very_low_led_on` y el temporizador privados en el módulo
visual. Cambiar política numérica no debería escribir directamente la fase.

### Solución 11.6

Ejemplos: `delay(3000)` al arrancar, `scale_tare()` con varias muestras,
lecturas agrupadas de calibración y bucles fatales con `delay(1000)`.

### Solución 11.7

Cuando muchos módulos puedan solicitar patrones, existan prioridades dinámicas,
preempción, colas o restauración compleja. Un árbitro central haría explícita la
propiedad en vez de depender de muchos retornos dispersos.

### Solución 11.8

Omitir conserva respuesta limpia y reanuda desde el presente, pero pierde fase
ideal. Recuperar todos los toggles conserva el conteo/cronograma, pero puede
generar ráfagas rápidas invisibles o consumir tiempo después de un bloqueo.

---

## 12. Git y validación física

### Solución 12.1

```bash
git log --reverse --oneline \
  v0.3-persistent-calibration..v0.4-very-low-warning
```

### Solución 12.2

```bash
git diff v0.3-persistent-calibration..50e3c54 \
  -- src/level_indicator.cpp
```

### Solución 12.3

```bash
git cat-file -t v0.4-very-low-warning
git cat-file -p v0.4-very-low-warning
git rev-list -n 1 v0.4-very-low-warning
```

### Solución 12.4

Ejemplo:

```text
reset → 90 → 100 → 119 → 120 → 100 → 81 → 80
```

Prueba entrada inicial, conservación al subir, transición a `LOW`, conservación
al bajar y regreso a `VERY_LOW`.

### Solución 12.5

Conectar una sonda al pin del LED y masa común, disparar por flanco y medir
`HIGH ≈ 250 ms`, `LOW ≈ 250 ms` y entre flancos equivalentes `≈ 500 ms`. Mantener
la carga en `VERY_LOW` durante la captura.

### Solución 12.6

Con el aviso activo, observar medidas serie continuas, enviar un comando y
pulsar tara/calibración. Deben responder sin esperar a que termine un bucle de
parpadeo de `500 ms`.

### Solución 12.7

Estabilizar peso por debajo de `80 g`, confirmar parpadeo, iniciar calibración y
verificar que aparece solo el patrón de operación. Cancelar o terminar, obtener
una nueva medida crítica y confirmar que reaparece el aviso normal.

### Solución 12.8

Historia correcta, Markdown y enlaces válidos, código anotado equivalente al
tag, compilación AVR, límites en ambas direcciones, saltos directos, periodo
aproximado, respuesta a controles, prioridad de LED, recuperación tras reset y
paquete limpio sin metadatos Git.
