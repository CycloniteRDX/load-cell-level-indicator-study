# Ejercicios — Lección 13

## Cómo utilizar este archivo

Responde antes de consultar `solutions.md`. En las secuencias de registros,
indica orden, condición previa y alcance de la región crítica. En diagnóstico,
separa siempre lógica superior, build AVR y hardware físico.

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

Enumera los seis commits en orden y resume el papel de cada uno.

### Ejercicio 1.3 — Intermedio

¿Qué único mecanismo productivo cambia realmente entre `v0.11` y `v0.12`?

### Ejercicio 1.4 — Intermedio

Enumera al menos seis propiedades persistentes que permanecen iguales.

### Ejercicio 1.5 — Avanzado

¿Por qué la ausencia de cambios en `calibration_storage.cpp` es evidencia
arquitectónica y no falta de trabajo?

### Ejercicio 1.6 — Básico

¿Qué pequeño defecto textual contiene el asunto de `007412f`?

### Ejercicio 1.7 — Intermedio

¿Qué dependencia se elimina de la ruta activa y qué dependencias de Arduino
permanecen?

### Ejercicio 1.8 — Básico

Indica el tag principal de la siguiente etapa y su objetivo general.

---

## 2. Memorias y registros EEPROM

### Ejercicio 2.1 — Básico

Diferencia Flash, SRAM y EEPROM por volatilidad y uso en el proyecto.

### Ejercicio 2.2 — Básico

¿Cuántos bytes de EEPROM tiene el ATmega328P y cuáles son sus direcciones
extremas?

### Ejercicio 2.3 — Intermedio

Asigna una función a `EEAR`, `EEDR`, `EECR` y `SPMCSR`.

### Ejercicio 2.4 — Básico

¿Qué significa `_BV(EEPE)`?

### Ejercicio 2.5 — Intermedio

¿Qué diferencia hay entre `EERE`, `EEPE` y `EEMPE`?

### Ejercicio 2.6 — Avanzado

Explica por qué la EEPROM no se usa como un array ordinario de SRAM.

### Ejercicio 2.7 — Intermedio

¿Qué resistencia al desgaste especifica el datasheet y qué conclusión práctica
permite para este proyecto?

### Ejercicio 2.8 — Práctica

Dibuja un mapa mínimo del flujo CPU–registros–EEPROM para una lectura.

---

## 3. Capacidad, rangos y punteros

### Ejercicio 3.1 — Básico

¿Por qué la capacidad se calcula como `(size_t)E2END + 1U`?

### Ejercicio 3.2 — Intermedio

Explica el riesgo de validar con `address + length <= capacity`.

### Ejercicio 3.3 — Intermedio

Deriva las dos condiciones de la validación basada en resta.

### Ejercicio 3.4 — Práctica

Para capacidad 1024, clasifica: `(1012,12)`, `(1013,12)`, `(1024,0)` y
`(1024,1)`.

### Ejercicio 3.5 — Avanzado

¿Por qué se comprueba `address > capacity` antes de calcular la resta?

### Ejercicio 3.6 — Intermedio

¿Cuándo acepta `hal_storage_read()` un destino `NULL`?

### Ejercicio 3.7 — Intermedio

¿Por qué `source` es `const uint8_t *` en la escritura?

### Ejercicio 3.8 — Práctica

Propón ocho casos de frontera para `storage_range_is_valid()`.

---

## 4. Lectura directa

### Ejercicio 4.1 — Básico

Escribe en orden la secuencia de lectura de un byte EEPROM.

### Ejercicio 4.2 — Intermedio

¿Por qué debe comprobarse `EEPE` antes de leer?

### Ejercicio 4.3 — Básico

¿Qué efecto tiene escribir uno en `EERE`?

### Ejercicio 4.4 — Intermedio

¿Por qué se convierte `address` a `uint16_t` al asignarlo a `EEAR`?

### Ejercicio 4.5 — Avanzado

Justifica la región crítica que agrupa `EEAR`, `EERE` y `EEDR`.

### Ejercicio 4.6 — Avanzado

¿Por qué la espera de `EEPE` se realiza antes de entrar en la región crítica?

### Ejercicio 4.7 — Intermedio

¿Cuántos ciclos detiene la CPU una lectura según el datasheet, y por qué no es
lo mismo que la programación de una celda?

### Ejercicio 4.8 — Práctica

Escribe pseudocódigo completo de `hal_storage_read()` con sus validaciones.

---

## 5. Escritura y modos de programación

### Ejercicio 5.1 — Básico

Enumera los diez pasos de una escritura física usados por el backend.

### Ejercicio 5.2 — Intermedio

¿Por qué se espera a que `SPMEN` sea cero?

### Ejercicio 5.3 — Básico

¿Qué operación selecciona `EEPM1:0 = 00`?

### Ejercicio 5.4 — Intermedio

Explica la expresión que limpia `EEPM1` y `EEPM0` sin alterar los demás bits.

### Ejercicio 5.5 — Avanzado

¿Qué ocurre si se activa `EEPE` cuando `EEMPE` ya volvió a cero?

### Ejercicio 5.6 — Avanzado

¿Por qué no basta con dos expresiones C separadas para garantizar la ventana
temporal en este diseño?

### Ejercicio 5.7 — Intermedio

¿Cuál es el tiempo típico de erase-and-write indicado por el datasheet?

### Ejercicio 5.8 — Práctica

Marca qué pasos deben estar dentro y fuera de la región crítica.

---

## 6. Ensamblador inline

### Ejercicio 6.1 — Básico

Divide el bloque extended asm en plantilla, salidas, entradas y clobbers.

### Ejercicio 6.2 — Intermedio

¿Por qué el campo de operandos de salida está vacío?

### Ejercicio 6.3 — Intermedio

¿Qué ventaja ofrecen los operandos nombrados frente a `%0`, `%1` y `%2`?

### Ejercicio 6.4 — Avanzado

¿Qué solicita la restricción `"I"` y por qué es apropiada aquí?

### Ejercicio 6.5 — Intermedio

¿Qué devuelve conceptualmente `_SFR_IO_ADDR(EECR)`?

### Ejercicio 6.6 — Avanzado

¿Por qué `sbi` puede acceder a `EECR` pero no a cualquier registro AVR?

### Ejercicio 6.7 — Avanzado

Diferencia el efecto de `__volatile__` y el clobber `"memory"`.

### Ejercicio 6.8 — Práctica

Anota línea por línea `storage_start_write()` sin cambiar instrucciones ni
restricciones.

---

## 7. Interrupciones, sincronía y concurrencia

### Ejercicio 7.1 — Intermedio

¿Qué estado devuelve `hal_critical_enter()` y por qué debe devolverse intacto?

### Ejercicio 7.2 — Avanzado

Explica por qué `hal_critical_exit()` no debe ejecutar siempre `sei()`.

### Ejercicio 7.3 — Intermedio

¿Durante qué parte exacta de la escritura están deshabilitadas las
interrupciones?

### Ejercicio 7.4 — Avanzado

¿Cómo puede ser síncrona la escritura si Timer1 continúa ejecutándose?

### Ejercicio 7.5 — Intermedio

¿Qué inconveniente tiene la espera ocupada aunque permita ISR?

### Ejercicio 7.6 — Avanzado

¿Qué podría ocurrir si una ISR modificase `EEAR` durante una operación?

### Ejercicio 7.7 — Avanzado

¿Qué comportamiento tendría el código si `EEPE` no volviese nunca a cero?

### Ejercicio 7.8 — Práctica

Representa una línea temporal con aplicación, región crítica, hardware EEPROM
y una interrupción Timer1.

---

## 8. `update`, desgaste y cortes de alimentación

### Ejercicio 8.1 — Básico

Describe la decisión que toma `storage_update_byte()`.

### Ejercicio 8.2 — Intermedio

¿Por qué devolver éxito cuando el byte ya era igual es correcto?

### Ejercicio 8.3 — Avanzado

Explica por qué la lectura previa reduce desgaste pero añade tiempo.

### Ejercicio 8.4 — Avanzado

¿Por qué esta estrategia no constituye wear levelling?

### Ejercicio 8.5 — Intermedio

¿Es atómica una llamada que escribe los 12 bytes del registro? Justifica.

### Ejercicio 8.6 — Avanzado

¿Qué defensas detectan un registro parcial y qué garantía sigue faltando?

### Ejercicio 8.7 — Intermedio

¿Qué papel puede tener brown-out detection en la integridad EEPROM?

### Ejercicio 8.8 — Práctica

Propón un diseño futuro con dos slots que tolere mejor un corte, sin
implementarlo.

---

## 9. Build, backends y C/C++

### Ejercicio 9.1 — Intermedio

¿Por qué `9f033ec` excluye temporalmente `hal_storage_avr.c`?

### Ejercicio 9.2 — Básico

¿Qué exclusión queda finalmente en el entorno Nano?

### Ejercicio 9.3 — Avanzado

¿Qué error de enlazado aparecería conceptualmente si se incluyesen ambos
backends?

### Ejercicio 9.4 — Intermedio

¿Por qué se conserva `hal_storage_arduino.cpp` en el repositorio?

### Ejercicio 9.5 — Avanzado

Explica cómo `extern "C"` permite enlazar `calibration_storage.cpp` con
`hal_storage_avr.c`.

### Ejercicio 9.6 — Intermedio

¿Por qué el archivo `.c` no escribe `extern "C"` en sus definiciones?

### Ejercicio 9.7 — Avanzado

¿Por qué cambiar `build_src_filter` es parte de la arquitectura y no solo una
preferencia del IDE?

### Ejercicio 9.8 — Práctica

Escribe los filtros intermedio y final de esta etapa.

---

## 10. Tests y validación

### Ejercicio 10.1 — Básico

Enumera las seis suites y sus cantidades de tests.

### Ejercicio 10.2 — Intermedio

¿Qué implementación satisface `hal_storage` en la suite nativa de calibración?

### Ejercicio 10.3 — Avanzado

¿Qué prueban los 128 tests respecto al cambio de backend?

### Ejercicio 10.4 — Avanzado

¿Qué no pueden probar sobre `sbi`, `EEPE` y la EEPROM física?

### Ejercicio 10.5 — Intermedio

¿Qué aporta compilar con AVR-GCC que no aporta el compilador nativo?

### Ejercicio 10.6 — Intermedio

Enumera ocho comprobaciones físicas registradas.

### Ejercicio 10.7 — Avanzado

¿Qué demuestra específicamente cargar una calibración escrita por el backend
Arduino?

### Ejercicio 10.8 — Práctica

Construye una matriz que relacione tests, build y hardware con sus límites.

---

## 11. Memoria y documentación histórica

### Ejercicio 11.1 — Básico

Indica SRAM y Flash de `v0.11` y `v0.12`.

### Ejercicio 11.2 — Práctica

Calcula la diferencia absoluta y porcentual de Flash entre ambos hitos.

### Ejercicio 11.3 — Intermedio

¿Por qué sustituir una librería no garantiza reducir el binario?

### Ejercicio 11.4 — Avanzado

¿Qué contradicción existe entre “backend directo” y el mantenimiento de 748
bytes de SRAM?

### Ejercicio 11.5 — Básico

¿Qué marcadores sin completar quedaron en el documento del tag?

### Ejercicio 11.6 — Intermedio

¿Qué commit posterior completó esos valores y cuáles escribió?

### Ejercicio 11.7 — Avanzado

¿Por qué la lección debe mencionar el defecto documental sin alterar el tag?

### Ejercicio 11.8 — Práctica

Calcula cuánta SRAM y Flash quedan libres en el Nano para `v0.12`.

---

## 12. Límites, diagnóstico y alternativas

### Ejercicio 12.1 — Básico

Enumera seis no objetivos de `v0.12`.

### Ejercicio 12.2 — Avanzado

Ordena un diagnóstico si la escritura nunca comienza.

### Ejercicio 12.3 — Avanzado

Ordena un diagnóstico si tras reiniciar se selecciona el factor por defecto.

### Ejercicio 12.4 — Intermedio

¿Qué alternativa de AVR libc podría haber evitado el acceso manual?

### Ejercicio 12.5 — Avanzado

¿Qué nuevas responsabilidades exigiría una HAL EEPROM asíncrona?

### Ejercicio 12.6 — Intermedio

¿Cuándo sería preferible una escritura incondicional a `update`?

### Ejercicio 12.7 — Avanzado

Corrige: “Como cada celda se programa atómicamente, el registro completo es
atómico”.

### Ejercicio 12.8 — Práctica

Diseña una checklist para investigar un supuesto bloqueo de Timer1 durante un
guardado.

---

## 13. Síntesis y transferencia

### Ejercicio 13.1 — Intermedio

Resume la transformación de `v0.11` a `v0.12` en una frase precisa.

### Ejercicio 13.2 — Avanzado

Relaciona esta etapa con la sustitución anterior de GPIO y tiempo.

### Ejercicio 13.3 — Intermedio

Recorre una calibración desde `app` hasta los registros y de vuelta.

### Ejercicio 13.4 — Avanzado

Explica por qué el vocabulario cambia en cada capa del recorrido.

### Ejercicio 13.5 — Intermedio

¿Qué cuatro backends AVR directos están activos al terminar esta etapa?

### Ejercicio 13.6 — Avanzado

¿Por qué `v0.12` todavía no puede llamarse firmware bare-metal completo?

### Ejercicio 13.7 — Intermedio

¿Qué patrón reutilizará la abstracción de consola de la siguiente lección?

### Ejercicio 13.8 — Práctica

Escribe una checklist mínima para considerar terminada esta lección de estudio.
