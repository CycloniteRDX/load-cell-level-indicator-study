# Ejercicios — Lección 11

## Cómo utilizar este archivo

Responde antes de consultar `solutions.md`. En los ejercicios numéricos escribe
las unidades y separa lectura bruta, promedio, tara, cuentas netas, factor y
masa.

Las marcas son:

- **Básico**: vocabulario y lectura directa.
- **Intermedio**: relacionar varias piezas del diseño.
- **Avanzado**: justificar, predecir o diagnosticar.
- **Práctica**: calcular, diseñar o modificar una copia temporal.

---

## 1. Historia, alcance y responsabilidades

### Ejercicio 1.1 — Básico

Indica el tag inicial, el primer commit y el tag final de esta etapa.

### Ejercicio 1.2 — Básico

Enumera los seis commits en orden y resume el papel de cada uno.

### Ejercicio 1.3 — Intermedio

¿Qué archivos de producción cambian entre `v0.9` y `v0.10`? Explica por qué la
respuesta es relevante.

### Ejercicio 1.4 — Básico

Enumera las responsabilidades que pertenecen al módulo `scale`.

### Ejercicio 1.5 — Intermedio

¿Qué diferencia existe entre la pregunta respondida por `native_hx711` y la
respondida por `native_scale`?

### Ejercicio 1.6 — Avanzado

Explica por qué repetir en `native_scale` la simulación de pulsos `PD_SCK` sería
una mala elección de frontera.

### Ejercicio 1.7 — Intermedio

¿Qué cinco tipos de artefactos añade esta etapa al repositorio?

### Ejercicio 1.8 — Básico

Indica el primer commit y el tag final de la siguiente etapa.

---

## 2. PlatformIO, compilación y enlazado

### Ejercicio 2.1 — Básico

¿Qué significa `platform = native` en el entorno `native_scale`?

### Ejercicio 2.2 — Intermedio

Explica conjuntamente `test_build_src = yes`, `-<*>` y `+<scale.cpp>`.

### Ejercicio 2.3 — Intermedio

Enumera los tres archivos principales que forman el ejecutable
`native_scale`.

### Ejercicio 2.4 — Intermedio

¿Por qué no se enlazan `hx711_driver.c` ni `hx711_platform.c`?

### Ejercicio 2.5 — Avanzado

Describe cómo el enlazador resuelve una llamada de `scale.cpp` a
`hx711_read_raw()`.

### Ejercicio 2.6 — Avanzado

¿Qué ocurriría si el entorno incluyese simultáneamente el driver real y el
fake, ambos definiendo `hx711_init()`?

### Ejercicio 2.7 — Intermedio

¿Por qué añadir `test/test_scale/` no introduce el fake en el firmware del
Nano?

### Ejercicio 2.8 — Práctica

Dibuja el grafo de dependencias del ejecutable native y el del firmware del
Nano, marcando qué implementación satisface la API HX711 en cada uno.

---

## 3. Estado y cola del fake

### Ejercicio 3.1 — Básico

¿Qué tres respuestas simples puede configurar el fake sin usar la cola?

### Ejercicio 3.2 — Intermedio

¿Por qué cada entrada de `fake_hx711_reading_t` guarda un estado y un valor?

### Ejercicio 3.3 — Intermedio

Distingue `prepared_reading_count` de `consumed_reading_count`.

### Ejercicio 3.4 — Intermedio

¿Qué significa que `sequence_exhausted` sea `true`?

### Ejercicio 3.5 — Avanzado

Se preparan cinco lecturas, el algoritmo consume tres y retorna. Predice los
contadores y el flag de agotamiento.

### Ejercicio 3.6 — Avanzado

Se preparan dos lecturas y el algoritmo intenta una tercera. Predice el estado
devuelto por el fake y sus variables observables.

### Ejercicio 3.7 — Intermedio

¿Por qué el array tiene 256 posiciones si `samples` solo llega a 255?

### Ejercicio 3.8 — Avanzado

¿Por qué los contadores de la cola son `uint16_t` y no `uint8_t`?

---

## 4. Dobles, aislamiento y helpers

### Ejercicio 4.1 — Básico

Explica cuándo el fake actúa como stub y cuándo actúa como spy.

### Ejercicio 4.2 — Intermedio

¿Qué reinicia `setUp()` antes de cada test?

### Ejercicio 4.3 — Avanzado

¿Por qué `setUp()` no reinicia automáticamente `tare_offset` y
`current_calibration_factor`?

### Ejercicio 4.4 — Intermedio

Distingue `fake_hx711_driver_reset()` de una inicialización correcta de
`scale_init()`.

### Ejercicio 4.5 — Avanzado

¿Cómo evita la suite depender del orden de ejecución si las variables de
`scale` duran todo el proceso?

### Ejercicio 4.6 — Intermedio

¿Para qué sirve `establish_non_default_scale_state()`?

### Ejercicio 4.7 — Avanzado

¿Por qué es útil que `push_constant_readings()` contenga una aserción en cada
inserción?

### Ejercicio 4.8 — Práctica

Escribe el esquema Arrange-Act-Assert de un test que compruebe un timeout de
inicialización conservando un factor y un offset previos.

---

## 5. Inicialización y actualización transaccional

### Ejercicio 5.1 — Básico

Enumera la secuencia completa de `scale_init()`.

### Ejercicio 5.2 — Intermedio

¿Qué pines y qué timeout debe enviar `scale_init()` al driver?

### Ejercicio 5.3 — Avanzado

¿Por qué un fallo de `hx711_init()` debe evitar `hx711_wait_ready()`?

### Ejercicio 5.4 — Intermedio

¿Cuándo se reinician el offset a cero y el factor a uno?

### Ejercicio 5.5 — Avanzado

Explica qué significa actualización transaccional en este módulo.

### Ejercicio 5.6 — Intermedio

Predice el estado tras una reinicialización correcta cuando antes había offset
1234 y factor 45.5.

### Ejercicio 5.7 — Intermedio

Predice el estado anterior si `hx711_wait_ready()` devuelve timeout.

### Ejercicio 5.8 — Práctica

Propón las aserciones mínimas para distinguir un fallo temprano correcto de una
implementación que espera igualmente después de fallar init.

---

## 6. Factor de calibración y punto flotante

### Ejercicio 6.1 — Básico

Indica la fórmula de conversión y las unidades del factor.

### Ejercicio 6.2 — Intermedio

¿Por qué un factor negativo puede ser válido?

### Ejercicio 6.3 — Intermedio

Enumera todas las categorías de factores rechazados por `v0.10`.

### Ejercicio 6.4 — Avanzado

¿Por qué `fabsf(factor) < 0.000001F` no basta para rechazar NaN?

### Ejercicio 6.5 — Intermedio

¿Se aceptan `+0.000001F` y `-0.000001F`? Justifica la respuesta con el
operador usado.

### Ejercicio 6.6 — Avanzado

¿Qué propiedad debe cumplir el factor anterior cuando se intenta asignar NaN?

### Ejercicio 6.7 — Intermedio

¿Por qué se usa `TEST_ASSERT_FLOAT_WITHIN()` y no igualdad exacta?

### Ejercicio 6.8 — Práctica

Clasifica como válido o inválido: `46.0F`, `-46.0F`, `0.0F`, `-0.0F`,
`0.0000005F`, `-0.000001F`, infinito y NaN.

---

## 7. Tara y fallos posicionales

### Ejercicio 7.1 — Básico

¿Cuántas muestras usa una tara en esta versión?

### Ejercicio 7.2 — Intermedio

Calcula la tara de diez parejas formadas por `1200` y `-800`.

### Ejercicio 7.3 — Avanzado

¿Por qué se calcula primero en `new_tare_offset` y solo después se asigna al
estado?

### Ejercicio 7.4 — Intermedio

Si la primera lectura falla, ¿cuántas llamadas y consumos deben registrarse?

### Ejercicio 7.5 — Intermedio

Si fallan la octava de 20 lecturas, ¿cuántas entradas se consumen?

### Ejercicio 7.6 — Avanzado

¿Por qué una tara debe fallar si solo la vigésima lectura devuelve timeout?

### Ejercicio 7.7 — Intermedio

¿Qué demuestra el test de dos taras correctas consecutivas?

### Ejercicio 7.8 — Avanzado

¿Qué limitación de observabilidad produce que `scale_tare()` devuelva `void`?

---

## 8. Promedios y cuentas netas

### Ejercicio 8.1 — Básico

Escribe la fórmula completa de `scale_read_net_counts()`.

### Ejercicio 8.2 — Intermedio

Con offset 1000 y lectura única 1250, calcula las cuentas netas.

### Ejercicio 8.3 — Intermedio

¿Qué debe ocurrir si el puntero de salida es nulo?

### Ejercicio 8.4 — Intermedio

¿Qué debe ocurrir si `samples` vale cero?

### Ejercicio 8.5 — Avanzado

Calcula el promedio entero de `-9, -8, -7, -6` según C++ y compáralo con el
resultado matemático exacto.

### Ejercicio 8.6 — Intermedio

Usando el promedio anterior y offset `-100`, calcula las cuentas netas.

### Ejercicio 8.7 — Avanzado

Explica por qué un error intermedio no debe modificar el parámetro de salida.

### Ejercicio 8.8 — Práctica

Diseña una secuencia de cinco muestras con error en la tercera y especifica
valor centinela, llamadas, consumos y salida final.

---

## 9. Rango aritmético

### Ejercicio 9.1 — Básico

Indica los límites con signo de una lectura HX711 de 24 bits.

### Ejercicio 9.2 — Básico

Indica los límites de `int32_t`.

### Ejercicio 9.3 — Intermedio

Calcula `8 388 607 × 255`.

### Ejercicio 9.4 — Intermedio

Calcula `-8 388 608 × 255`.

### Ejercicio 9.5 — Avanzado

Demuestra si ambos productos caben en `int32_t` y calcula el margen restante.

### Ejercicio 9.6 — Avanzado

¿Seguiría siendo segura la suma positiva con 256 muestras máximas?

### Ejercicio 9.7 — Avanzado

¿Qué cambiaría en el análisis si `samples` fuese `uint16_t`?

### Ejercicio 9.8 — Práctica

Para un ADC con signo de 25 bits y 255 muestras, calcula el peor producto y
decide si hace falta `int64_t`.

---

## 10. Peso, signos y parámetros de salida

### Ejercicio 10.1 — Básico

Enumera el orden de operaciones de `scale_read_weight()`.

### Ejercicio 10.2 — Intermedio

Con offset `-170000`, bruto `-100000` y factor `46.5`, calcula neto y masa.

### Ejercicio 10.3 — Intermedio

Calcula `455 / -45.5` y explica qué propiedad prueba.

### Ejercicio 10.4 — Intermedio

Calcula `(545 - 1000) / 45.5` y explica qué propiedad prueba.

### Ejercicio 10.5 — Avanzado

¿Por qué un puntero nulo debe evitar incluso la consulta `hx711_is_ready()`?

### Ejercicio 10.6 — Avanzado

Si el ADC no está listo, ¿qué debe ocurrir con el centinela y con
`read_raw_call_count`?

### Ejercicio 10.7 — Intermedio

Si readiness es correcto pero la lectura devuelve timeout, indica las llamadas
esperadas y el estado de salida.

### Ejercicio 10.8 — Práctica

Diseña un test con neto positivo, factor negativo y centinela inicial que
compruebe resultado, readiness y consumo.

---

## 11. C, C++ y diferencias de plataforma

### Ejercicio 11.1 — Básico

¿Qué tres archivos principales se compilan como C++ o como C?

### Ejercicio 11.2 — Intermedio

¿Para qué sirve `extern "C"` en la cabecera del fake?

### Ejercicio 11.3 — Avanzado

¿Qué problema de enlazado aparecería si C++ aplicase name mangling a las
declaraciones del fake?

### Ejercicio 11.4 — Intermedio

¿Convierte `extern "C"` el contenido de una función C++ en lenguaje C?

### Ejercicio 11.5 — Intermedio

Compara el tamaño típico de `long` en AVR y en un host Linux de 64 bits.

### Ejercicio 11.6 — Avanzado

¿Por qué usar `int32_t` en las cuentas reduce el riesgo de diferencias entre
targets?

### Ejercicio 11.7 — Avanzado

Enumera tres propiedades AVR que un test native no puede demostrar.

### Ejercicio 11.8 — Práctica

Explica qué validación adicional harías si el test pasa en el PC pero el build
del Nano falla.

---

## 12. Cobertura, regresión y diagnóstico

### Ejercicio 12.1 — Básico

Distribuye los 32 tests nuevos entre sus cinco grupos.

### Ejercicio 12.2 — Básico

Indica los tests de cada suite y el total nativo de `v0.10`.

### Ejercicio 12.3 — Intermedio

¿Por qué ejecutar las 56 pruebas anteriores sigue siendo necesario?

### Ejercicio 12.4 — Avanzado

Explica por qué 32 tests no significan automáticamente buena cobertura.

### Ejercicio 12.5 — Intermedio

Enumera cinco responsabilidades que quedan fuera de `native_scale`.

### Ejercicio 12.6 — Avanzado

¿Por qué un fake incorrecto puede producir tests verdes y hardware fallido?

### Ejercicio 12.7 — Intermedio

¿Cuánta flash y SRAM adicionales consume la suite en el ejecutable del Nano?

### Ejercicio 12.8 — Práctica

Diagnostica este síntoma: la prueba de tara con error intermedio consume también
las lecturas preparadas después del timeout.

---

## 13. Diseño y razonamiento aplicado

### Ejercicio 13.1 — Avanzado

Compara sustitución por enlazado con inyección mediante punteros a función.

### Ejercicio 13.2 — Avanzado

¿Qué ventajas y costes tendría una interfaz virtual `IHx711`?

### Ejercicio 13.3 — Intermedio

¿Por qué no conviene eliminar `static` de las variables privadas solo para
probarlas?

### Ejercicio 13.4 — Avanzado

¿Qué ganaría la API si `scale_tare()` devolviese `bool` y qué cambiaría
históricamente?

### Ejercicio 13.5 — Práctica

Diseña un test para comprobar redondeo al entero más cercano si el algoritmo de
promedio se cambiase explícitamente.

### Ejercicio 13.6 — Práctica

Propón una prueba de integración que combine `scale` y el driver real sin usar
hardware. Explica qué frontera y qué coste tendría.

### Ejercicio 13.7 — Avanzado

Resume los tres planos de validación y una clase de fallo exclusiva de cada uno.

### Ejercicio 13.8 — Práctica

Escribe una explicación de cinco pasos que conecte una lectura bruta preparada
en el fake con una aserción final de masa, indicando dónde actúa cada módulo.
