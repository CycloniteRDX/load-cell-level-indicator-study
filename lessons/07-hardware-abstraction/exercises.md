# Ejercicios — Lección 07

## Cómo utilizar este archivo

Intenta responder antes de consultar `solutions.md`. Para cada recorrido,
dibuja cuando sea útil:

```text
consumidor
→ interfaz
→ adaptador, si existe
→ backend
→ hardware o fake
```

Las marcas son:

- **Básico**: vocabulario y lectura directa.
- **Intermedio**: relacionar varias capas.
- **Avanzado**: justificar diseño o diagnosticar.
- **Hardware**: requiere o se beneficia del montaje.

---

## 1. Historia y alcance

### Ejercicio 1.1 — Básico

Indica el tag inicial y el tag final de la etapa.

### Ejercicio 1.2 — Básico

Enumera los diez commits en orden.

### Ejercicio 1.3 — Intermedio

¿Por qué el primer commit no cambia el firmware?

### Ejercicio 1.4 — Básico

¿Qué tres áreas cubre la HAL inicial?

### Ejercicio 1.5 — Intermedio

Enumera cuatro no objetivos de `v0.6`.

### Ejercicio 1.6 — Avanzado

Explica por qué conservar el comportamiento puede ser el objetivo principal de
una rama que modifica muchos archivos.

### Ejercicio 1.7 — Intermedio

¿Qué módulo de protocolo permanece sin cambios durante la migración?

### Ejercicio 1.8 — Avanzado

¿Por qué la etapa no intenta eliminar Arduino y crear pruebas nativas a la vez?

---

## 2. Interfaz, backend y adaptador

### Ejercicio 2.1 — Básico

Define interfaz HAL.

### Ejercicio 2.2 — Básico

Define backend.

### Ejercicio 2.3 — Básico

Define adaptador en el contexto del HX711.

### Ejercicio 2.4 — Intermedio

Clasifica `hal_gpio.h`, `hal_gpio_arduino.cpp` y `hx711_platform.c`.

### Ejercicio 2.5 — Intermedio

¿Por qué `hx711_platform.c` no debería contener cálculos en gramos?

### Ejercicio 2.6 — Avanzado

¿Qué se perdería si el driver llamase directamente a Arduino otra vez?

### Ejercicio 2.7 — Avanzado

¿Sería correcto que `hal_gpio_write()` seleccionase el LED según el peso?

### Ejercicio 2.8 — Intermedio

Explica la diferencia entre cambiar la firma de una interfaz y cambiar solo su
backend.

---

## 3. Dirección de dependencias

### Ejercicio 3.1 — Básico

Ordena: hardware, aplicación, backend, interfaz HAL y módulo de producto.

### Ejercicio 3.2 — Intermedio

¿Por qué una HAL no debe incluir `app.h`?

### Ejercicio 3.3 — Intermedio

¿Qué dirección de dependencia permite sustituir una implementación?

### Ejercicio 3.4 — Avanzado

Describe un ciclo de dependencias incorrecto entre botón y HAL.

### Ejercicio 3.5 — Básico

¿Todos los caminos necesitan pasar por el driver HX711?

### Ejercicio 3.6 — Intermedio

Dibuja la ruta de una escritura de LED en `v0.6`.

### Ejercicio 3.7 — Intermedio

Dibuja la ruta de una lectura de peso.

### Ejercicio 3.8 — Avanzado

¿Por qué añadir capas no siempre mejora la arquitectura?

---

## 4. GPIO y tipos de pin

### Ejercicio 4.1 — Básico

Enumera las cinco operaciones de `hal_gpio.h`.

### Ejercicio 4.2 — Básico

¿Qué representación tiene `hal_gpio_pin_t`?

### Ejercicio 4.3 — Intermedio

¿Crea `typedef uint8_t hal_gpio_pin_t` un tipo nominal incompatible con
`uint8_t`?

### Ejercicio 4.4 — Intermedio

¿Por qué sigue siendo útil el alias?

### Ejercicio 4.5 — Básico

¿Cómo normaliza el backend el resultado de `digitalRead()`?

### Ejercicio 4.6 — Intermedio

Explica la traducción booleana de `hal_gpio_write()`.

### Ejercicio 4.7 — Avanzado

¿Qué problema podría aparecer si una plataforma futura necesita representar
puerto y pin por separado?

### Ejercicio 4.8 — Hardware

Relaciona la tensión de un pin con `true` y `false` mediante una medida real.

---

## 5. Pull-up y botón activo-bajo

### Ejercicio 5.1 — Básico

¿Qué nivel devuelve un pulsador liberado con pull-up?

### Ejercicio 5.2 — Básico

¿Qué nivel devuelve al pulsarlo contra GND?

### Ejercicio 5.3 — Intermedio

¿Por qué `!button->stable_state` significa pulsado?

### Ejercicio 5.4 — Intermedio

¿Por qué la HAL no debería devolver directamente `button_pressed`?

### Ejercicio 5.5 — Básico

Sustituye conceptualmente `stable_state != LOW` usando solo `bool`.

### Ejercicio 5.6 — Avanzado

Predice el fallo si se interpretase `true` como pulsado en este circuito.

### Ejercicio 5.7 — Intermedio

¿Qué partes del debounce no cambian durante la migración?

### Ejercicio 5.8 — Hardware

Diseña una prueba para comprobar pull-up, pulsación breve y hold.

---

## 6. Tiempo y rollover

### Ejercicio 6.1 — Básico

¿Qué tipo devuelve `hal_time_millis()`?

### Ejercicio 6.2 — Intermedio

¿Por qué se prefiere `uint32_t` en el contrato?

### Ejercicio 6.3 — Básico

¿`hal_time_millis()` devuelve una fecha?

### Ejercicio 6.4 — Avanzado

Calcula el tiempo transcurrido entre `0xFFFFFFF0` y `0x00000018`.

### Ejercicio 6.5 — Intermedio

¿Por qué la resta debe realizarse con tipos sin signo coherentes?

### Ejercicio 6.6 — Básico

¿Qué función implementa actualmente `hal_time_delay_us()`?

### Ejercicio 6.7 — Intermedio

¿La HAL convierte esa espera en no bloqueante?

### Ejercicio 6.8 — Avanzado

Explica por qué una espera corta de protocolo y un parpadeo de 500 ms requieren
estrategias distintas.

---

## 7. Regiones críticas

### Ejercicio 7.1 — Básico

¿Qué dos operaciones publica `hal_critical.h`?

### Ejercicio 7.2 — Intermedio

¿Por qué `enter()` devuelve un valor?

### Ejercicio 7.3 — Básico

¿Qué registro se guarda en el backend AVR?

### Ejercicio 7.4 — Intermedio

¿Por qué debe leerse antes de `cli()`?

### Ejercicio 7.5 — Avanzado

Explica por qué salir siempre con `sei()` es incorrecto.

### Ejercicio 7.6 — Intermedio

¿Qué significa que `hal_critical_state_t` sea opaco para el consumidor?

### Ejercicio 7.7 — Avanzado

Analiza dos regiones críticas anidadas y el estado final correcto.

### Ejercicio 7.8 — Hardware

¿Qué señal del HX711 se protege y qué riesgo temporal se evita?

---

## 8. C, C++ y cabeceras

### Ejercicio 8.1 — Básico

¿Qué macro detecta compilación C++?

### Ejercicio 8.2 — Intermedio

¿Qué problema resuelve `extern "C"`?

### Ejercicio 8.3 — Básico

¿Qué lenguaje compila `hal_gpio_arduino.cpp`?

### Ejercicio 8.4 — Intermedio

¿Cambia `extern "C"` el lenguaje del cuerpo de esa función?

### Ejercicio 8.5 — Básico

¿Qué lenguaje compila `hal_critical_avr.c`?

### Ejercicio 8.6 — Intermedio

¿Por qué las cabeceras públicas incluyen `stdint.h` y no `Arduino.h`?

### Ejercicio 8.7 — Avanzado

Predice el error si la declaración espera linkage C y la definición publica
solo el símbolo C++ decorado.

### Ejercicio 8.8 — Avanzado

Explica cómo esta compatibilidad facilita una migración gradual a C.

---

## 9. Migración del HX711

### Ejercicio 9.1 — Básico

¿Qué archivo desaparece y cuál lo sustituye?

### Ejercicio 9.2 — Intermedio

Enumera las tres interfaces HAL usadas por `hx711_platform.c`.

### Ejercicio 9.3 — Intermedio

¿Por qué el adaptador realiza casts de pin?

### Ejercicio 9.4 — Avanzado

¿Garantiza el cast que el pin existe físicamente?

### Ejercicio 9.5 — Intermedio

¿Por qué se convierten también los tipos de estado crítico?

### Ejercicio 9.6 — Avanzado

¿Qué ventaja de test conserva el puerto `hx711_platform_*`?

### Ejercicio 9.7 — Básico

¿Cambia la secuencia de 24 bits en `v0.6`?

### Ejercicio 9.8 — Hardware

Propón una comprobación para detectar una regresión de pulsos.

---

## 10. Migración de módulos

### Ejercicio 10.1 — Básico

¿Qué funciones Arduino elimina `indicator_leds.cpp`?

### Ejercicio 10.2 — Intermedio

¿Por qué no cambia `level_indicator` sus umbrales?

### Ejercicio 10.3 — Básico

¿Qué fuente temporal usa ahora `operation_indicator`?

### Ejercicio 10.4 — Intermedio

¿Qué parte temporal de `app.cpp` se migra?

### Ejercicio 10.5 — Avanzado

¿Por qué `app.cpp` todavía necesita `Arduino.h`?

### Ejercicio 10.6 — Intermedio

Enumera comportamientos del botón que permanecen iguales.

### Ejercicio 10.7 — Avanzado

¿Cómo distinguirías una regresión de política de una regresión de backend?

### Ejercicio 10.8 — Hardware

Diseña una regresión física mínima que cubra los módulos migrados.

---

## 11. Backends y build

### Ejercicio 11.1 — Básico

¿Qué backend de GPIO se compila en `v0.6`?

### Ejercicio 11.2 — Básico

¿Qué backend de tiempo se compila?

### Ejercicio 11.3 — Básico

¿Qué backend crítico se compila?

### Ejercicio 11.4 — Intermedio

¿Por qué no deben enlazarse a la vez dos backends que definen
`hal_gpio_write()`?

### Ejercicio 11.5 — Avanzado

¿Qué error esperarías si no se enlaza ningún backend de tiempo?

### Ejercicio 11.6 — Intermedio

¿Quién seleccionará más adelante un backend por entorno?

### Ejercicio 11.7 — Avanzado

¿Por qué una firma idéntica no garantiza semántica idéntica?

### Ejercicio 11.8 — Avanzado

Propón tres invariantes que todo backend GPIO debería respetar.

---

## 12. Dependencias restantes y límites

### Ejercicio 12.1 — Básico

Enumera los archivos que todavía dependen directamente de Arduino.

### Ejercicio 12.2 — Intermedio

¿Por qué `framework = arduino` sigue en `platformio.ini`?

### Ejercicio 12.3 — Básico

¿Qué acceso persistente no se abstrae todavía?

### Ejercicio 12.4 — Básico

¿Qué comunicación no se abstrae todavía?

### Ejercicio 12.5 — Avanzado

¿Significa «cabecera portable» que el firmware completo ya es portable?

### Ejercicio 12.6 — Intermedio

¿Qué limitación tiene `hal_gpio_pin_t` para otras familias?

### Ejercicio 12.7 — Avanzado

Explica el riesgo de diseñar una HAL universal antes de tener consumidores.

### Ejercicio 12.8 — Avanzado

¿Qué coste de ejecución podría añadir una abstracción y por qué se acepta aquí?

---

## 13. Validación, deuda y siguiente etapa

### Ejercicio 13.1 — Básico

Enumera cinco funciones verificadas físicamente al cerrar `v0.6`.

### Ejercicio 13.2 — Intermedio

¿Qué significa validar «sin regresiones observadas»?

### Ejercicio 13.3 — Avanzado

¿Por qué una prueba física normal no demuestra todos los caminos de error?

### Ejercicio 13.4 — Básico

¿Qué deuda sigue abierta respecto a `power_down()` y `power_up()`?

### Ejercicio 13.5 — Intermedio

¿Por qué no corregimos ahora el historial o la checklist de producción?

### Ejercicio 13.6 — Básico

¿Cuál es el primer commit de la Lección 08?

### Ejercicio 13.7 — Intermedio

¿Cómo permite la HAL probar un botón sin pulsador físico?

### Ejercicio 13.8 — Avanzado

Explica por qué la testabilidad es una consecuencia arquitectónica y no solo
una herramienta añadida después.
