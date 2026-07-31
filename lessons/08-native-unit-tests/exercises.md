# Ejercicios — Lección 08

## Cómo utilizar este archivo

Intenta responder antes de consultar `solutions.md`. Cuando analices un caso,
separa siempre:

```text
preparación → acción → resultado esperado
```

y dibuja, si ayuda:

```text
test → módulo real → contrato → fake
```

Las marcas son:

- **Básico**: vocabulario y lectura directa.
- **Intermedio**: relacionar build, código y comportamiento.
- **Avanzado**: justificar diseño o diagnosticar.
- **Práctica**: ejecutar o modificar una copia temporal.

---

## 1. Historia y alcance

### Ejercicio 1.1 — Básico

Indica el tag inicial, el primer commit y el tag final de la etapa.

### Ejercicio 1.2 — Básico

Enumera los ocho commits en orden.

### Ejercicio 1.3 — Intermedio

¿Por qué el primer commit solo añade documentación?

### Ejercicio 1.4 — Básico

¿Cuántas suites y cuántos tests contiene el resultado final?

### Ejercicio 1.5 — Intermedio

¿Qué módulos de producción se prueban?

### Ejercicio 1.6 — Avanzado

¿Qué demuestra que no se modifiquen los módulos de producción entre `v0.6` y
`v0.7`?

### Ejercicio 1.7 — Intermedio

Enumera cinco no objetivos de la rama.

### Ejercicio 1.8 — Avanzado

Explica por qué esta etapa se sitúa antes del backend GPIO AVR.

---

## 2. Unidad, native e integración

### Ejercicio 2.1 — Básico

Define prueba unitaria en el contexto de este repositorio.

### Ejercicio 2.2 — Básico

¿Qué significa `native` aquí?

### Ejercicio 2.3 — Intermedio

¿Se compila código AVR en los cuatro entornos nativos?

### Ejercicio 2.4 — Intermedio

¿Por qué no se llama directamente a `button_update_state()` desde el test?

### Ejercicio 2.5 — Avanzado

Clasifica la compilación del firmware para Nano: ¿es una prueba unitaria, una
prueba física o una validación de build?

### Ejercicio 2.6 — Intermedio

Da tres ventajas de ejecutar lógica en el PC.

### Ejercicio 2.7 — Intermedio

Da tres diferencias relevantes entre el host y el ATmega328P.

### Ejercicio 2.8 — Avanzado

¿Por qué un test nativo que pasa podría fallar todavía en el montaje real?

---

## 3. HAL y dobles de prueba

### Ejercicio 3.1 — Básico

¿Qué es una costura de sustitución?

### Ejercicio 3.2 — Básico

Define fake con tus palabras.

### Ejercicio 3.3 — Intermedio

¿Qué características de stub y spy aparecen en los fakes de la lección?

### Ejercicio 3.4 — Intermedio

Separa la cara de control y la cara de producción de `fake_hal.cpp`.

### Ejercicio 3.5 — Avanzado

¿Por qué `button.cpp` no debe llamar a `fake_hal_set_time_ms()`?

### Ejercicio 3.6 — Intermedio

Dibuja el recorrido de `hal_gpio_read()` en producción y en native.

### Ejercicio 3.7 — Avanzado

¿Qué ocurriría si el build enlazase `fake_hal.cpp` y
`hal_gpio_arduino.cpp`?

### Ejercicio 3.8 — Avanzado

Explica por qué el fake HX711 no es un simulador eléctrico completo.

---

## 4. Configuración y enlazado

### Ejercicio 4.1 — Básico

Enumera los cinco entornos de `platformio.ini` en `v0.7`.

### Ejercicio 4.2 — Básico

¿Qué selecciona `test_filter`?

### Ejercicio 4.3 — Básico

¿Para qué se usa `test_build_src = yes`?

### Ejercicio 4.4 — Intermedio

Explica las dos reglas de `build_src_filter` del entorno del botón.

### Ejercicio 4.5 — Intermedio

¿Qué hace `-Isrc` y qué no hace?

### Ejercicio 4.6 — Avanzado

Enumera las unidades principales que forman `native_hx711`.

### Ejercicio 4.7 — Avanzado

¿Por qué `main.cpp` y `app.cpp` deben quedar fuera de una suite aislada?

### Ejercicio 4.8 — Práctica

Localiza en `platformio.ini` qué única fuente de producto compila cada entorno.

---

## 5. Unity, AAA y aislamiento

### Ejercicio 5.1 — Básico

¿Qué hacen `UNITY_BEGIN()` y `UNITY_END()`?

### Ejercicio 5.2 — Básico

¿Qué representa cada `RUN_TEST()`?

### Ejercicio 5.3 — Intermedio

¿Cuándo se ejecuta `setUp()`?

### Ejercicio 5.4 — Intermedio

¿Por qué `tearDown()` puede estar vacío en estas suites?

### Ejercicio 5.5 — Básico

Expande las siglas Arrange-Act-Assert.

### Ejercicio 5.6 — Intermedio

Identifica las tres fases en un test de debounce.

### Ejercicio 5.7 — Avanzado

¿Es incorrecto que un caso contenga varias aserciones? Justifica.

### Ejercicio 5.8 — Avanzado

Predice un síntoma causado por olvidar reiniciar el fake entre casos.

---

## 6. Tiempo simulado y rollover

### Ejercicio 6.1 — Básico

¿Dónde vive el tiempo simulado de la suite del botón?

### Ejercicio 6.2 — Intermedio

¿Por qué avanzar 1000 ms simulados no tarda un segundo real?

### Ejercicio 6.3 — Intermedio

Para un debounce de 40 ms, ¿qué se espera a 39 y a 40 ms?

### Ejercicio 6.4 — Avanzado

Calcula el valor del contador tras sumar 40 a `UINT32_MAX - 20`.

### Ejercicio 6.5 — Intermedio

¿Qué propiedad de la resta sin signo permite comprobar rollover?

### Ejercicio 6.6 — Avanzado

Explica para qué sirve `millis_step_ms` en el fake HX711.

### Ejercicio 6.7 — Intermedio

¿Avanzar el reloj falso ejecuta automáticamente `operation_indicator_update()`?

### Ejercicio 6.8 — Práctica

Diseña un test de frontera para un periodo de parpadeo de 250 ms.

---

## 7. Suite del botón

### Ejercicio 7.1 — Básico

¿Qué nivel representa pulsador liberado y cuál pulsado?

### Ejercicio 7.2 — Básico

¿Cuántos pines modela `fake_hal.cpp`?

### Ejercicio 7.3 — Intermedio

¿Por qué el fake guarda modo de pin y nivel de entrada por separado?

### Ejercicio 7.4 — Intermedio

¿Cómo se comprueba que `button_init()` solicita pull-up?

### Ejercicio 7.5 — Avanzado

Describe una cronología de rebote que deba producir un solo evento.

### Ejercicio 7.6 — Intermedio

¿Qué impide repetir el evento de hold en cada llamada?

### Ejercicio 7.7 — Avanzado

¿Por qué hay que probar una liberación entre dos holds?

### Ejercicio 7.8 — Práctica

Propón un caso adicional útil para el botón y su expectativa.

---

## 8. Modelo falso del HX711

### Ejercicio 8.1 — Básico

¿Qué dos pines concretos recuerda el fake?

### Ejercicio 8.2 — Básico

¿Qué significa `conversion_ready = false` para `DOUT`?

### Ejercicio 8.3 — Intermedio

¿Por qué `fake_hx711_platform_load_raw_24()` aplica una máscara?

### Ejercicio 8.4 — Avanzado

Explica cómo se calcula el primer bit devuelto de una palabra de 24 bits.

### Ejercicio 8.5 — Intermedio

¿Qué flanco cuenta el fake como pulso?

### Ejercicio 8.6 — Avanzado

¿Por qué el conteo se reinicia al entrar en la región crítica?

### Ejercicio 8.7 — Intermedio

¿Qué datos registra el fake sobre una región crítica?

### Ejercicio 8.8 — Avanzado

Identifica dos maneras en que un error del fake podría ocultar un error real.

---

## 9. Suite del driver HX711

### Ejercicio 9.1 — Básico

¿Cuántos tests contiene la suite?

### Ejercicio 9.2 — Básico

Relaciona 25, 26 y 27 pulsos con canal y ganancia.

### Ejercicio 9.3 — Intermedio

¿Qué valor representa `0x00FFFFFF` después de extensión de signo?

### Ejercicio 9.4 — Avanzado

¿Por qué se prueba también `0x00800000`?

### Ejercicio 9.5 — Intermedio

¿Qué debe ocurrir con el parámetro de salida si una lectura termina en timeout?

### Ejercicio 9.6 — Avanzado

¿Qué significa restaurar la ganancia anterior tras fallar `set_gain()`?

### Ejercicio 9.7 — Intermedio

¿Qué tres comportamientos de potencia están automatizados?

### Ejercicio 9.8 — Avanzado

¿Qué prueba física de potencia sigue pendiente?

---

## 10. Suite del indicador de nivel

### Ejercicio 10.1 — Básico

¿Cuántos tests contiene la suite?

### Ejercicio 10.2 — Básico

¿Qué estado se espera tras `init()`?

### Ejercicio 10.3 — Intermedio

Explica la diferencia entre el umbral inicial de 100 g y la salida de
`VERY_LOW` a 120 g.

### Ejercicio 10.4 — Intermedio

¿Qué estados se esperan a 81 g y 80 g partiendo de `LOW`?

### Ejercicio 10.5 — Avanzado

¿Por qué es necesario reiniciar el módulo al probar varias fronteras iniciales?

### Ejercicio 10.6 — Intermedio

¿Qué se espera a 249 y 250 ms en `VERY_LOW`?

### Ejercicio 10.7 — Avanzado

¿Por qué se prueba un salto directo de `VERY_LOW` a `HIGH`?

### Ejercicio 10.8 — Práctica

Construye una tabla de las seis fronteras con histéresis de los cuatro estados.

---

## 11. Suite del indicador de operaciones

### Ejercicio 11.1 — Básico

¿Cuántos tests contiene la suite?

### Ejercicio 11.2 — Básico

¿Qué modo enciende permanentemente los tres LED?

### Ejercicio 11.3 — Intermedio

¿Qué diferencia hay entre modo persistente y patrón temporal?

### Ejercicio 11.4 — Intermedio

Describe la secuencia de éxito.

### Ejercicio 11.5 — Intermedio

Describe la secuencia de error y su retorno.

### Ejercicio 11.6 — Avanzado

¿Por qué se prueban por separado `clear()` y `set_mode()` como cancelaciones?

### Ejercicio 11.7 — Avanzado

¿Qué debe ocurrir al pasar un valor de enum inválido?

### Ejercicio 11.8 — Práctica

Diseña un caso que detecte un parpadeo de éxito con una transición de más.

---

## 12. Cobertura, límites y diagnóstico

### Ejercicio 12.1 — Básico

Suma los tests de las cuatro suites.

### Ejercicio 12.2 — Intermedio

¿Se midió cobertura de líneas o ramas en este hito?

### Ejercicio 12.3 — Avanzado

Explica por qué 100 % de líneas, si se midiera, tampoco demostraría corrección.

### Ejercicio 12.4 — Básico

Enumera cuatro propiedades físicas que native no puede validar.

### Ejercicio 12.5 — Intermedio

Un test falla solo a 40 ms exactos. ¿Qué revisarías primero?

### Ejercicio 12.6 — Intermedio

El linker informa de `multiple definition of hal_gpio_read`. ¿Cuál es la causa
probable?

### Ejercicio 12.7 — Avanzado

Native pasa pero el LED real no enciende. Propón tres zonas de diagnóstico.

### Ejercicio 12.8 — Avanzado

¿Por qué no debe modificarse producción antes de descartar un error del test?

---

## 13. Diseño, práctica y siguiente etapa

### Ejercicio 13.1 — Intermedio

¿Qué revela la facilidad de sustituir el reloj sobre la arquitectura de `v0.6`?

### Ejercicio 13.2 — Avanzado

¿Qué problema de testabilidad produciría un `delay(3000)` dentro del botón?

### Ejercicio 13.3 — Intermedio

¿Por qué los soportes de indicador son locales a cada suite en vez de un fake
universal?

### Ejercicio 13.4 — Avanzado

¿Cuándo sería razonable extraer soporte común entre suites?

### Ejercicio 13.5 — Práctica

Escribe los cinco comandos de validación registrados en el hito.

### Ejercicio 13.6 — Práctica

Diseña una regresión controlada que deba detectar exactamente una suite.

### Ejercicio 13.7 — Intermedio

¿Cuál es el primer commit y el objetivo de la Lección 09?

### Ejercicio 13.8 — Avanzado

Explica cómo los tests de `v0.7` reducen el riesgo de sustituir GPIO Arduino por
registros AVR sin demostrar por sí solos que el nuevo backend sea correcto.
