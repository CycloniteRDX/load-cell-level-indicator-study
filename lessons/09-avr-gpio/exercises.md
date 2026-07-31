# Ejercicios — Lección 09

## Cómo utilizar este archivo

Intenta responder antes de consultar `solutions.md`. Para los ejercicios de
registros, escribe siempre los bytes completos y comprueba que los bits ajenos
al pin objetivo permanecen intactos.

Las marcas son:

- **Básico**: vocabulario y lectura directa.
- **Intermedio**: relacionar varias piezas del diseño.
- **Avanzado**: justificar, predecir o diagnosticar.
- **Práctica**: ejecutar o modificar una copia temporal.

---

## 1. Historia y alcance

### Ejercicio 1.1 — Básico

Indica el tag inicial, el primer commit y el tag final de esta etapa.

### Ejercicio 1.2 — Básico

Enumera los nueve commits de la etapa en orden.

### Ejercicio 1.3 — Intermedio

¿Qué parte de la cadena GPIO cambia entre `v0.7` y `v0.8`?

### Ejercicio 1.4 — Intermedio

Enumera seis dependencias o servicios de Arduino que todavía permanecen en
`v0.8`.

### Ejercicio 1.5 — Avanzado

Explica por qué no sería preciso llamar a `v0.8` firmware bare metal completo.

### Ejercicio 1.6 — Intermedio

¿Por qué el commit de `.gitattributes` pertenece al historial aunque no cambie
el binario?

### Ejercicio 1.7 — Avanzado

¿Qué indica que no se modificaran `button.cpp`, los indicadores, el driver ni la
aplicación?

### Ejercicio 1.8 — Básico

¿Cuál es el primer commit de la siguiente etapa y qué backend reemplazará?

---

## 2. Arquitectura y contrato HAL

### Ejercicio 2.1 — Básico

Enumera las cinco operaciones publicadas por `hal_gpio.h`.

### Ejercicio 2.2 — Intermedio

Separa interfaz, backend y consumidor usando el pulsador como ejemplo.

### Ejercicio 2.3 — Intermedio

¿Por qué `button.cpp` no debe incluir `<avr/io.h>`?

### Ejercicio 2.4 — Avanzado

Explica cómo puede cambiarse la implementación sin recompilar el concepto
lógico del botón contra una API diferente.

### Ejercicio 2.5 — Básico

¿Qué backend se enlaza en el Nano de `v0.8` y cuál queda como referencia?

### Ejercicio 2.6 — Intermedio

¿Qué implementación de GPIO enlaza una suite native: Arduino, AVR o un fake?

### Ejercicio 2.7 — Avanzado

¿Qué problema aparecería si un módulo de aplicación llamase directamente a
`digitalWrite()` además de usar la HAL?

### Ejercicio 2.8 — Avanzado

Propón un criterio para decidir si una operación nueva pertenece a la HAL GPIO
o a un módulo de aplicación.

---

## 3. Numeración de pines

### Ejercicio 3.1 — Básico

Traduce el pin 2 a puerto y bit AVR.

### Ejercicio 3.2 — Básico

Traduce el pin 8 a puerto y bit AVR.

### Ejercicio 3.3 — Básico

Traduce los pines 13, 14 y 19.

### Ejercicio 3.4 — Intermedio

Calcula la posición de bit usada para los pines 10 y 18.

### Ejercicio 3.5 — Intermedio

Enumera los siete pines utilizados por el montaje y su función.

### Ejercicio 3.6 — Avanzado

¿Por qué no se calcula directamente `1U << pin` para el pin 14?

### Ejercicio 3.7 — Intermedio

¿Por qué A0 puede aparecer como 14, pero A6 y A7 no se admiten en esta HAL?

### Ejercicio 3.8 — Práctica

Crea una tabla propia para los identificadores 0–19 con puerto, bit, máscara
binaria y máscara hexadecimal.

---

## 4. `DDRx`, `PORTx` y `PINx`

### Ejercicio 4.1 — Básico

¿Qué significa un cero y un uno en un bit de `DDRx`?

### Ejercicio 4.2 — Intermedio

Completa los cuatro casos de la tabla formada por `DDRx` y `PORTx`.

### Ejercicio 4.3 — Intermedio

¿Por qué configurar entrada sin pull-up requiere modificar DDR y PORT?

### Ejercicio 4.4 — Intermedio

¿De qué registro debe leerse el nivel físico y por qué no basta `PORTx`?

### Ejercicio 4.5 — Avanzado

Un pin está como entrada y se llama a `hal_gpio_write(pin, true)`. ¿Qué efecto
físico probable tiene y qué supuesto de uso se ha incumplido?

### Ejercicio 4.6 — Avanzado

¿Por qué bloquear interrupciones no garantiza que dos lecturas consecutivas de
`PINx` sean iguales?

### Ejercicio 4.7 — Intermedio

Explica la relación entre el pull-up y la lógica activa-baja de los pulsadores.

### Ejercicio 4.8 — Práctica

Con un Nano y multímetro, diseña una comprobación segura del pull-up del pin 4
sin modificar el circuito del HX711.

---

## 5. Máscaras y operaciones de bits

### Ejercicio 5.1 — Básico

Calcula `1U << 0`, `1U << 3`, `1U << 5` y `1U << 7` en binario y hexadecimal.

### Ejercicio 5.2 — Intermedio

Parte de `PORTD = 0010 0011`. Aplica una escritura HIGH al bit 4.

### Ejercicio 5.3 — Intermedio

Parte de `PORTD = 1111 0111`. Aplica una escritura LOW al bit 5.

### Ejercicio 5.4 — Intermedio

Explica paso a paso por qué `value &= (uint8_t)~mask` borra un solo bit.

### Ejercicio 5.5 — Avanzado

¿Qué bits destruiría `PORTD = (1U << 6)` si antes valía `1011 0101`?

### Ejercicio 5.6 — Intermedio

Para `PIND = 0101 0000`, calcula el resultado booleano de leer los bits 4, 5 y
6.

### Ejercicio 5.7 — Avanzado

¿Qué riesgo evita calcular la máscara solo después de validar el rango?

### Ejercicio 5.8 — Práctica

Escribe un pequeño programa C de host que muestre cómo OR y AND con máscara
preservan los otros siete bits de un `uint8_t`.

---

## 6. Punteros, `volatile` y estructura

### Ejercicio 6.1 — Básico

Lee de derecha a izquierda `volatile uint8_t *direction_register`.

### Ejercicio 6.2 — Intermedio

Distingue el significado de `&DDRD`, `DDRD`, `mapping.direction_register` y
`*mapping.direction_register`.

### Ejercicio 6.3 — Intermedio

¿Por qué los tres punteros apuntan a `volatile`?

### Ejercicio 6.4 — Avanzado

Enumera cuatro propiedades que `volatile` no proporciona.

### Ejercicio 6.5 — Intermedio

¿Qué agrupa `avr_gpio_pin_mapping_t` y por qué es útil mantenerlo coherente?

### Ejercicio 6.6 — Intermedio

¿Qué ventaja ofrece un inicializador designado frente a uno puramente
posicional?

### Ejercicio 6.7 — Avanzado

¿Qué vuelve constante `const avr_gpio_pin_mapping_t mapping`: los registros, los
punteros guardados o los campos de esa variable local?

### Ejercicio 6.8 — Avanzado

¿Devolver la estructura por valor obliga siempre a copiar todos sus bytes en
SRAM? Justifica.

---

## 7. Traducción y pines inválidos

### Ejercicio 7.1 — Básico

¿Qué hacen `avr_gpio_make_mapping()` y
`avr_gpio_make_invalid_mapping()`?

### Ejercicio 7.2 — Intermedio

Reconstruye la traducción completa del pin 10.

### Ejercicio 7.3 — Intermedio

Reconstruye la traducción completa del pin 18.

### Ejercicio 7.4 — Básico

¿Qué devuelve la traducción para el pin 20?

### Ejercicio 7.5 — Intermedio

¿Qué hacen cada una de las cinco operaciones públicas con un pin inválido?

### Ejercicio 7.6 — Avanzado

¿Por qué `false` no permite distinguir pin inválido de entrada LOW?

### Ejercicio 7.7 — Avanzado

Diseña una firma alternativa para que la lectura pueda comunicar ambos casos
sin reservar memoria dinámica.

### Ejercicio 7.8 — Intermedio

Explica las funciones distintas de `static` e `inline` en las ayudas privadas.

---

## 8. Configuración y escritura

### Ejercicio 8.1 — Básico

Escribe las dos operaciones de bits necesarias para configurar una entrada sin
pull-up.

### Ejercicio 8.2 — Básico

Escribe las dos operaciones necesarias para configurar una entrada con pull-up.

### Ejercicio 8.3 — Básico

¿Qué único bit cambia deliberadamente `hal_gpio_configure_output()`?

### Ejercicio 8.4 — Intermedio

Parte de `DDRD = 1010 0001` y `PORTD = 0011 1000`. Configura el pin 5 como
entrada sin pull-up y calcula ambos resultados.

### Ejercicio 8.5 — Intermedio

Con los mismos valores iniciales, configura el pin 5 como entrada con pull-up.

### Ejercicio 8.6 — Intermedio

Con `DDRD = 0000 0011`, configura el pin 6 como salida sin modificar PORTD.

### Ejercicio 8.7 — Avanzado

Explica el posible pulso transitorio al habilitar una salida cuyo latch conserva
un nivel previo no seguro.

### Ejercicio 8.8 — Avanzado

Propón una secuencia para fijar un nivel seguro antes de habilitar la salida y
explica por qué no forma parte del contrato histórico.

---

## 9. Read-modify-write y regiones críticas

### Ejercicio 9.1 — Básico

Descompón `*reg |= mask` en lectura, modificación y escritura.

### Ejercicio 9.2 — Avanzado

Construye un ejemplo donde el código principal y una ISR modifiquen bits
distintos de PORTD y se pierda una actualización.

### Ejercicio 9.3 — Intermedio

¿Por qué `volatile` no evita el problema anterior?

### Ejercicio 9.4 — Intermedio

¿Qué valor devuelve `hal_critical_enter()` y para qué se conserva?

### Ejercicio 9.5 — Avanzado

Explica por qué restaurar `SREG` es más seguro para el anidamiento que ejecutar
siempre `sei()`.

### Ejercicio 9.6 — Intermedio

¿Qué operaciones del backend están protegidas y cuál no lo está?

### Ejercicio 9.7 — Avanzado

¿Qué coste temporal introduce una región crítica y por qué conviene mantenerla
corta?

### Ejercicio 9.8 — Avanzado

¿Una región crítica convierte una muestra de `PINx` en una fotografía estable
del mundo eléctrico? Razona.

---

## 10. Build, enlazado y lenguajes

### Ejercicio 10.1 — Básico

Interpreta las dos reglas del `build_src_filter` del Nano.

### Ejercicio 10.2 — Intermedio

¿Qué backend quedó temporalmente aislado durante el desarrollo y para qué?

### Ejercicio 10.3 — Avanzado

Predice el mensaje conceptual del linker si se compilan ambos backends.

### Ejercicio 10.4 — Avanzado

Predice el mensaje conceptual si se excluyen ambos backends.

### Ejercicio 10.5 — Intermedio

¿Qué efecto tiene `default_envs = nanoatmega328new`?

### Ejercicio 10.6 — Intermedio

¿Por qué `hal_gpio_avr.c` puede definir funciones llamadas desde C++?

### Ejercicio 10.7 — Avanzado

¿Qué problema de símbolos resolvería `extern "C"` en este caso?

### Ejercicio 10.8 — Práctica

En una copia temporal, usa el modo verboso de PlatformIO para identificar qué
backend GPIO compila el entorno del Nano y cuáles compila `native_button`.

---

## 11. Tests, validación y memoria

### Ejercicio 11.1 — Básico

Indica las cuatro suites y el número de casos de cada una.

### Ejercicio 11.2 — Intermedio

¿Ejecutan los 56 tests el código de `hal_gpio_avr.c`?

### Ejercicio 11.3 — Avanzado

Explica qué valor conservan los tests durante esta migración aunque no ejecuten
el backend nuevo.

### Ejercicio 11.4 — Intermedio

¿Qué valida el build AVR que no valida una suite native?

### Ejercicio 11.5 — Intermedio

Enumera seis comportamientos comprobados físicamente.

### Ejercicio 11.6 — Básico

Compara RAM y flash entre el backend Arduino y el directo.

### Ejercicio 11.7 — Avanzado

¿Por qué el backend directo puede ocupar 44 bytes más de flash?

### Ejercicio 11.8 — Avanzado

Separa la prueba automática y la deuda física de
`power_down()`/`power_up()`.

---

## 12. Diagnóstico y alternativas

### Ejercicio 12.1 — Diagnóstico

Todos los pulsadores se leen pulsados. Propón cuatro comprobaciones ordenadas.

### Ejercicio 12.2 — Diagnóstico

Encender el LED medio altera el LED bajo. ¿Qué errores de registro o máscara
sospecharías?

### Ejercicio 12.3 — Diagnóstico

Una suite native intenta incluir `<avr/io.h>`. ¿Qué frontera de build está mal?

### Ejercicio 12.4 — Diagnóstico

El pin 10 controla PB4 en lugar de PB2. Localiza el tipo de error.

### Ejercicio 12.5 — Avanzado

Compara el mapping por rangos con repetir un `switch` en las cinco funciones.

### Ejercicio 12.6 — Avanzado

Compara el mapping calculado con una tabla constante de 20 entradas.

### Ejercicio 12.7 — Avanzado

¿Qué portabilidad se perdería si `config.h` almacenase directamente `(PORTD,
bit)`?

### Ejercicio 12.8 — Avanzado

Propón cómo hacer comprobable la traducción en el host sin permitir que AVR se
filtre a la aplicación.

---

## 13. Síntesis y prácticas

### Ejercicio 13.1 — Síntesis

Recorre desde `button_init()` hasta los bits de DDRD y PORTD para el pin 4.

### Ejercicio 13.2 — Síntesis

Recorre desde el parpadeo del nivel muy bajo hasta PORTD para el LED del pin 5.

### Ejercicio 13.3 — Síntesis

Explica en una frase la responsabilidad de `hal_gpio.h`,
`hal_gpio_avr.c` y `hal_critical_avr.c`.

### Ejercicio 13.4 — Práctica

Compila las cuatro suites native y registra el total obtenido.

### Ejercicio 13.5 — Práctica

Compila `nanoatmega328new`, registra RAM y flash y compáralas con los valores
históricos de `v0.8`.

### Ejercicio 13.6 — Práctica

Inspecciona el código máquina de una escritura GPIO y localiza la región en la
que se guarda y restaura el estado de interrupciones.

### Ejercicio 13.7 — Avanzado

Diseña una prueba física mínima que cubra al menos un pin de PORTB, PORTC y
PORTD sin poner en riesgo el HX711.

### Ejercicio 13.8 — Síntesis

Explica por qué el siguiente paso lógico es reemplazar
`hal_time_arduino.cpp` y qué conceptos nuevos esperas encontrar.
