# Ejercicios — Lección 04

## Cómo utilizar este archivo

Intenta responder antes de consultar `solutions.md`. En los ejercicios de
recorrido, escribe cada estado, llamada y dato intermedio. Las marcas son:

- **Básico**: vocabulario y lectura directa.
- **Intermedio**: relacionar varios conceptos o módulos.
- **Avanzado**: justificar diseño, diagnosticar o proponer cambios.
- **Hardware**: requiere o se beneficia del Nano y el montaje.

---

## 1. Historia y propósito

### Ejercicio 1.1 — Básico

Indica el tag inicial y el tag final de la lección.

### Ejercicio 1.2 — Básico

¿Cuál es el primer commit de la etapa y qué capacidad introduce?

### Ejercicio 1.3 — Intermedio

Ordena estos cambios:

```text
señalización LED
almacenamiento EEPROM
factor en runtime
pulsador de calibración
flujo por Serial
```

### Ejercicio 1.4 — Básico

Explica el significado de `persistent-calibration`.

### Ejercicio 1.5 — Intermedio

¿Qué cambia de forma visible entre `v0.2` y `v0.3`?

### Ejercicio 1.6 — Avanzado

¿Por qué el commit documental `7efcc39` pertenece al hito aunque no cambie el
binario?

### Ejercicio 1.7 — Intermedio

¿Qué error ortográfico corrige `51f6f4b` y por qué el código podía compilar
antes?

### Ejercicio 1.8 — Avanzado

Explica por qué la secuencia de commits importa pedagógicamente aunque solo
quisiéramos usar el resultado final.

---

## 2. Medida, tara y calibración

### Ejercicio 2.1 — Básico

Define lectura bruta, offset y cuentas netas.

### Ejercicio 2.2 — Básico

Escribe la fórmula de masa a partir de lectura bruta, offset y factor.

### Ejercicio 2.3 — Intermedio

Una masa de `1500 g` produce `68384` cuentas netas. Calcula el factor.

### Ejercicio 2.4 — Intermedio

Con un factor de `45.589332 cuentas/g`, ¿qué masa representan `22794.666`
cuentas netas?

### Ejercicio 2.5 — Básico

¿Qué cambia la tara y qué cambia la calibración?

### Ejercicio 2.6 — Intermedio

Explica por qué `scale_read_net_counts()` usa `get_value()` y no `get_units()`.

### Ejercicio 2.7 — Intermedio

¿Por qué puede ser válido un factor negativo?

### Ejercicio 2.8 — Avanzado

¿Qué ocurriría si se calculase el factor usando cuentas brutas sin restar el
offset?

---

## 3. Factor en tiempo de ejecución

### Ejercicio 3.1 — Básico

¿Por qué `CALIBRATION_FACTOR` pasa a llamarse
`DEFAULT_CALIBRATION_FACTOR`?

### Ejercicio 3.2 — Básico

¿Qué módulo posee `current_calibration_factor`?

### Ejercicio 3.3 — Intermedio

¿Por qué no se expone esa variable mediante `extern`?

### Ejercicio 3.4 — Intermedio

Enumera los tres tipos de valor rechazados por
`scale_set_calibration_factor()`.

### Ejercicio 3.5 — Básico

¿Qué hacen `isnan()`, `isinf()` y `fabsf()`?

### Ejercicio 3.6 — Intermedio

¿Por qué se actualizan tanto el objeto `hx711` como la variable privada?

### Ejercicio 3.7 — Avanzado

Imagina que `hx711.set_scale()` pudiera fallar y devolver `bool`. ¿Qué orden de
actualización utilizarías para evitar estados incoherentes?

### Ejercicio 3.8 — Avanzado

Justifica por qué el factor mutable debía introducirse antes que el módulo
EEPROM.

---

## 4. Flash, SRAM y EEPROM

### Ejercicio 4.1 — Básico

Indica qué memorias pierden su contenido al apagar.

### Ejercicio 4.2 — Básico

¿Cuánta flash, SRAM y EEPROM tiene el ATmega328P?

### Ejercicio 4.3 — Intermedio

Clasifica cada elemento:

```text
instrucciones
factor activo
factor guardado
pila
literales F()
offset del objeto HX711
```

### Ejercicio 4.4 — Intermedio

¿Por qué una escritura cada `500 ms` agotaría rápidamente una posición EEPROM?

### Ejercicio 4.5 — Básico

¿Qué significa no volátil?

### Ejercicio 4.6 — Intermedio

¿Por qué cargar firmware nuevo y borrar EEPROM no son necesariamente la misma
operación?

### Ejercicio 4.7 — Avanzado

¿Por qué conocer solo la SRAM estática no basta para demostrar que nunca habrá
desbordamiento de memoria?

### Ejercicio 4.8 — Hardware

Compila `v0.3` y anota el uso de flash y SRAM. Compáralo con los valores
históricos de la lección.

---

## 5. Registro persistente

### Ejercicio 5.1 — Básico

Enumera los cuatro campos de `calibration_record_t`.

### Ejercicio 5.2 — Intermedio

Explica qué error detecta cada campo de control: `magic`, `version` y
`checksum`.

### Ejercicio 5.3 — Básico

¿Cuántos bytes ocupa conceptualmente la suma de sus campos?

### Ejercicio 5.4 — Avanzado

¿Por qué no deberíamos asumir que `sizeof(calibration_record_t)` siempre será
12 en cualquier plataforma?

### Ejercicio 5.5 — Intermedio

Si el registro empieza en 0 y ocupa 12 bytes, indica las posiciones utilizadas
y la primera dirección libre.

### Ejercicio 5.6 — Intermedio

¿Por qué `final_address <= EEPROM.length()` usa `<=` y no `<`?

### Ejercicio 5.7 — Intermedio

Explica la diferencia entre la versión del formato EEPROM y el tag Git.

### Ejercicio 5.8 — Avanzado

Propón un campo adicional útil para una futura estrategia con dos slots y
justifica su función.

---

## 6. CRC y representación binaria

### Ejercicio 6.1 — Básico

¿Qué anchura, polinomio y valor inicial usa el CRC?

### Ejercicio 6.2 — Intermedio

¿En qué orden se incorporan los bytes de `0x12345678`?

### Ejercicio 6.3 — Básico

¿Qué campos están protegidos por el checksum?

### Ejercicio 6.4 — Intermedio

¿Por qué no se incluye el propio checksum en su cálculo?

### Ejercicio 6.5 — Intermedio

Explica por qué convertir un `float` con un cast a `uint32_t` no conserva sus
bits.

### Ejercicio 6.6 — Avanzado

¿Qué problema del lenguaje evita `memcpy()` frente a desreferenciar un
`uint32_t *` que apunta a un `float`?

### Ejercicio 6.7 — Intermedio

¿Qué garantiza exactamente el `static_assert` de esta versión?

### Ejercicio 6.8 — Avanzado

Nombra cuatro propiedades que ese `static_assert` no garantiza.

---

## 7. API de almacenamiento

### Ejercicio 7.1 — Básico

¿Qué devuelve `calibration_storage_load()` y cómo entrega el factor?

### Ejercicio 7.2 — Intermedio

¿Por qué `app` inicializa la variable con el factor predeterminado antes de
llamar a `load()`?

### Ejercicio 7.3 — Intermedio

Ordena las operaciones de `save()` desde la validación hasta el retorno.

### Ejercicio 7.4 — Básico

¿Qué diferencia conceptual existe entre `EEPROM.get()` y `EEPROM.put()`?

### Ejercicio 7.5 — Intermedio

¿Qué optimización de desgaste realiza `put()` en Arduino AVR?

### Ejercicio 7.6 — Intermedio

¿Por qué se lee el registro después de escribirlo?

### Ejercicio 7.7 — Básico

¿Qué bytes modifica `clear()` y qué dato activo no modifica?

### Ejercicio 7.8 — Avanzado

Describe el fallo posible si se corta alimentación durante `put()`.

---

## 8. Máquina de estados de calibración

### Ejercicio 8.1 — Básico

Enumera los tres estados.

### Ejercicio 8.2 — Básico

¿Qué significa `CALIBRATION_IDLE`?

### Ejercicio 8.3 — Intermedio

Construye una tabla que indique el efecto del comando `c` en cada estado.

### Ejercicio 8.4 — Intermedio

¿Por qué esperar la acción del usuario no requiere un `while` bloqueante?

### Ejercicio 8.5 — Intermedio

En `WAITING_FOR_MASS`, una lectura falla. ¿A qué estado pasa y por qué?

### Ejercicio 8.6 — Avanzado

Identifica estado, evento, guarda y acción para una calibración correcta desde
`WAITING_FOR_MASS`.

### Ejercicio 8.7 — Intermedio

¿Qué hace la rama `default` del `switch` de confirmación?

### Ejercicio 8.8 — Avanzado

¿Qué ventaja aporta que Serial y el botón llamen a la misma función de
confirmación?

---

## 9. Flujo de calibración y rollback

### Ejercicio 9.1 — Básico

¿Qué debe hacer físicamente el usuario antes de confirmar el cero?

### Ejercicio 9.2 — Intermedio

¿Por qué se invalida `measurement_available` al iniciar o terminar una
calibración?

### Ejercicio 9.3 — Básico

¿Cuántas muestras se usan para calcular el factor y cuál es la masa configurada?

### Ejercicio 9.4 — Intermedio

¿Qué protege `MINIMUM_CALIBRATION_SIGNAL_COUNTS` y qué no puede comprobar?

### Ejercicio 9.5 — Intermedio

Escribe el orden entre guardar el factor anterior, aplicar el nuevo y
persistirlo.

### Ejercicio 9.6 — Avanzado

¿Por qué se restaura el factor anterior si falla EEPROM?

### Ejercicio 9.7 — Intermedio

Después de cancelar tras haber confirmado el cero, ¿se restaura el offset
anterior? Justifica desde el código.

### Ejercicio 9.8 — Avanzado

Clasifica cada error como recuperable en `WAITING_FOR_MASS` o como cancelación
del flujo: timeout, señal pequeña, factor inválido, fallo de guardado.

---

## 10. Botones y comandos

### Ejercicio 10.1 — Básico

¿Qué pin se usa para calibración y cuánto debe mantenerse pulsado para iniciar?

### Ejercicio 10.2 — Intermedio

¿Qué dos campos nuevos permiten detectar una pulsación larga una sola vez?

### Ejercicio 10.3 — Básico

¿Qué valor lógico representa un pulsador presionado con `INPUT_PULLUP`?

### Ejercicio 10.4 — Intermedio

¿Por qué la resta sin signo de tiempos funciona aunque `millis()` desborde?

### Ejercicio 10.5 — Intermedio

¿Qué función tiene D4 durante operación normal y durante calibración?

### Ejercicio 10.6 — Básico

Enumera los cinco comandos serie.

### Ejercicio 10.7 — Intermedio

¿Por qué se descarta el resto del buffer serie después del primer carácter?

### Ejercicio 10.8 — Avanzado

¿Qué limitación introduce `clear_serial_input()` si se envían varios comandos
en el mismo paquete?

---

## 11. Indicadores y tiempo no bloqueante

### Ejercicio 11.1 — Básico

¿Qué tres módulos participan desde el significado de nivel u operación hasta el
pin físico?

### Ejercicio 11.2 — Intermedio

¿Por qué `indicator_leds` no debe conocer `CALIBRATION_WAITING_FOR_MASS`?

### Ejercicio 11.3 — Básico

Relaciona cada modo con su patrón LED.

### Ejercicio 11.4 — Intermedio

Define modo persistente y modo temporal.

### Ejercicio 11.5 — Intermedio

¿Para qué sirve `return_mode`?

### Ejercicio 11.6 — Intermedio

¿Cuándo aumenta `completed_flashes` y por qué ese instante representa un
destello completo?

### Ejercicio 11.7 — Avanzado

Explica por qué el patrón puede ser no bloqueante aunque `app_update()` pause la
medición mientras está activo.

### Ejercicio 11.8 — Avanzado

¿Qué fallo aparecería si `operation_indicator_update()` dejase de llamarse en
cada iteración?

---

## 12. `F()`, validación y límites

### Ejercicio 12.1 — Básico

¿Qué problema resolvió la macro `F()` en esta etapa?

### Ejercicio 12.2 — Intermedio

Indica los valores de memoria antes y después de la conversión histórica.

### Ejercicio 12.3 — Intermedio

¿Por qué un 129.1 % de SRAM estática invalida el firmware aunque sobre flash?

### Ejercicio 12.4 — Avanzado

Explica qué relación tiene `F()` con la arquitectura Harvard del AVR.

### Ejercicio 12.5 — Básico

Nombra cuatro limitaciones de `v0.3`.

### Ejercicio 12.6 — Avanzado

Diseña a alto nivel una estrategia de dos slots resistente a un corte durante
la escritura.

### Ejercicio 12.7 — Hardware

Completa una calibración, reinicia el Nano y comprueba que se recupera el mismo
factor.

### Ejercicio 12.8 — Hardware

Fuerza señal insuficiente, cancela con D4 y comprueba que el sistema vuelve a
medir con el factor anterior.

---

## 13. Lectura de código y diagnóstico

### Ejercicio 13.1 — Intermedio

Sigue una calibración correcta desde `loop()` hasta `EEPROM.put()`, enumerando
las funciones atravesadas.

### Ejercicio 13.2 — Intermedio

Sigue el arranque desde `setup()` hasta la selección del factor activo.

### Ejercicio 13.3 — Avanzado

El dispositivo siempre imprime «No valid stored calibration found». Propón una
secuencia ordenada de diagnóstico.

### Ejercicio 13.4 — Avanzado

El LED HIGH parpadea tres veces y luego todos quedan apagados en vez de volver a
MEDIUM. ¿Qué variable o argumento revisarías?

### Ejercicio 13.5 — Avanzado

Una pulsación larga inicia repetidamente la calibración sin soltar el botón.
¿Qué campo o transición sospechas?

### Ejercicio 13.6 — Intermedio

¿Por qué la comparación directa de `float` en la verificación de EEPROM es
adecuada, aunque normalmente se desaconseje comparar resultados calculados con
`==`?

### Ejercicio 13.7 — Avanzado

¿Qué parte del formato cambiarías para hacerlo portable entre AVR y STM32?

### Ejercicio 13.8 — Avanzado

Explica por qué `v0.3` es una mejora de producto y también una fuente de nueva
complejidad.
