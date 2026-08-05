# Ejercicios — Lección 17

## Cómo utilizar este archivo

Responde antes de consultar `solutions.md`. En los ejercicios de arranque,
separa siempre bootloader, runtime, framework y aplicación. En los ejercicios
de interrupciones, indica por separado permiso global, permiso periférico y
evento. En los de build, distingue archivo presente, objeto compilado y símbolo
enlazado.

Las marcas son:

- **Básico**: vocabulario y lectura directa.
- **Intermedio**: relacionar varias piezas.
- **Avanzado**: justificar, predecir o diagnosticar.
- **Práctica**: calcular, diseñar o modificar una copia temporal.

---

## 1. Historia, alcance y commits

### Ejercicio 1.1 — Básico

Indica el tag inicial, el primer commit y el tag final de la etapa.

### Ejercicio 1.2 — Básico

Enumera los siete commits en orden y clasifica cada uno.

### Ejercicio 1.3 — Intermedio

¿Qué cinco rutas cambian entre `v0.15` y `v0.16`?

### Ejercicio 1.4 — Avanzado

Explica por qué el renombrado de `main.cpp` es relevante aunque Git indique
similitud del 100 %.

### Ejercicio 1.5 — Intermedio

¿Por qué se añade un entorno temporal antes de seleccionar producción?

### Ejercicio 1.6 — Básico

¿Qué commit introduce las 34 líneas históricas de `main_avr.cpp`?

### Ejercicio 1.7 — Avanzado

Explica la relación entre los dos padres del merge `65be292`.

### Ejercicio 1.8 — Práctica

Construye una tabla con commit, cambio observable y evidencia necesaria.

---

## 2. Bootloader, runtime, framework y aplicación

### Ejercicio 2.1 — Básico

Define bootloader, runtime AVR y Arduino Core en una frase cada uno.

### Ejercicio 2.2 — Intermedio

Ordena: `app_init()`, reset, `main()`, bootloader, startup AVR y `sei()`.

### Ejercicio 2.3 — Básico

¿Qué componente llama a `setup()` y `loop()` en el entorno Arduino?

### Ejercicio 2.4 — Avanzado

¿Por qué retirar Arduino Core no implica escribir el vector de reset?

### Ejercicio 2.5 — Intermedio

Clasifica estas responsabilidades: carga serie, copiar `.data`, configurar
Timer1, llamar repetidamente a `app_update()`.

### Ejercicio 2.6 — Avanzado

Refuta la frase: “`main()` es siempre la primera instrucción tras reset”.

### Ejercicio 2.7 — Intermedio

¿Qué parte de la secuencia se reemplaza realmente en `v0.16`?

### Ejercicio 2.8 — Práctica

Dibuja las secuencias Arduino y directa hasta la segunda iteración de aplicación.

---

## 3. Lectura de `main_avr.cpp`

### Ejercicio 3.1 — Básico

Escribe la firma exacta del punto de entrada.

### Ejercicio 3.2 — Intermedio

Explica qué significan `int`, `main` y `(void)`.

### Ejercicio 3.3 — Intermedio

¿Por qué el archivo usa extensión `.cpp` si su estilo es procedural?

### Ejercicio 3.4 — Avanzado

¿Necesita `main()` un `extern "C"` explícito? Justifica la respuesta.

### Ejercicio 3.5 — Básico

¿Cuántas veces se llama a `app_init()` y dónde está la llamada?

### Ejercicio 3.6 — Intermedio

¿Qué semántica anterior reemplaza el `while (true)`?

### Ejercicio 3.7 — Avanzado

Predice el comportamiento si `app_init()` se mueve dentro del bucle.

### Ejercicio 3.8 — Práctica

Anota cada línea efectiva de `main_avr.cpp` indicando capa y responsabilidad.

---

## 4. Interrupciones y orden de inicialización

### Ejercicio 4.1 — Básico

¿Qué cabecera declara `sei()`?

### Ejercicio 4.2 — Intermedio

¿Qué bit modifica `sei()` y en qué registro se encuentra?

### Ejercicio 4.3 — Básico

Nombra las dos ISR del proyecto necesarias en esta etapa.

### Ejercicio 4.4 — Avanzado

Explica por qué `sei()` no configura Timer1 ni USART0.

### Ejercicio 4.5 — Intermedio

¿Qué bits periféricos habilitan las fuentes de Timer1 y USART0?

### Ejercicio 4.6 — Avanzado

Demuestra paso a paso el bloqueo que aparecería con `app_init(); sei();`.

### Ejercicio 4.7 — Intermedio

¿Por qué es seguro habilitar globalmente antes de inicializar cada periférico?

### Ejercicio 4.8 — Práctica

Diseña una tabla con permiso global, permiso periférico, evento y ejecución de ISR
para cuatro combinaciones distintas.

---

## 5. Runtime, `.data`, `.bss` y C++

### Ejercicio 5.1 — Básico

Enumera cinco tareas realizadas antes de `main()` por el startup estándar.

### Ejercicio 5.2 — Intermedio

Compara la inicialización de `.data` y `.bss`.

### Ejercicio 5.3 — Avanzado

¿Qué síntoma produciría omitir el borrado de `.bss`?

### Ejercicio 5.4 — Intermedio

¿Dónde reside inicialmente el valor de un objeto `.data` en AVR?

### Ejercicio 5.5 — Básico

¿Cuándo se ejecutan los constructores globales respecto a `main()`?

### Ejercicio 5.6 — Avanzado

¿Por qué evitar clases complejas no autoriza a retirar todo el runtime?

### Ejercicio 5.7 — Intermedio

¿Qué implican `-nostartfiles` y `-nostdlib` y por qué no se usan aquí?

### Ejercicio 5.8 — Práctica

Propón dos variables de prueba para verificar `.data` y `.bss` al arrancar.

---

## 6. Timer0, Timer1 y bootloader

### Ejercicio 6.1 — Básico

¿Qué timer usaba Arduino para `millis()` y cuál usa el proyecto?

### Ejercicio 6.2 — Intermedio

¿Por qué Timer0 deja de configurarse en producción directa?

### Ejercicio 6.3 — Avanzado

¿Significa eso que Timer0 queda reservado por el proyecto? Razona.

### Ejercicio 6.4 — Básico

¿Eliminar `framework = arduino` borra el bootloader?

### Ejercicio 6.5 — Intermedio

Describe la ruta de una carga normal desde el PC hasta la aplicación.

### Ejercicio 6.6 — Avanzado

¿Qué demuestra cargar directo, Arduino y directo otra vez?

### Ejercicio 6.7 — Intermedio

Explica la diferencia entre reprogramar la aplicación y reprogramar fuses.

### Ejercicio 6.8 — Práctica

Construye un plan seguro para verificar carga, reset y ciclo de alimentación.

---

## 7. Entornos PlatformIO y filtros

### Ejercicio 7.1 — Básico

¿Cuál es el entorno por defecto final?

### Ejercicio 7.2 — Intermedio

¿Qué tres propiedades conserva el entorno directo aparte de sus filtros?

### Ejercicio 7.3 — Básico

¿Qué línea está ausente en producción y presente en la referencia?

### Ejercicio 7.4 — Avanzado

Explica la diferencia entre `platform`, `board` y `framework`.

### Ejercicio 7.5 — Intermedio

Enumera los cinco archivos excluidos de producción.

### Ejercicio 7.6 — Intermedio

¿Qué archivo se excluye específicamente del entorno Arduino?

### Ejercicio 7.7 — Avanzado

¿Por qué ambos entornos excluyen los cuatro backends Arduino?

### Ejercicio 7.8 — Práctica

A partir de `platformio.ini`, lista las implementaciones activas de entrada,
GPIO, tiempo, almacenamiento y serie en cada entorno de placa.

---

## 8. Linkage, selección y arquitectura

### Ejercicio 8.1 — Básico

¿Qué diferencia hay entre un archivo presente y un objeto enlazado?

### Ejercicio 8.2 — Intermedio

¿Qué fallo esperarías si se enlazasen los dos modelos de entrada?

### Ejercicio 8.3 — Avanzado

¿Por qué `main_arduino.cpp` no define el `main()` que ejecuta el Core?

### Ejercicio 8.4 — Intermedio

¿Dónde sigue siendo necesario `extern "C"` en el proyecto?

### Ejercicio 8.5 — Avanzado

Explica por qué no hizo falta un puente C-a-C++ nuevo en esta etapa.

### Ejercicio 8.6 — Básico

¿Qué módulos de aplicación cambian entre ambos tags?

### Ejercicio 8.7 — Avanzado

¿Qué demuestra arquitectónicamente que `app.cpp` no cambie?

### Ejercicio 8.8 — Práctica

Dibuja la arquitectura desde `main_avr.cpp` hasta consola, HX711 y tres HAL.

---

## 9. Build, ELF y LTO

### Ejercicio 9.1 — Básico

¿Qué diferencia hay entre compilar y enlazar?

### Ejercicio 9.2 — Intermedio

Enumera tres clases de error detectadas por el build directo.

### Ejercicio 9.3 — Básico

¿Cuántos `main()` y cuántas ISR relevantes debe contener el ELF?

### Ejercicio 9.4 — Intermedio

¿Qué vectores corresponden a Timer1 Compare Match A y recepción USART0?

### Ejercicio 9.5 — Avanzado

¿Qué aporta inspeccionar el ELF frente a inspeccionar la carpeta `src/`?

### Ejercicio 9.6 — Avanzado

Explica cómo LTO puede hacer desaparecer un nombre sin eliminar su lógica.

### Ejercicio 9.7 — Intermedio

Nombra cuatro símbolos o familias Arduino cuya ausencia se comprobó.

### Ejercicio 9.8 — Práctica

Diseña una lista de comprobaciones ELF que evite conclusiones excesivas.

---

## 10. Validación física y regresión

### Ejercicio 10.1 — Básico

¿Cuántas suites nativas y cuántos tests contiene el hito?

### Ejercicio 10.2 — Intermedio

Desglosa los 177 casos por suite.

### Ejercicio 10.3 — Avanzado

¿Por qué no se añadió un test unitario específico de `main()`?

### Ejercicio 10.4 — Intermedio

¿Qué riesgo de `sei()` cubre mejor la prueba física que una suite nativa?

### Ejercicio 10.5 — Básico

Enumera cinco funciones comprobadas en el Nano.

### Ejercicio 10.6 — Avanzado

¿Por qué 177/177 no demuestra por sí solo que el firmware arranca?

### Ejercicio 10.7 — Intermedio

Separa evidencia de regresión, integración, despliegue y persistencia.

### Ejercicio 10.8 — Práctica

Escribe una matriz de pruebas con reset, entrada serie, tara, EEPROM y LEDs.

---

## 11. Memoria, bare-metal y dependencias

### Ejercicio 11.1 — Básico

Indica SRAM y Flash de los dos entornos de placa.

### Ejercicio 11.2 — Intermedio

Calcula la diferencia de memoria controlada.

### Ejercicio 11.3 — Avanzado

¿Por qué −308 bytes no es “el tamaño del Arduino Core” universal?

### Ejercicio 11.4 — Básico

Define *bare-metal* según la frontera de este hito.

### Ejercicio 11.5 — Intermedio

Enumera cinco dependencias que permanecen.

### Ejercicio 11.6 — Avanzado

Clasifica esas dependencias como toolchain, runtime, metadata o despliegue.

### Ejercicio 11.7 — Intermedio

¿Qué diferencia hay entre dependencia de aplicación y de toolchain?

### Ejercicio 11.8 — Práctica

Redacta una descripción precisa del hito sin usar la frase “se eliminó todo”.

---

## 12. Riesgos, no objetivos y documentación

### Ejercicio 12.1 — Básico

Nombra cuatro no objetivos de la etapa.

### Ejercicio 12.2 — Intermedio

Relaciona falta de `sei()`, doble entry point y Core retenido con sus síntomas.

### Ejercicio 12.3 — Avanzado

¿Por qué añadir un linker script propio habría empeorado la capacidad de diagnóstico?

### Ejercicio 12.4 — Intermedio

¿Qué defecto editorial contiene `avr-entrypoint-notes.md`?

### Ejercicio 12.5 — Avanzado

¿Por qué esa duplicación no indica dos vectores iguales en el ELF?

### Ejercicio 12.6 — Intermedio

¿Qué evidencia usarías si el build funciona pero el banner nunca aparece?

### Ejercicio 12.7 — Avanzado

Propón un hito separado para watchdog o sueño y justifica la separación.

### Ejercicio 12.8 — Práctica

Construye un árbol de diagnóstico para “el firmware no supera la tara inicial”.

---

## 13. Síntesis y modificación controlada

### Ejercicio 13.1 — Básico

Resume el cambio de `v0.15` a `v0.16` en tres frases.

### Ejercicio 13.2 — Intermedio

Explica la ruta completa desde reset hasta una lectura HX711.

### Ejercicio 13.3 — Avanzado

Defiende el orden de los seis commits de rama antes del merge.

### Ejercicio 13.4 — Intermedio

¿Qué cambiaría si el startup dejase las interrupciones habilitadas por defecto?

### Ejercicio 13.5 — Avanzado

Compara prueba unitaria, inspección ELF y prueba física para este hito.

### Ejercicio 13.6 — Práctica

En una copia temporal, invierte `sei()` y `app_init()` y predice el primer punto
observable de bloqueo antes de probar hardware.

### Ejercicio 13.7 — Práctica

En una copia temporal, activa ambos entry points y registra el error exacto de
compilación o enlace. No modifiques la rama de estudio.

### Ejercicio 13.8 — Avanzado

Explica por qué `v0.16` es un cierre técnico bare-metal y no todavía el cierre
de producto `v1.0`.
