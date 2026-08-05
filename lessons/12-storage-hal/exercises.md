# Ejercicios — Lección 12

## Cómo utilizar este archivo

Responde antes de consultar `solutions.md`. Cuando un ejercicio trate el
registro, escribe offsets, bytes y orden. Cuando trate una ruta de error,
indica también qué operaciones no deben ocurrir.

Las marcas son:

- **Básico**: vocabulario y lectura directa.
- **Intermedio**: relacionar varias piezas.
- **Avanzado**: justificar, predecir o diagnosticar.
- **Práctica**: calcular, diseñar o modificar una copia temporal.

---

## 1. Historia y alcance

### Ejercicio 1.1 — Básico

Indica el tag inicial, el primer commit y el tag final de la etapa.

### Ejercicio 1.2 — Básico

Enumera los ocho commits en orden y resume el papel de cada uno.

### Ejercicio 1.3 — Intermedio

¿Qué API pública permanece sin cambios y por qué es importante?

### Ejercicio 1.4 — Intermedio

Enumera al menos seis responsabilidades mezcladas antes en
`calibration_storage.cpp`.

### Ejercicio 1.5 — Avanzado

Explica por qué esta etapa es una refactorización aunque añada archivos y tests.

### Ejercicio 1.6 — Básico

¿Cuántos tests nuevos y cuántos tests totales hay en `v0.11`?

### Ejercicio 1.7 — Intermedio

¿Qué validación física aporta evidencia que no pueden aportar los tests nativos?

### Ejercicio 1.8 — Básico

Indica el primer commit y el tag final de la siguiente etapa.

---

## 2. Arquitectura y responsabilidades

### Ejercicio 2.1 — Básico

Asigna formato, política y medio físico a sus módulos concretos.

### Ejercicio 2.2 — Intermedio

¿Qué sabe `calibration_record.cpp` y qué ignora deliberadamente?

### Ejercicio 2.3 — Intermedio

¿Qué decisiones pertenecen a `calibration_storage.cpp`?

### Ejercicio 2.4 — Intermedio

¿Por qué `hal_storage` no debe exponer una función `save_calibration()`?

### Ejercicio 2.5 — Avanzado

Dibuja el grafo de dependencias de producción y el del test nativo.

### Ejercicio 2.6 — Avanzado

Explica cómo la dirección de dependencias permite el backend AVR futuro.

### Ejercicio 2.7 — Intermedio

¿Qué dependencia de Arduino desaparece de la capa superior y dónde permanece?

### Ejercicio 2.8 — Práctica

Propón otra clase de dato que podría reutilizar la HAL sin modificarla.

---

## 3. Contrato de la HAL

### Ejercicio 3.1 — Básico

Escribe las tres funciones públicas de `hal_storage.h`.

### Ejercicio 3.2 — Intermedio

¿Por qué la API usa `uint8_t *` y una longitud en vez de un `struct *`?

### Ejercicio 3.3 — Intermedio

¿Por qué dirección, capacidad y longitud usan `size_t`?

### Ejercicio 3.4 — Avanzado

Explica la función de `extern "C"` en esta cabecera.

### Ejercicio 3.5 — Intermedio

¿Cuándo es válido un puntero nulo en `read()` o `write()`?

### Ejercicio 3.6 — Avanzado

¿Por qué `const uint8_t *source` es correcto para escribir?

### Ejercicio 3.7 — Intermedio

Relaciona cada función HAL con la llamada Arduino utilizada por el backend.

### Ejercicio 3.8 — Práctica

Escribe pseudocódigo de una lectura HAL que valide puntero y rango.

---

## 4. Rangos, overflow y EEPROM

### Ejercicio 4.1 — Avanzado

Explica el fallo potencial de `address + length <= capacity`.

### Ejercicio 4.2 — Intermedio

Deriva las dos condiciones de la comprobación basada en resta.

### Ejercicio 4.3 — Avanzado

Predice el resultado para capacidad 64, dirección 64 y longitud 0.

### Ejercicio 4.4 — Avanzado

Predice el resultado para capacidad 64, dirección 64 y longitud 1.

### Ejercicio 4.5 — Intermedio

¿Por qué debe comprobarse `address > capacity` antes de restar?

### Ejercicio 4.6 — Básico

¿Qué ventaja tiene `EEPROM.update()` frente a una escritura incondicional?

### Ejercicio 4.7 — Avanzado

Explica por qué `EEPROM.update()` no es wear levelling.

### Ejercicio 4.8 — Práctica

Diseña casos de frontera para probar `storage_range_is_valid()`.

---

## 5. Formato explícito de 12 bytes

### Ejercicio 5.1 — Básico

Escribe la tabla completa de offsets, tamaños y campos.

### Ejercicio 5.2 — Intermedio

¿Qué riesgos introduce guardar directamente un `struct`?

### Ejercicio 5.3 — Básico

Convierte el magic `0x4C43414C` a bytes little-endian.

### Ejercicio 5.4 — Básico

Representa la versión 1 en dos bytes little-endian.

### Ejercicio 5.5 — Intermedio

Explica las operaciones para codificar un `uint32_t` byte a byte.

### Ejercicio 5.6 — Intermedio

Explica las operaciones inversas de `read_uint32_le()`.

### Ejercicio 5.7 — Avanzado

¿Por qué los casts deben ocurrir antes de algunos desplazamientos?

### Ejercicio 5.8 — Práctica

Descompón el registro conocido de `45.5F` campo por campo.

---

## 6. Float, aliasing y CRC

### Ejercicio 6.1 — Básico

¿Qué propiedades del `float` exige el codec?

### Ejercicio 6.2 — Intermedio

¿Qué diferencia existe entre `static_assert` y el bloque `#if/#error`?

### Ejercicio 6.3 — Avanzado

Explica por qué convertir `float *` a `uint32_t *` es problemático.

### Ejercicio 6.4 — Intermedio

¿Qué copia `memcpy()` en esta etapa: el valor matemático o sus bytes?

### Ejercicio 6.5 — Básico

Indica polinomio, valor inicial y rango cubierto por el CRC.

### Ejercicio 6.6 — Avanzado

¿Por qué el checksum no se incluye a sí mismo?

### Ejercicio 6.7 — Avanzado

¿Qué garantiza el CRC y qué no garantiza?

### Ejercicio 6.8 — Práctica

Traza una iteración de `crc16_update()` para un bit superior igual a uno.

---

## 7. Validación y codec transaccional

### Ejercicio 7.1 — Básico

Enumera los factores válidos e inválidos por categorías.

### Ejercicio 7.2 — Intermedio

¿Por qué los límites exactos `±0.000001F` se aceptan?

### Ejercicio 7.3 — Intermedio

¿Por qué un factor negativo no debe rechazarse?

### Ejercicio 7.4 — Avanzado

Enumera en orden todas las validaciones de `decode()`.

### Ejercicio 7.5 — Avanzado

Explica cómo `decode()` preserva la salida tras un fallo.

### Ejercicio 7.6 — Intermedio

¿Qué condiciones de `encode()` dejan el buffer intacto?

### Ejercicio 7.7 — Avanzado

¿Por qué debe validarse el factor aunque magic, versión y CRC sean correctos?

### Ejercicio 7.8 — Práctica

Diseña un registro con NaN y CRC correcto para probar la validación de dominio.

---

## 8. Carga, guardado y borrado

### Ejercicio 8.1 — Básico

Enumera la secuencia completa de `calibration_storage_load()`.

### Ejercicio 8.2 — Intermedio

¿Qué operaciones de E/S deben ocurrir en una carga correcta?

### Ejercicio 8.3 — Básico

Enumera la secuencia completa de `calibration_storage_save()`.

### Ejercicio 8.4 — Avanzado

¿Qué fallos detecta la lectura de verificación posterior a `write()`?

### Ejercicio 8.5 — Avanzado

Justifica la comparación exacta del factor verificado.

### Ejercicio 8.6 — Básico

¿Qué bytes modifica `clear()` y cuáles conserva?

### Ejercicio 8.7 — Intermedio

¿Por qué borrar EEPROM no cambia inmediatamente el factor activo?

### Ejercicio 8.8 — Práctica

Predice llamadas y resultado de `save()` si la escritura falla.

---

## 9. Fake y sustitución por enlazado

### Ejercicio 9.1 — Básico

¿Qué cuatro archivos principales forman el ejecutable de la nueva suite?

### Ejercicio 9.2 — Intermedio

¿Por qué `hal_storage_arduino.cpp` debe quedar fuera del test?

### Ejercicio 9.3 — Avanzado

Describe cómo el enlazador resuelve `hal_storage_read()` en producción y test.

### Ejercicio 9.4 — Intermedio

¿Qué estado restablece `fake_hal_storage_reset()`?

### Ejercicio 9.5 — Intermedio

Distingue el papel de stub del papel de spy.

### Ejercicio 9.6 — Avanzado

¿Qué diferencia hay entre fallar una escritura y descartarla declarando éxito?

### Ejercicio 9.7 — Avanzado

¿Para qué sirve un override de lectura en una llamada concreta?

### Ejercicio 9.8 — Práctica

Diseña el Arrange-Act-Assert de una escritura perdida.

---

## 10. Cobertura de pruebas

### Ejercicio 10.1 — Básico

¿Cómo se reparten los 40 tests entre codec y política?

### Ejercicio 10.2 — Avanzado

¿Por qué un round trip aislado puede ocultar un error común?

### Ejercicio 10.3 — Intermedio

¿Qué fija el vector conocido de `45.5F`?

### Ejercicio 10.4 — Avanzado

Da cuatro ejemplos de aserciones sobre algo que no debe ocurrir.

### Ejercicio 10.5 — Intermedio

¿Por qué se usan valores centinela en las salidas?

### Ejercicio 10.6 — Avanzado

¿Cómo se prueba que `clear()` no reescribe los otros ocho bytes?

### Ejercicio 10.7 — Intermedio

¿Qué suites forman los 128 tests totales?

### Ejercicio 10.8 — Práctica

Propón un test adicional útil sin cambiar el alcance de `v0.11`.

---

## 11. Memoria y validación física

### Ejercicio 11.1 — Básico

Indica el uso de SRAM y flash documentado para `v0.11`.

### Ejercicio 11.2 — Práctica

Calcula los porcentajes y cantidades restantes de SRAM y flash.

### Ejercicio 11.3 — Avanzado

¿Por qué los arrays estáticos del fake no cuentan en la SRAM del Nano?

### Ejercicio 11.4 — Intermedio

¿Dónde vive normalmente el buffer local de 12 bytes durante una llamada?

### Ejercicio 11.5 — Avanzado

¿Por qué la SRAM restante del enlazador no puede asignarse toda sin más?

### Ejercicio 11.6 — Intermedio

Enumera cinco comprobaciones físicas realizadas.

### Ejercicio 11.7 — Avanzado

¿Qué demuestra cargar un registro escrito por la versión anterior?

### Ejercicio 11.8 — Avanzado

Compara la evidencia aportada por tests nativos, build AVR y prueba física.

---

## 12. Límites y diagnóstico

### Ejercicio 12.1 — Básico

Enumera cuatro no objetivos de esta etapa.

### Ejercicio 12.2 — Avanzado

¿Qué puede ocurrir si se corta la alimentación durante los 12 bytes?

### Ejercicio 12.3 — Intermedio

¿Por qué un CRC no proporciona recuperación atómica?

### Ejercicio 12.4 — Avanzado

Ordena un diagnóstico de carga fallida por capas.

### Ejercicio 12.5 — Avanzado

Ordena un diagnóstico de guardado fallido por capas.

### Ejercicio 12.6 — Intermedio

Corrige la afirmación: “En `v0.11` ya no se usa Arduino para la EEPROM”.

### Ejercicio 12.7 — Avanzado

Explica por qué escribir doce ceros al borrar sería correcto pero peor.

### Ejercicio 12.8 — Práctica

Propón un esquema futuro tolerante a cortes sin implementarlo.

---

## 13. Síntesis y transferencia

### Ejercicio 13.1 — Intermedio

Resume la transformación arquitectónica en una sola frase precisa.

### Ejercicio 13.2 — Avanzado

Explica por qué la HAL está en la frontera correcta usando sustitución.

### Ejercicio 13.3 — Intermedio

¿Qué archivos no deberían cambiar al añadir `hal_storage_avr.c`?

### Ejercicio 13.4 — Avanzado

Relaciona este hito con la separación del driver HX711 y su plataforma.

### Ejercicio 13.5 — Avanzado

¿Qué diferencia hay entre formato estable y backend estable?

### Ejercicio 13.6 — Práctica

Diseña una tabla de responsabilidades para otro periférico persistente.

### Ejercicio 13.7 — Avanzado

Defiende o rechaza: “Más capas siempre producen mejor firmware”.

### Ejercicio 13.8 — Práctica

Escribe una checklist mínima para considerar terminada esta lección.
