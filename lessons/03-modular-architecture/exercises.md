# Ejercicios — Lección 03

## Cómo utilizar este archivo

Intenta responder sin consultar `solutions.md`. Cuando una pregunta pida seguir
una llamada, utiliza el tag de producción o `annotated-source/` y escribe todos
los pasos, no solo el resultado final.

Las marcas orientativas son:

- **Básico**: comprobar vocabulario y lectura directa.
- **Intermedio**: relacionar varios archivos o conceptos.
- **Avanzado**: justificar diseño, diagnosticar o modificar.
- **Hardware**: requiere o se beneficia del Nano y el montaje.

---

## 1. Historia y propósito

### Ejercicio 1.1 — Básico

Indica los tags inicial y final de la lección.

### Ejercicio 1.2 — Básico

¿Qué nueva función visible para el usuario introduce `v0.2`?

### Ejercicio 1.3 — Intermedio

Ordena estos cambios:

```text
extraer app
extraer configuración
extraer scale
extraer level_indicator
extraer button
```

### Ejercicio 1.4 — Intermedio

Explica por qué `d237143` y `e2941cd` forman parte de la etapa aunque no cambien
el firmware ejecutable.

### Ejercicio 1.5 — Básico

¿Qué indica cada parte del nombre `v0.2-structured-bogde`?

### Ejercicio 1.6 — Avanzado

¿Por qué «el archivo tenía 417 líneas» no basta para justificar una
refactorización?

---

## 2. Responsabilidades, cohesión y acoplamiento

### Ejercicio 2.1 — Básico

Define con tus palabras:

- Responsabilidad.
- Cohesión.
- Acoplamiento.

### Ejercicio 2.2 — Intermedio

Asigna cada tarea a `app`, `button`, `scale`, `level_indicator` o `config`:

1. Interpretar la pulsación como una orden de tara.
2. Filtrar rebotes.
3. Conocer `HX711::get_units()`.
4. Recordar el nivel anterior.
5. Definir el pin DOUT.
6. Decidir qué mensaje imprimir si falla el sensor.

### Ejercicio 2.3 — Intermedio

¿Por qué mover `current_level` a otro `.cpp` pero declararlo como una variable
global externa habría creado una división débil?

### Ejercicio 2.4 — Avanzado

Imagina un módulo `utils.cpp` que contenga antirrebote, histéresis, tara y
conversión de texto. ¿Sería necesariamente una mejora frente al monolito?
Justifica la respuesta.

### Ejercicio 2.5 — Avanzado

Indica un motivo legítimo por el que `level_indicator.cpp` tenga casi doscientas
líneas sin dividirse de nuevo.

---

## 3. Cabeceras, declaraciones y definiciones

### Ejercicio 3.1 — Básico

Clasifica como declaración, definición o ambas:

```cpp
void app_update(void);
```

```cpp
void app_update(void)
{
    process_serial_commands();
}
```

```cpp
static bool measurement_available = false;
```

### Ejercicio 3.2 — Básico

¿Qué información aprende el compilador de esta declaración?

```cpp
bool scale_read_weight(float *weight_grams);
```

### Ejercicio 3.3 — Intermedio

¿Por qué `app.cpp` incluye `app.h` si ya contiene las definiciones de
`app_init()` y `app_update()`?

### Ejercicio 3.4 — Intermedio

¿Por qué `scale.h` no incluye `HX711.h`?

### Ejercicio 3.5 — Intermedio

¿Por qué `button.h` incluye `<stdbool.h>` y `<stdint.h>` en vez de confiar en
que otro archivo haya incluido antes `Arduino.h`?

### Ejercicio 3.6 — Avanzado

Elimina mentalmente la definición de `scale_tare()` pero conserva su declaración
y la llamada. ¿En qué fase es más probable que aparezca el error y por qué?

### Ejercicio 3.7 — Avanzado

Elimina la declaración visible de `scale_tare()` en `app.cpp`, pero conserva la
definición en `scale.cpp`. ¿Qué clase de error esperas?

---

## 4. Preprocesado, unidades de traducción y enlazado

### Ejercicio 4.1 — Básico

Explica qué hace de forma simplificada:

```cpp
#include "button.h"
```

### Ejercicio 4.2 — Básico

¿Qué es una unidad de traducción?

### Ejercicio 4.3 — Intermedio

Enumera las cinco unidades `.cpp` propias que se compilan en `v0.2`.

### Ejercicio 4.4 — Intermedio

Describe el recorrido desde `app.cpp` hasta el firmware enlazado usando estos
términos:

```text
preprocesador
compilador
archivo objeto
enlazador
```

### Ejercicio 4.5 — Básico

¿Por qué no debemos sustituir `#include "scale.h"` por
`#include "scale.cpp"`?

### Ejercicio 4.6 — Intermedio

¿Qué diferencia práctica existe entre un error «not declared» y un «undefined
reference»?

### Ejercicio 4.7 — Avanzado

`config.h` cambia. ¿Por qué PlatformIO puede necesitar recompilar varios `.cpp`?

---

## 5. Guardas de inclusión y búsqueda de cabeceras

### Ejercicio 5.1 — Básico

Explica línea por línea:

```cpp
#ifndef SCALE_H
#define SCALE_H
// ...
#endif
```

### Ejercicio 5.2 — Intermedio

¿Ocupa la macro `SCALE_H` una variable normal en SRAM durante la ejecución?

### Ejercicio 5.3 — Intermedio

¿Qué problema podría ocurrir si `scale.h` y `button.h` utilizaran la misma macro
de guarda?

### Ejercicio 5.4 — Básico

Explica la intención de usar:

```cpp
#include <HX711.h>
#include "scale.h"
```

### Ejercicio 5.5 — Avanzado

¿Es obligatorio que todo `.h` tenga un `.cpp` con el mismo nombre? Usa
`config.h` como ejemplo.

---

## 6. `static`, visibilidad y duración

### Ejercicio 6.1 — Básico

¿Qué efecto importante tiene `static` aquí?

```cpp
static HX711 hx711;
```

### Ejercicio 6.2 — Intermedio

¿Por qué `hx711` conserva su estado entre llamadas a `scale_tare()` y
`scale_read_weight()`?

### Ejercicio 6.3 — Intermedio

¿Puede `app.cpp` acceder directamente a `current_level`? ¿Qué alternativas
públicas tiene?

### Ejercicio 6.4 — Intermedio

¿Por qué `perform_tare()` es `static` en `app.cpp` y no se declara en `app.h`?

### Ejercicio 6.5 — Avanzado

Distingue las dos ideas presentes en una variable global estática:

- Duración de almacenamiento.
- Linkage.

### Ejercicio 6.6 — Avanzado

Explica qué implica definir `static const` dentro de `config.h` para varias
unidades de traducción. ¿Significa necesariamente que habrá varias copias
materializadas en SRAM?

### Ejercicio 6.7 — Básico

¿Guarda `static` el offset o el nivel en EEPROM al apagar?

---

## 7. Configuración

### Ejercicio 7.1 — Básico

Agrupa las constantes de `config.h` por responsabilidad.

### Ejercicio 7.2 — Básico

Explica los sufijos:

```cpp
2U
40UL
45.589332F
```

### Ejercicio 7.3 — Intermedio

¿Por qué `CALIBRATION_FACTOR` sigue sin ser una calibración persistente?

### Ejercicio 7.4 — Intermedio

¿Qué módulos incluyen `config.h` al final de `v0.2`?

### Ejercicio 7.5 — Avanzado

Indica una ventaja y un posible inconveniente de reunir toda la configuración en
una única cabecera.

---

## 8. Módulo `level_indicator`

### Ejercicio 8.1 — Básico

Enumera las cuatro funciones públicas del módulo.

### Ejercicio 8.2 — Intermedio

Enumera tres elementos privados del módulo y explica cómo sabemos que lo son.

### Ejercicio 8.3 — Intermedio

¿Por qué `level_indicator_reset()` no clasifica automáticamente una masa de cero
como `LOW`?

### Ejercicio 8.4 — Intermedio

Sigue la llamada desde:

```cpp
level_indicator_update(1030.0F);
```

suponiendo que el estado anterior es `MEDIUM`. Indica condición, nuevo estado y
salidas LED.

### Ejercicio 8.5 — Avanzado

¿Qué ventaja y qué limitación tiene devolver el nombre textual en vez de exponer
`level_state_t` públicamente?

### Ejercicio 8.6 — Avanzado

¿Por qué `set_level_leds()` no forma parte de `level_indicator.h`?

---

## 9. `button_t` y punteros

### Ejercicio 9.1 — Básico

¿Qué agrupa `button_t`?

### Ejercicio 9.2 — Básico

Interpreta cada símbolo relevante:

```cpp
button_init(&tare_button, TARE_BUTTON_PIN, BUTTON_DEBOUNCE_MS);
```

### Ejercicio 9.3 — Básico

Explica:

```cpp
button_t *button
```

y:

```cpp
button->stable_state
```

### Ejercicio 9.4 — Intermedio

Reescribe conceptualmente:

```cpp
button->pin
```

usando desreferencia y el operador punto.

### Ejercicio 9.5 — Intermedio

¿Por qué las funciones no reciben `button_t button` por valor?

### Ejercicio 9.6 — Intermedio

¿Qué cubre y qué no cubre la comparación con `nullptr`?

### Ejercicio 9.7 — Intermedio

¿Por qué se lee el pin dentro de `button_init()` en vez de iniciar ambos estados
siempre a `HIGH`?

### Ejercicio 9.8 — Avanzado

Escribe las declaraciones necesarias para añadir un botón de modo en D8 con
60 ms de debounce, sin modificar `button.cpp`.

### Ejercicio 9.9 — Avanzado

¿Por qué una instancia local creada dentro de `app_update()` perdería el estado
de debounce?

---

## 10. Merge y topología Git

### Ejercicio 10.1 — Básico

¿Cuántos padres tiene `0f2f5a6`?

### Ejercicio 10.2 — Intermedio

¿Qué información conserva el merge aunque su árbol resultante sea igual al del
último commit de la rama integrada?

### Ejercicio 10.3 — Intermedio

¿Afecta al firmware en ejecución el hecho de que su commit sea un merge?

### Ejercicio 10.4 — Básico

Identifica la errata histórica de la rama y explica por qué no se reescribe el
commit para corregirla.

---

## 11. Módulo `scale`

### Ejercicio 11.1 — Básico

¿Qué archivo propio incluye directamente `HX711.h` en `v0.2`?

### Ejercicio 11.2 — Intermedio

¿Qué significa encapsular Bogde y qué no significa?

### Ejercicio 11.3 — Básico

Enumera las cinco operaciones públicas de `scale`.

### Ejercicio 11.4 — Intermedio

Explica el doble resultado de:

```cpp
bool scale_read_weight(float *weight_grams);
```

### Ejercicio 11.5 — Básico

¿Qué hace `*` aquí?

```cpp
*weight_grams = hx711.get_units(WEIGHT_SAMPLES);
```

### Ejercicio 11.6 — Intermedio

Completa la tabla:

| Situación | Retorno | ¿Se escribe salida? |
| --- | --- | --- |
| `weight_grams == nullptr` | ? | ? |
| HX711 no listo | ? | ? |
| HX711 listo | ? | ? |

### Ejercicio 11.7 — Intermedio

¿Por qué no se devuelve simplemente `0.0F` cuando no hay medida?

### Ejercicio 11.8 — Avanzado

Explica cómo la interfaz de `scale` reduce los cambios necesarios al sustituir
Bogde por un driver propio.

### Ejercicio 11.9 — Avanzado

¿Es `scale` reutilizable sin cambios para dos HX711 simultáneos? Justifica la
respuesta a partir de su estado e interfaz.

### Ejercicio 11.10 — Intermedio

Enumera los puntos bloqueantes que aún existen en la capa de medida o su
inicialización.

---

## 12. Aplicación y flujo completo

### Ejercicio 12.1 — Básico

¿Qué hace `main.cpp` después de la refactorización?

### Ejercicio 12.2 — Intermedio

Enumera en orden las operaciones principales de `app_init()`.

### Ejercicio 12.3 — Intermedio

Enumera en orden las cuatro tareas de `app_update()`.

### Ejercicio 12.4 — Avanzado

Sigue una medida desde `loop()` hasta `digitalWrite()`. Escribe cada frontera de
módulo atravesada.

### Ejercicio 12.5 — Intermedio

¿Por qué `measurement_available` es diferente de comprobar si
`latest_weight_grams != 0.0F`?

### Ejercicio 12.6 — Intermedio

¿Quién detecta la pulsación y quién decide que significa «hacer tara»?

### Ejercicio 12.7 — Avanzado

¿Qué ocurriría conceptualmente si `app_update()` actualizase la medida antes de
procesar una pulsación de tara en la misma iteración?

### Ejercicio 12.8 — Avanzado

Clasifica cada elemento como política de aplicación o mecanismo especializado:

- Detener el producto si no aparece el HX711.
- Calcular el debounce.
- Aplicar histéresis.
- Imprimir «ERROR».
- Llamar a tara cuando llega `T`.
- Leer unidades mediante Bogde.

---

## 13. Equivalencia y validación

### Ejercicio 13.1 — Básico

¿Por qué compilar no demuestra equivalencia funcional?

### Ejercicio 13.2 — Intermedio

Escribe al menos ocho observables que deberían conservarse entre `v0.1` y
`v0.2`.

### Ejercicio 13.3 — Intermedio

Diseña una prueba manual para comprobar la histéresis en ambos sentidos.

### Ejercicio 13.4 — Intermedio

¿Qué evidencia aporta comparar el orden de llamadas de `loop()` y
`app_update()`?

### Ejercicio 13.5 — Avanzado

¿Podemos afirmar que la equivalencia está demostrada formalmente en `v0.2`?
Razona la respuesta.

### Ejercicio 13.6 — Hardware

Compila `v0.1` y `v0.2`, registra flash y SRAM y compara. ¿Una diferencia de
tamaño implica automáticamente un cambio visible?

### Ejercicio 13.7 — Hardware

Ejecuta la matriz mínima de regresión del README y anota resultado, montaje,
masa utilizada y observaciones.

---

## 14. Diagnóstico

### Ejercicio 14.1 — Intermedio

La compilación indica:

```text
'button_t' was not declared in this scope
```

¿Qué revisarías primero?

### Ejercicio 14.2 — Intermedio

El enlazador indica una referencia indefinida a `app_update()`. Propón tres
causas.

### Ejercicio 14.3 — Avanzado

Después de mover una función a una cabecera aparecen «multiple definition».
Explica una causa probable.

### Ejercicio 14.4 — Intermedio

El botón genera una pulsación nueva en cada iteración. ¿Qué error de duración o
instancia podría haberse introducido?

### Ejercicio 14.5 — Intermedio

La masa permanece siempre en el valor anterior. ¿Qué ramas de
`scale_read_weight()` y `update_weight_measurement()` revisarías?

### Ejercicio 14.6 — Avanzado

Al cambiar `config.h`, solo un módulo parece usar el nuevo valor y otro conserva
el anterior. Propón comprobaciones de build y dependencias.

---

## 15. Crítica y evolución

### Ejercicio 15.1 — Intermedio

Enumera cinco limitaciones que `v0.2` todavía no resuelve.

### Ejercicio 15.2 — Avanzado

¿Por qué esta arquitectura facilita la calibración persistente de `v0.3`?

### Ejercicio 15.3 — Avanzado

Compara los modelos de estado de `button` y `scale`. ¿Cuál admite varias
instancias y por qué?

### Ejercicio 15.4 — Avanzado

Propón una interfaz alternativa para leer peso sin parámetro de salida. Explica
ventajas y costes en C++ embebido.

### Ejercicio 15.5 — Avanzado

¿Sería conveniente extraer `Serial` de `app.cpp` ya en esta etapa? Argumenta a
favor y en contra sin modificar la referencia histórica.

---

## 16. Autoevaluación final

Sin consultar la lección, responde oralmente:

1. ¿Qué problema concreto resolvió `v0.2`?
2. ¿Qué diferencia hay entre una cabecera y una unidad de traducción?
3. ¿Cómo se conecta una llamada declarada en `.h` con una definición en `.cpp`?
4. ¿Qué protege una guarda de inclusión?
5. ¿Qué dos propiedades relevantes tiene una variable global `static`?
6. ¿Por qué `button_t` se pasa mediante puntero?
7. ¿Qué diferencia existe entre `&tare_button`, `button_t *button` y
   `button->pin`?
8. ¿Cómo comunica `scale_read_weight()` «sin dato» y «dato igual a cero»?
9. ¿Qué sabe `app` de Bogde después de la refactorización?
10. ¿Qué pruebas usarías para confiar en que no cambió el producto?

Si alguna respuesta depende de memorizar una frase, vuelve al código e intenta
derivarla siguiendo tipos, llamadas y propiedad del estado.
