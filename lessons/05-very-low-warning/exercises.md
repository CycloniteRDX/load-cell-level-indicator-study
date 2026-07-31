# Ejercicios — Lección 05

## Cómo utilizar este archivo

Intenta responder antes de consultar `solutions.md`. En los recorridos, escribe
siempre:

```text
estado anterior
entrada
condición que se cumple
estado nuevo
fase visual
salida física
```

Las marcas son:

- **Básico**: vocabulario y lectura directa.
- **Intermedio**: relacionar varios conceptos o módulos.
- **Avanzado**: justificar diseño, diagnosticar o proponer cambios.
- **Hardware**: requiere o se beneficia del Nano y el montaje.

---

## 1. Historia y propósito

### Ejercicio 1.1 — Básico

Indica el tag inicial y el tag final de la lección.

### Ejercicio 1.2 — Básico

Escribe los tres commits de la etapa en orden y resume el papel de cada uno.

### Ejercicio 1.3 — Intermedio

¿Qué problema de producto no resolvía `LOW` por sí solo?

### Ejercicio 1.4 — Intermedio

¿Por qué el primer commit usa provisionalmente el LED LOW fijo para
`VERY_LOW`?

### Ejercicio 1.5 — Básico

¿Cuántos archivos de firmware modifica la etapa y cuáles son?

### Ejercicio 1.6 — Avanzado

Explica por qué `10c4f21` pertenece al hito aunque solo modifique documentación.

### Ejercicio 1.7 — Intermedio

¿Qué diferencia existe entre el objeto tag `d4b0da9` y el commit `10c4f21`?

### Ejercicio 1.8 — Avanzado

¿Qué ventaja educativa ofrece estudiar primero `50e3c54` y después `4b06ca0`
en vez de leer únicamente el tag final?

---

## 2. Estado lógico y representación

### Ejercicio 2.1 — Básico

Enumera los cinco valores de `level_state_t` en `v0.4`.

### Ejercicio 2.2 — Básico

Relaciona cada nivel válido con su LED y comportamiento fijo/intermitente.

### Ejercicio 2.3 — Intermedio

El LED LOW está apagado durante una fase. ¿Puede el nivel seguir siendo
`VERY_LOW`? Justifica.

### Ejercicio 2.4 — Intermedio

¿Cómo pueden tres LED representar cuatro estados sin ambigüedad durante
operación normal?

### Ejercicio 2.5 — Básico

¿Qué devuelve `level_indicator_get_state_name()` cuando el nivel es crítico?

### Ejercicio 2.6 — Intermedio

¿Por qué `level_state_t` permanece en el `.cpp` y no se publica en la cabecera?

### Ejercicio 2.7 — Avanzado

Propón otra codificación con tres LED para cuatro estados y explica una ventaja
y una desventaja frente al diseño histórico.

### Ejercicio 2.8 — Avanzado

Explica por qué leer el nivel a partir del estado instantáneo de los pines LED
sería una mala fuente de verdad.

---

## 3. Clasificación inicial y límites

### Ejercicio 3.1 — Básico

¿Por qué la primera medida después de `reset()` se clasifica sin histéresis?

### Ejercicio 3.2 — Intermedio

Indica el estado inicial para `-5`, `0`, `99.99`, `100`, `499.99`, `500`,
`999.99`, `1000` y `1500 g`.

### Ejercicio 3.3 — Básico

¿Qué efecto tiene usar `<` en `select_initial_level()`?

### Ejercicio 3.4 — Intermedio

¿Por qué `100 g` puede producir `LOW` tras un reset y `VERY_LOW` si ya se venía
de ese estado?

### Ejercicio 3.5 — Intermedio

¿Qué función selecciona el nivel inicial y cuál es su linkage?

### Ejercicio 3.6 — Avanzado

¿Qué ocurriría si se inicializase siempre en `VERY_LOW` y se dejase que el
`switch` corrigiese el estado en la siguiente llamada?

### Ejercicio 3.7 — Avanzado

Una lectura es `NaN`. Sin añadir validación nueva, razona qué camino tomarían
las comparaciones iniciales y qué estado se devolvería.

### Ejercicio 3.8 — Avanzado

Diseña una política alternativa para la primera medida dentro de la banda
`80–120 g` y explica qué información adicional necesitaría.

---

## 4. Histéresis

### Ejercicio 4.1 — Básico

Define histéresis con tus propias palabras.

### Ejercicio 4.2 — Básico

Calcula los límites de subida y bajada alrededor de `100`, `500` y `1000 g`.

### Ejercicio 4.3 — Intermedio

¿Qué estado resulta para `110 g` si el estado anterior es `VERY_LOW`? ¿Y si es
`LOW`?

### Ejercicio 4.4 — Intermedio

¿Qué ocurre exactamente en `80 g` y en `120 g`?

### Ejercicio 4.5 — Intermedio

Explica por qué la relación correcta es
`nuevo = f(peso, estado_anterior)`.

### Ejercicio 4.6 — Avanzado

¿Qué ocurriría si `current_level` se pusiera a `UNKNOWN` antes de procesar cada
muestra?

### Ejercicio 4.7 — Avanzado

Con ruido uniforme de ±`5 g` alrededor de `100 g`, ¿puede una máquina ya
establecida alternar entre `VERY_LOW` y `LOW`? Supón que no hay deriva mayor.

### Ejercicio 4.8 — Avanzado

¿Qué compromiso introduce aumentar `LEVEL_HYSTERESIS_GRAMS` de `20` a `50 g`?

---

## 5. Transiciones y saltos directos

### Ejercicio 5.1 — Intermedio

Partiendo de `VERY_LOW`, recorre: `50 → 119 → 120 → 510 → 520 → 1010 → 1020`.

### Ejercicio 5.2 — Intermedio

Partiendo de `HIGH`, recorre: `1100 → 990 → 980 → 500 → 480 → 90 → 80`.

### Ejercicio 5.3 — Básico

¿Por qué se permiten saltos directos entre estados no adyacentes?

### Ejercicio 5.4 — Intermedio

Desde `HIGH`, un peso de `50 g` cumple tres comparaciones `<=`. ¿Por qué termina
en `VERY_LOW`?

### Ejercicio 5.5 — Avanzado

Invierte las dos primeras condiciones descendentes del caso `HIGH`. ¿Qué error
aparecería para `50 g`?

### Ejercicio 5.6 — Intermedio

Desde `MEDIUM`, determina el resultado para `1030`, `500`, `470`, `90` y
`70 g`, reiniciando en `MEDIUM` antes de cada caso.

### Ejercicio 5.7 — Avanzado

Comprueba si existe algún peso finito ordinario que no deje un estado válido
después de actualizar desde un estado válido.

### Ejercicio 5.8 — Avanzado

Representa las transiciones de los cuatro estados como un diagrama e indica las
guardas en cada flecha.

---

## 6. Estado visual

### Ejercicio 6.1 — Básico

¿Qué dos variables nuevas recuerdan el patrón de `VERY_LOW`?

### Ejercicio 6.2 — Intermedio

¿Por qué `very_low_led_on` no es una copia de `current_level`?

### Ejercicio 6.3 — Básico

¿Con qué fase empieza el aviso y por qué?

### Ejercicio 6.4 — Intermedio

Enumera las acciones de `start_level_visual(LEVEL_VERY_LOW)` en orden.

### Ejercicio 6.5 — Intermedio

¿Qué hace `start_level_visual(LEVEL_LOW)` con la fase y los LED?

### Ejercicio 6.6 — Avanzado

Explica por qué llamar a `start_level_visual()` en cada muestra puede impedir
por completo el parpadeo.

### Ejercicio 6.7 — Intermedio

¿Qué propósito tiene `previous_level` y por qué es `const`?

### Ejercicio 6.8 — Avanzado

¿Sería suficiente eliminar `previous_level` y llamar siempre a
`set_level_leds(current_level)`? Distingue niveles fijos y `VERY_LOW`.

---

## 7. Tiempo no bloqueante

### Ejercicio 7.1 — Básico

Explica la diferencia entre `delay(250)` y comprobar un intervalo con
`millis()`.

### Ejercicio 7.2 — Básico

¿Qué hace la función si han transcurrido solo `200 ms`?

### Ejercicio 7.3 — Intermedio

¿Qué hace si han transcurrido `250 ms` exactos?

### Ejercicio 7.4 — Intermedio

¿Qué representa `!very_low_led_on` para ambos valores posibles?

### Ejercicio 7.5 — Básico

Calcula periodo completo, frecuencia y duty cycle del aviso ideal.

### Ejercicio 7.6 — Intermedio

¿Por qué `VERY_LOW_BLINK_PERIOD_MS` puede interpretarse mejor como intervalo de
toggle que como periodo completo?

### Ejercicio 7.7 — Avanzado

La función se llama a `1000`, `1100`, `1260`, `1400` y `1520 ms`; se entró en
`VERY_LOW` a `1000 ms`. Indica en qué llamadas cambia la fase y cuál queda tras
cada una.

### Ejercicio 7.8 — Avanzado

Explica por qué no bloqueante no significa tiempo real duro ni ejecución
paralela.

---

## 8. Rollover, jitter y deriva

### Ejercicio 8.1 — Básico

¿Cada cuánto desborda aproximadamente `millis()` en un contador de 32 bits?

### Ejercicio 8.2 — Intermedio

Con un contador `uint8_t`, calcula modularmente `5 - 250`.

### Ejercicio 8.3 — Intermedio

¿Por qué la forma `now - last >= interval` soporta el rollover?

### Ejercicio 8.4 — Avanzado

¿Qué problema puede tener comparar `now >= last + interval` cerca del máximo?

### Ejercicio 8.5 — Básico

Define jitter en el contexto de este parpadeo.

### Ejercicio 8.6 — Intermedio

Compara `last = now` y `last += interval` respecto a deriva y recuperación de
retrasos.

### Ejercicio 8.7 — Avanzado

Si una operación bloquea `900 ms`, ¿cuántas veces invierte la fase la próxima
llamada del código histórico?

### Ejercicio 8.8 — Avanzado

¿Por qué aplicar `abs()` a una resta convertida a tipo con signo no es una
solución recomendable al rollover?

---

## 9. Integración y prioridad

### Ejercicio 9.1 — Básico

¿Dónde se llama a `level_indicator_update_visual()`?

### Ejercicio 9.2 — Intermedio

¿Por qué se llama después de `update_weight_measurement()`?

### Ejercicio 9.3 — Intermedio

Si no llega una muestra nueva, ¿puede continuar el patrón ya activo? Explica el
flujo.

### Ejercicio 9.4 — Básico

¿Qué módulo realiza finalmente las escrituras físicas de los tres LED?

### Ejercicio 9.5 — Intermedio

Ordena de mayor a menor prioridad: nivel normal, calibración, resultado temporal.

### Ejercicio 9.6 — Avanzado

¿Qué retorno impide que el nivel normal pise un resultado temporal activo?

### Ejercicio 9.7 — Avanzado

Describe qué ocurre con los LED al iniciar calibración mientras `VERY_LOW`
parpadea y al regresar después a medición.

### Ejercicio 9.8 — Avanzado

¿Por qué `indicator_leds` no puede resolver por sí solo la prioridad semántica?

---

## 10. C, C++ y memoria

### Ejercicio 10.1 — Básico

¿Qué declara `bool` y qué valores conceptuales usa aquí?

### Ejercicio 10.2 — Básico

¿Por qué el literal temporal usa el sufijo `UL`?

### Ejercicio 10.3 — Intermedio

Explica los dos efectos de `static` en las variables a nivel de archivo.

### Ejercicio 10.4 — Intermedio

¿Por qué las variables de fase no necesitan `volatile`?

### Ejercicio 10.5 — Intermedio

Clasifica `current_level`, `very_low_led_on`, `now`, el código de la función y
el factor EEPROM por memoria/duración conceptual.

### Ejercicio 10.6 — Avanzado

¿Puede asegurarse que añadir `bool + unsigned long` aumenta exactamente cinco
bytes la SRAM estática? Justifica.

### Ejercicio 10.7 — Intermedio

¿Por qué `level_indicator.cpp` vuelve a incluir `Arduino.h` en el segundo
commit?

### Ejercicio 10.8 — Avanzado

Explica por qué un `static const` definido en `config.h` puede existir
conceptualmente en varias unidades de traducción sin causar multiple definition.

---

## 11. Diagnóstico y diseño

### Ejercicio 11.1 — Intermedio

Serial muestra `VERY_LOW`, pero el LED queda fijo. Indica cuatro comprobaciones.

### Ejercicio 11.2 — Intermedio

El patrón cambia cada varios segundos de forma irregular. ¿Qué clases de causa
buscarías?

### Ejercicio 11.3 — Avanzado

¿Qué limitación aparece con pesos negativos y cómo podrías representarla mejor?

### Ejercicio 11.4 — Avanzado

Diseña una firma de función que permita probar el tiempo sin depender de
`millis()` directamente.

### Ejercicio 11.5 — Avanzado

Propón una forma de permitir umbrales configurables sin mezclarlos con la fase
visual.

### Ejercicio 11.6 — Intermedio

Enumera al menos tres operaciones de `v0.4` que todavía pueden bloquear.

### Ejercicio 11.7 — Avanzado

¿Cuándo tendría sentido sustituir la coordinación mediante retornos por un
árbitro explícito de salidas?

### Ejercicio 11.8 — Avanzado

¿Qué diferencia funcional habría entre omitir cambios atrasados y ejecutar
rápidamente todos los toggles perdidos?

---

## 12. Git y validación física

### Ejercicio 12.1 — Básico

Escribe el comando para listar en orden los commits entre los tags de la lección.

### Ejercicio 12.2 — Básico

Escribe el comando para comparar solo `level_indicator.cpp` entre `v0.3` y el
primer commit.

### Ejercicio 12.3 — Intermedio

¿Qué comandos distinguen el objeto tag del commit al que apunta?

### Ejercicio 12.4 — Intermedio

Diseña una secuencia mínima de pesos que pruebe ambas direcciones alrededor de
`100 g`.

### Ejercicio 12.5 — Hardware

¿Cómo medirías con osciloscopio o analizador lógico el intervalo de fase y el
periodo completo?

### Ejercicio 12.6 — Hardware

¿Cómo demostrarías físicamente que el aviso no bloquea botones ni consola?

### Ejercicio 12.7 — Hardware

Diseña una prueba de prioridad entre `VERY_LOW` y la calibración.

### Ejercicio 12.8 — Avanzado

Enumera los criterios que comprobarías antes de declarar validada la Lección 05.
