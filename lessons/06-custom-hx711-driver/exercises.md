# Ejercicios — Lección 06

## Cómo utilizar este archivo

Intenta responder antes de consultar `solutions.md`. Para los recorridos del
protocolo, dibuja siempre:

```text
estado inicial
→ niveles de DOUT y PD_SCK
→ bits o pulsos
→ estado del driver
→ código de retorno
→ dato publicado
```

Las marcas son:

- **Básico**: vocabulario y lectura directa.
- **Intermedio**: relacionar varias operaciones o capas.
- **Avanzado**: justificar diseño, calcular o diagnosticar.
- **Hardware**: requiere o se beneficia del montaje o instrumentación.

---

## 1. Historia y alcance

### Ejercicio 1.1 — Básico

Indica el tag inicial y el tag final.

### Ejercicio 1.2 — Básico

Enumera los diez commits de la etapa en orden.

### Ejercicio 1.3 — Intermedio

¿Por qué el primer commit solo contiene documentación?

### Ejercicio 1.4 — Intermedio

¿Qué dependencia se sustituye y qué framework permanece?

### Ejercicio 1.5 — Avanzado

Explica por qué no se eliminó Arduino a la vez que Bogde.

### Ejercicio 1.6 — Básico

¿Qué módulo conserva su interfaz pública durante la integración?

### Ejercicio 1.7 — Intermedio

¿Por qué `app.cpp` no se modifica en esta etapa?

### Ejercicio 1.8 — Avanzado

¿Qué ventaja ofrece estudiar los commits por separado frente a leer solo el
tag final?

---

## 2. Capas y responsabilidades

### Ejercicio 2.1 — Básico

Ordena: aplicación, adaptador Arduino, HX711 físico, `scale` y driver.

### Ejercicio 2.2 — Básico

Clasifica «extensión de signo» y «conversión a gramos».

### Ejercicio 2.3 — Intermedio

¿Dónde debe almacenarse el offset de tara y por qué?

### Ejercicio 2.4 — Intermedio

¿Debe el driver leer EEPROM? Justifica.

### Ejercicio 2.5 — Avanzado

Aplica el criterio de sustitución por un NAU7802 a tres responsabilidades.

### Ejercicio 2.6 — Básico

¿`hx711_platform.h` es ya la HAL completa del proyecto?

### Ejercicio 2.7 — Intermedio

Distingue driver, biblioteca y adaptador.

### Ejercicio 2.8 — Avanzado

Propón una consecuencia negativa de meter promedios y gramos en el driver.

---

## 3. Interfaz C y enlace C++

### Ejercicio 3.1 — Básico

¿Qué extensión se compila como C y cuáles como C++?

### Ejercicio 3.2 — Básico

¿Qué macro permite detectar un compilador C++?

### Ejercicio 3.3 — Intermedio

Explica qué problema resuelve `extern "C"`.

### Ejercicio 3.4 — Avanzado

¿Por qué no basta con poner `extern "C"` solo en `scale.cpp`?

### Ejercicio 3.5 — Intermedio

¿Convierte `extern "C"` el cuerpo de una función C++ en C?

### Ejercicio 3.6 — Básico

¿Por qué la cabecera incluye `stdbool.h` y `stdint.h`?

### Ejercicio 3.7 — Intermedio

¿Por qué la API pública está en `include/` y la de plataforma en `src/`?

### Ejercicio 3.8 — Avanzado

Predice el tipo de error de build si el símbolo C y el esperado por C++ no
tienen el mismo linkage.

---

## 4. Estructura, punteros y estados

### Ejercicio 4.1 — Básico

Enumera los cuatro campos de `hx711_t`.

### Ejercicio 4.2 — Básico

¿Qué significa `&hx711_device`?

### Ejercicio 4.3 — Intermedio

Explica `device->gain` usando `*` y `.`.

### Ejercicio 4.4 — Intermedio

Distingue el puntero `device` del puntero `raw_value`.

### Ejercicio 4.5 — Básico

¿Qué promete `const hx711_t *device`?

### Ejercicio 4.6 — Intermedio

¿Por qué se valida `NULL` antes de usar `->` o `*`?

### Ejercicio 4.7 — Avanzado

¿Permite el diseño usar dos HX711? ¿Qué parte de la aplicación actual lo
limita?

### Ejercicio 4.8 — Avanzado

¿Por qué no puede calcularse siempre `sizeof(hx711_t)` sumando tamaños
nominales de campos?

---

## 5. Inicialización y disponibilidad

### Ejercicio 5.1 — Básico

Escribe en orden los pasos de `hx711_init()`.

### Ejercicio 5.2 — Intermedio

¿Por qué se escribe `initialized = false` antes de configurar pines?

### Ejercicio 5.3 — Básico

¿Qué dirección tienen `DOUT` y `PD_SCK` respecto al microcontrolador?

### Ejercicio 5.4 — Básico

¿Qué nivel de DOUT significa que hay dato?

### Ejercicio 5.5 — Intermedio

Explica la negación en `return !read_pin(...)`.

### Ejercicio 5.6 — Intermedio

¿Qué devuelve `hx711_is_ready(NULL)` y qué información se pierde?

### Ejercicio 5.7 — Avanzado

¿Demuestra `initialized = true` que existe físicamente un HX711 conectado?

### Ejercicio 5.8 — Hardware

Diseña una observación simple de DOUT durante arranque normal.

---

## 6. Timeout y tiempo

### Ejercicio 6.1 — Básico

Distingue `is_ready()` y `wait_ready()`.

### Ejercicio 6.2 — Intermedio

¿Por qué `wait_ready()` sigue siendo bloqueante?

### Ejercicio 6.3 — Básico

¿Qué código retorna al vencer?

### Ejercicio 6.4 — Intermedio

¿Qué ocurre con `timeout_ms = 0` si el HX711 no está listo?

### Ejercicio 6.5 — Avanzado

Calcula el transcurrido para inicio `0xFFFFFFFA` y ahora `0x00000004`.

### Ejercicio 6.6 — Intermedio

¿Por qué se compara con `>=` y no solo `==`?

### Ejercicio 6.7 — Avanzado

¿Puede `wait_ready()` agotar CPU aunque tenga timeout?

### Ejercicio 6.8 — Hardware

Propón una prueba segura de desconexión y recuperación.

---

## 7. Lectura y operaciones binarias

### Ejercicio 7.1 — Básico

¿Cuántos bits de datos se leen antes de los pulsos de selección?

### Ejercicio 7.2 — Básico

¿En qué orden llegan?

### Ejercicio 7.3 — Intermedio

Reconstruye `10110` usando desplazamiento y OR.

### Ejercicio 7.4 — Intermedio

¿Qué diferencia hay entre `|` y `||`?

### Ejercicio 7.5 — Básico

¿Para qué sirve `raw_data <<= 1U`?

### Ejercicio 7.6 — Avanzado

¿Por qué el acumulador es `uint32_t` y no empieza como `int32_t`?

### Ejercicio 7.7 — Intermedio

¿Cuándo se escribe `*raw_value`?

### Ejercicio 7.8 — Hardware

¿Qué dos señales observarías con un analizador lógico y qué buscarías?

---

## 8. Signo de 24 bits

### Ejercicio 8.1 — Básico

Indica mínimo y máximo de un entero con signo de 24 bits.

### Ejercicio 8.2 — Básico

¿Qué bit es el de signo?

### Ejercicio 8.3 — Intermedio

Convierte `0x000001`, `0x7FFFFF` y `0xFFFFFF`.

### Ejercicio 8.4 — Intermedio

Extiende `0x800000` a 32 bits.

### Ejercicio 8.5 — Avanzado

¿Qué valor erróneo tendría `0xFFFFFF` sin extensión de signo?

### Ejercicio 8.6 — Intermedio

Explica las máscaras `0x00800000UL` y `0xFF000000UL`.

### Ejercicio 8.7 — Avanzado

¿Por qué las lecturas físicas negativas ayudaron a validar esta parte?

### Ejercicio 8.8 — Avanzado

Diseña cinco vectores mínimos para un test automatizado de signo.

---

## 9. Región crítica y plataforma

### Ejercicio 9.1 — Básico

¿Por qué una ISR larga puede apagar accidentalmente el HX711?

### Ejercicio 9.2 — Básico

¿Qué registro se guarda antes de `cli()`?

### Ejercicio 9.3 — Intermedio

¿Por qué no terminar siempre con `sei()`?

### Ejercicio 9.4 — Intermedio

¿Qué representa `hx711_platform_critical_state_t` en AVR?

### Ejercicio 9.5 — Avanzado

¿Qué actividades pueden retrasarse durante la región crítica?

### Ejercicio 9.6 — Básico

Relaciona las siete operaciones de plataforma con Arduino/AVR.

### Ejercicio 9.7 — Intermedio

¿Por qué `hx711_driver.c` puede considerarse más portable que el adaptador?

### Ejercicio 9.8 — Avanzado

¿Qué cambiarías al crear un backend STM32?

---

## 10. Canal y ganancia

### Ejercicio 10.1 — Básico

Completa la tabla de 25, 26 y 27 pulsos.

### Ejercicio 10.2 — Intermedio

¿Por qué los valores del `enum` son 1, 2 y 3?

### Ejercicio 10.3 — Básico

¿Qué configuración usa la aplicación?

### Ejercicio 10.4 — Intermedio

¿A qué conversión afectan los pulsos adicionales?

### Ejercicio 10.5 — Avanzado

Explica paso a paso `hx711_set_gain()`.

### Ejercicio 10.6 — Intermedio

¿Por qué se descarta una lectura?

### Ejercicio 10.7 — Avanzado

¿Cuándo se ejecuta rollback y qué restaura?

### Ejercicio 10.8 — Avanzado

Propón una representación alternativa que no acople el valor del enum al número
de pulsos.

---

## 11. Potencia

### Ejercicio 11.1 — Básico

¿Cuánto tiempo mínimo debe permanecer HIGH PD_SCK?

### Ejercicio 11.2 — Intermedio

¿Por qué el código espera 70 µs?

### Ejercicio 11.3 — Básico

¿Qué nivel despierta el HX711?

### Ejercicio 11.4 — Intermedio

¿Qué canal y ganancia recupera después de power-up?

### Ejercicio 11.5 — Avanzado

¿Por qué puede ser necesaria una lectura descartada al despertar?

### Ejercicio 11.6 — Avanzado

¿Qué limitación causa no guardar `powered_down`?

### Ejercicio 11.7 — Intermedio

¿Están físicamente validadas estas funciones en `v0.5`?

### Ejercicio 11.8 — Hardware

Diseña una prueba dedicada de varios ciclos de potencia.

---

## 12. Integración en `scale`

### Ejercicio 12.1 — Básico

¿Qué tres variables estáticas posee `scale` después de la migración?

### Ejercicio 12.2 — Intermedio

Escribe la fórmula de cuentas netas y la de gramos.

### Ejercicio 12.3 — Básico

¿Cuántas muestras se usan para peso, tara y calibración?

### Ejercicio 12.4 — Avanzado

Demuestra que la suma de 20 muestras máximas cabe en `int32_t`.

### Ejercicio 12.5 — Intermedio

¿Qué ocurre con la tara anterior si una muestra falla?

### Ejercicio 12.6 — Avanzado

¿Qué diagnóstico del driver se pierde al convertir todo a `bool`?

### Ejercicio 12.7 — Intermedio

¿Por qué `scale_read_weight()` consulta disponibilidad antes de leer?

### Ejercicio 12.8 — Avanzado

¿Qué cambiaría temporalmente si `WEIGHT_SAMPLES` pasase de 1 a 10?

---

## 13. Validación, diagnóstico y Git

### Ejercicio 13.1 — Básico

¿Qué diferencia aproximada se observó entre 0 y 1.5 kg?

### Ejercicio 13.2 — Intermedio

Calcula la sensibilidad provisional a partir de 69 600 cuentas.

### Ejercicio 13.3 — Avanzado

¿Por qué esa sensibilidad no es una calibración final?

### Ejercicio 13.4 — Intermedio

Explica la contradicción documental sobre power-down.

### Ejercicio 13.5 — Avanzado

¿Qué evidencia debe prevalecer sobre una casilla marcada?

### Ejercicio 13.6 — Básico

Escribe el comando para listar los diez commits en orden.

### Ejercicio 13.7 — Intermedio

¿Cómo comprobarías que Bogde ya no forma parte del build?

### Ejercicio 13.8 — Avanzado

Relaciona tres limitaciones de `v0.5` con el objetivo de la Lección 07.
