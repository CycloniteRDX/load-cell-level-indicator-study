# Ejercicios — Lección 18

## Cómo utilizar este archivo

Responde antes de consultar `solutions.md`. En los ejercicios de release,
distingue siempre firmware, tooling, documentación y evidencia. En los de
PowerShell, separa error del shell y exit code de un programa nativo. En los de
validación, indica qué demuestra cada prueba y qué queda fuera de su alcance.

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

Enumera los cinco commits en orden y clasifica su papel.

### Ejercicio 1.3 — Intermedio

¿Qué cuatro rutas cambian entre `v0.16` y `v1.0`?

### Ejercicio 1.4 — Avanzado

Demuestra que el firmware de producción no cambia usando rutas del árbol.

### Ejercicio 1.5 — Intermedio

¿Cuál es el único archivo ejecutable nuevo y en qué procesador se ejecuta?

### Ejercicio 1.6 — Básico

¿Qué commit homogeneiza el idioma del historial de producción?

### Ejercicio 1.7 — Avanzado

Explica por qué 612 líneas de diff en `project-seed.md` no representan 612
líneas de firmware nuevo.

### Ejercicio 1.8 — Práctica

Construye una tabla commit → artefacto → evidencia necesaria.

---

## 2. Release, prototipo y versión

### Ejercicio 2.1 — Básico

Define “baseline reproducible” en el contexto de esta lección.

### Ejercicio 2.2 — Intermedio

¿Por qué una release puede aportar valor sin modificar `src/`?

### Ejercicio 2.3 — Básico

Explica por separado `functional prototype` y `v1.0`.

### Ejercicio 2.4 — Avanzado

Refuta: “Al llamarse 1.0, el dispositivo ya es un producto industrial”.

### Ejercicio 2.5 — Intermedio

¿Por qué el nombre `v1.0-functional-prototype` no aplica estrictamente la
gramática de SemVer 2.0?

### Ejercicio 2.6 — Avanzado

¿Qué idea útil de Semantic Versioning sí conserva esta release?

### Ejercicio 2.7 — Intermedio

Distingue hito técnico `v0.16` y cierre de producto `v1.0`.

### Ejercicio 2.8 — Práctica

Escribe una definición de terminado de tres frases que no prometa madurez
industrial.

---

## 3. README, notas y reproducibilidad

### Ejercicio 3.1 — Básico

Enumera cinco preguntas que responde el README raíz.

### Ejercicio 3.2 — Intermedio

¿Por qué el pinout es parte de la reproducibilidad aunque ya exista `config.h`?

### Ejercicio 3.3 — Básico

¿Qué diferencia de propósito hay entre README y notas de release?

### Ejercicio 3.4 — Avanzado

Explica por qué un diagrama arquitectónico debe contrastarse con el build real.

### Ejercicio 3.5 — Intermedio

¿Qué precondición del puerto COM documenta el README?

### Ejercicio 3.6 — Avanzado

Resuelve la aparente contradicción entre “release candidate” en el README y el
tag final `v1.0`.

### Ejercicio 3.7 — Intermedio

¿Por qué producción se homogeneiza en inglés mientras estudio sigue en castellano?

### Ejercicio 3.8 — Práctica

Diseña un checklist mínimo para que otra persona repita build, upload y prueba.

---

## 4. PowerShell, modo estricto y errores

### Ejercicio 4.1 — Básico

¿Dónde se ejecuta `run-native-tests.ps1` y por qué no ocupa Flash del Nano?

### Ejercicio 4.2 — Intermedio

¿Qué aportan `[CmdletBinding()]` y `param()`?

### Ejercicio 4.3 — Básico

¿Qué clase de errores ayuda a descubrir `Set-StrictMode -Version Latest`?

### Ejercicio 4.4 — Avanzado

¿Por qué StrictMode no demuestra que PlatformIO exista ni que los tests pasen?

### Ejercicio 4.5 — Intermedio

Explica `$ErrorActionPreference = "Stop"`.

### Ejercicio 4.6 — Avanzado

¿Por qué el script necesita además comprobar `$LASTEXITCODE`?

### Ejercicio 4.7 — Intermedio

Clasifica: `throw` por no encontrar PlatformIO y exit code 1 de Unity.

### Ejercicio 4.8 — Práctica

Escribe pseudocódigo que separe error de infraestructura y fallo de suite.

---

## 5. Localización de PlatformIO

### Ejercicio 5.1 — Básico

¿Qué busca primero `Find-PlatformIO`?

### Ejercicio 5.2 — Intermedio

¿Qué evita `-CommandType Application`?

### Ejercicio 5.3 — Básico

¿Por qué se usa `SilentlyContinue` en la primera búsqueda?

### Ejercicio 5.4 — Intermedio

Construye la ruta fallback para un `$HOME` igual a `C:\Users\Marcos`.

### Ejercicio 5.5 — Básico

¿Qué diferencia conceptual hay entre `Join-Path` y `Test-Path`?

### Ejercicio 5.6 — Avanzado

¿Qué demuestra y qué no demuestra que `Test-Path` devuelva verdadero?

### Ejercicio 5.7 — Avanzado

Identifica una limitación multiplataforma del fallback histórico.

### Ejercicio 5.8 — Práctica

Diseña una ampliación que acepte una ruta explícita sin cambiar el comportamiento
por defecto.

---

## 6. Array, bucle e invocación

### Ejercicio 6.1 — Básico

Enumera los ocho entornos en el orden del array.

### Ejercicio 6.2 — Intermedio

¿Qué ventaja y coste tiene declarar el inventario explícitamente?

### Ejercicio 6.3 — Básico

¿De dónde obtiene `$totalSuites` el valor ocho?

### Ejercicio 6.4 — Intermedio

¿Qué muestra la etiqueta antes de ejecutar la cuarta suite si las tres primeras
han pasado?

### Ejercicio 6.5 — Básico

¿Qué hace el operador `&`?

### Ejercicio 6.6 — Avanzado

Reescribe la invocación multilínea de PlatformIO en una sola línea efectiva.

### Ejercicio 6.7 — Intermedio

¿Por qué el bucle es secuencial y qué coste tiene?

### Ejercicio 6.8 — Práctica

Dibuja el estado de `completedSuites`, `environment` y `LASTEXITCODE` durante dos
iteraciones exitosas.

---

## 7. Exit codes y política fail-fast

### Ejercicio 7.1 — Básico

¿Cuándo se copia `$LASTEXITCODE`?

### Ejercicio 7.2 — Intermedio

¿Por qué conviene copiarlo antes de ejecutar otra aplicación?

### Ejercicio 7.3 — Básico

¿Cuándo aumenta `$completedSuites`?

### Ejercicio 7.4 — Avanzado

Predice el resultado si `native_scale` devuelve 2.

### Ejercicio 7.5 — Intermedio

¿Por qué se propaga el mismo código 2 en lugar de usar siempre 1?

### Ejercicio 7.6 — Avanzado

Compara fail-fast con ejecutar todas las suites y acumular fallos.

### Ejercicio 7.7 — Intermedio

¿Qué demuestra llegar a `exit 0`?

### Ejercicio 7.8 — Práctica

Diseña una variante conceptual que acumule fallos sin perder el código de cada
entorno.

---

## 8. Inventario de tests y cobertura

### Ejercicio 8.1 — Básico

Suma los casos de las ocho suites y verifica el total.

### Ejercicio 8.2 — Intermedio

¿En qué etapa se crean los 177 tests: todos en `v1.0` o acumulativamente?

### Ejercicio 8.3 — Avanzado

Explica por qué el runner podría mostrar “177 expected” después de eliminar un
caso individual.

### Ejercicio 8.4 — Intermedio

¿Qué evidencia adicional permitiría verificar dinámicamente el inventario?

### Ejercicio 8.5 — Básico

¿Qué suite tiene más casos y cuántos?

### Ejercicio 8.6 — Avanzado

¿Por qué los tests nativos no ejecutan necesariamente los backends AVR reales?

### Ejercicio 8.7 — Intermedio

Distingue caso de test, suite y entorno PlatformIO.

### Ejercicio 8.8 — Práctica

Propón una novena suite y enumera los tres lugares mínimos que habría que revisar.

---

## 9. Matriz de validación

### Ejercicio 9.1 — Básico

Enumera seis tipos de evidencia usados en la release.

### Ejercicio 9.2 — Intermedio

¿Qué demuestra un build AVR que no demuestra un test host?

### Ejercicio 9.3 — Intermedio

¿Qué demuestra una prueba física que no demuestra la inspección del ELF?

### Ejercicio 9.4 — Avanzado

Refuta: “Si el firmware compila, Timer1 funciona físicamente”.

### Ejercicio 9.5 — Básico

¿Qué secuencia de tres cargas por bootloader se validó?

### Ejercicio 9.6 — Avanzado

¿Por qué una prueba física completa no sustituye los 177 tests deterministas?

### Ejercicio 9.7 — Intermedio

Distingue evidencia, criterio de aceptación y resultado esperado.

### Ejercicio 9.8 — Práctica

Construye una matriz requisito → evidencia → limitación para cuatro capacidades.

---

## 10. Build, memoria y equivalencia

### Ejercicio 10.1 — Básico

Indica SRAM y Flash del build directo.

### Ejercicio 10.2 — Básico

Indica SRAM y Flash del build Arduino de referencia.

### Ejercicio 10.3 — Intermedio

Calcula las diferencias de SRAM y Flash.

### Ejercicio 10.4 — Avanzado

¿Por qué −308 bytes no es “el tamaño total de Arduino”?

### Ejercicio 10.5 — Intermedio

¿Por qué los documentos y el runner no cambian el binario AVR?

### Ejercicio 10.6 — Avanzado

¿Qué factores podrían cambiar las cifras al recompilar el mismo tag años después?

### Ejercicio 10.7 — Intermedio

¿Qué demuestra la equivalencia efectiva de 66 archivos anotados?

### Ejercicio 10.8 — Práctica

Diseña un experimento controlado para comparar ambos entry points.

---

## 11. Rama, merge y tag

### Ejercicio 11.1 — Básico

Indica los dos padres de `58ccfea`.

### Ejercicio 11.2 — Intermedio

¿Qué aporta conservar un merge explícito frente a mirar solo el árbol final?

### Ejercicio 11.3 — Básico

¿Cuál es el hash del objeto tag y cuál el commit apuntado?

### Ejercicio 11.4 — Avanzado

Explica por qué el objeto tag no es otro commit de firmware.

### Ejercicio 11.5 — Intermedio

¿Por qué publicar el tag remoto es criterio de aceptación?

### Ejercicio 11.6 — Intermedio

¿Qué riesgo elimina exigir un árbol limpio?

### Ejercicio 11.7 — Avanzado

¿Puede un árbol limpio demostrar que el firmware funciona? Justifica.

### Ejercicio 11.8 — Práctica

Escribe una secuencia de comandos de solo lectura para inspeccionar commit, tag,
padres y diff.

---

## 12. Limitaciones, seguridad y trabajo diferido

### Ejercicio 12.1 — Básico

Enumera cinco limitaciones declaradas en `v1.0`.

### Ejercicio 12.2 — Intermedio

¿Por qué documentar una limitación mejora la release sin corregirla?

### Ejercicio 12.3 — Avanzado

Explica por qué una torre de 24 V no puede conectarse a los pines del Nano.

### Ejercicio 12.4 — Intermedio

¿Qué diferencia hay entre firmware validado y sistema eléctrico seguro?

### Ejercicio 12.5 — Avanzado

Describe el fallo de arranque con carga separando mecanismo de tara y política.

### Ejercicio 12.6 — Básico

¿En qué release se abordará la tara segura?

### Ejercicio 12.7 — Intermedio

¿Por qué no debe anticiparse esa solución dentro de la copia de `v1.0`?

### Ejercicio 12.8 — Práctica

Redacta una advertencia operativa para el arranque de `v1.0`.

---

## 13. Síntesis y modificación controlada

### Ejercicio 13.1 — Básico

Resume `v1.0` en una frase que incluya función, evidencia y límite.

### Ejercicio 13.2 — Intermedio

Ordena: commit de README, runner, notas, traducción, merge y tag.

### Ejercicio 13.3 — Avanzado

Diagnostica: las ocho suites pasan, pero el runner se lanzó desde una carpeta
ajena y PlatformIO indica que no hay proyecto.

### Ejercicio 13.4 — Intermedio

¿Qué archivo leerías primero para estudiar el delta y cuál después para ver los
entornos que invoca?

### Ejercicio 13.5 — Avanzado

Diseña un criterio que detecte si el inventario cae de 177 aunque todas las
pruebas restantes pasen.

### Ejercicio 13.6 — Práctica

En una copia temporal, añade un parámetro `-ProjectDir` al pseudocódigo del
runner y explica cómo conservarías el comportamiento por defecto.

### Ejercicio 13.7 — Práctica

Construye una ficha de release con alcance, no objetivos, tests, memoria y
hardware para un hito futuro.

### Ejercicio 13.8 — Avanzado

Defiende o rechaza: “`v1.0` es principalmente documentación”. Usa al menos cuatro
dimensiones de la lección.
