# Ejercicios — Lección 02

## Cómo utilizar este archivo

Los ejercicios siguen la evolución desde `24c0544` hasta
`v0.1-minimal-functional`.

Antes de consultar [`solutions.md`](solutions.md):

1. Escribe una respuesta.
2. Haz una predicción si el ejercicio contiene código.
3. Dibuja el flujo cuando intervengan varias capas.
4. Comprueba con hardware solo después de predecir.

Los ejercicios marcados como **práctica física** requieren revisar alimentación,
cableado y límites eléctricos antes de energizar.

---

## 1. Historia y propósito

### Ejercicio 1.1

Ordena estos commits y asocia una capacidad a cada uno:

```text
25855fb
24c0544
ea5ddd6
09df97f
32e2abd
3a9749a
9a88a45
```

### Ejercicio 1.2

Explica qué demostraba `e509f93` y qué demuestra adicionalmente
`v0.1-minimal-functional`.

### Ejercicio 1.3

¿Por qué no se añadieron la biblioteca, la calibración, el pulsador y los LED en
un único commit?

### Ejercicio 1.4

Clasifica cada elemento como capacidad de producto o mejora interna:

- Leer HX711.
- Hacer tara física.
- Separar el módulo de botón.
- Encender un LED por nivel.
- Introducir una HAL.
- Guardar calibración.

### Ejercicio 1.5

¿Por qué `v0.1` puede llamarse mínima y funcional simultáneamente?

---

## 2. Dependencias y PlatformIO

### Ejercicio 2.1

Explica cada parte:

```ini
lib_deps =
    bogde/HX711
```

### Ejercicio 2.2

¿Qué diferencia existe entre estas dos acciones?

```text
declarar bogde/HX711 en platformio.ini
incluir HX711.h en main.cpp
```

### Ejercicio 2.3

¿Por qué `24c0544` puede compilar la biblioteca y, aun así, conservar el blink
como comportamiento visible?

### Ejercicio 2.4

¿Qué información histórica falta por no escribir una versión después del nombre
del paquete?

### Ejercicio 2.5

¿Por qué no deberíamos inventar ahora una versión y afirmar que fue la usada por
el commit?

### Ejercicio 2.6

Dibuja la cadena desde `main.cpp` hasta los pines físicos cuando se utiliza
Bogde.

### Ejercicio 2.7

¿Qué función cumple el Library Dependency Finder de PlatformIO?

---

## 3. Clase, objeto y métodos

### Ejercicio 3.1

Identifica clase, objeto y método:

```cpp
HX711 scale;
scale.begin(2, 3);
```

### Ejercicio 3.2

¿Qué significa el operador punto?

### Ejercicio 3.3

¿Por qué el constructor del objeto y `begin()` no son necesariamente la misma
operación?

### Ejercicio 3.4

Enumera el estado que guarda conceptualmente el objeto `scale`.

### Ejercicio 3.5

¿Qué diferencia hay entre la declaración de un método en `HX711.h` y su
implementación en `HX711.cpp`?

### Ejercicio 3.6

¿Por qué `HX711 scale;` aparece fuera de `setup()` y `loop()`?

### Ejercicio 3.7

¿Qué ganancia y canal se seleccionan cuando solo se pasan dos argumentos a
`begin()` en esta biblioteca?

---

## 4. Lectura bruta y protocolo

### Ejercicio 4.1

¿Qué representa eléctricamente `DOUT = HIGH` y `DOUT = LOW`?

### Ejercicio 4.2

¿Qué devuelve `is_ready()` y qué no hace todavía?

### Ejercicio 4.3

Resume las operaciones internas principales de `read()`.

### Ejercicio 4.4

¿Por qué una lectura de 24 bits firmada puede devolverse en un `long` de 32
bits?

### Ejercicio 4.5

Explica la extensión de signo con estos dos patrones:

```text
0x7FFFFF
0x800000
```

### Ejercicio 4.6

¿Por qué una interrupción demasiado larga durante un pulso alto de `PD_SCK`
puede corromper la lectura?

### Ejercicio 4.7

El programa hace:

```cpp
if (scale.is_ready())
{
    long reading = scale.read();
}
```

¿Puede seguir existiendo una espera bloqueante?

### Ejercicio 4.8

¿Por qué una lectura que cambia con la carga no demuestra todavía que la medida
en gramos sea correcta?

---

## 5. Tipos, ámbito y duración

### Ejercicio 5.1

Explica cada palabra:

```cpp
static const uint8_t TARE_SAMPLES = 20;
```

### Ejercicio 5.2

¿Qué rango representa `uint8_t`?

### Ejercicio 5.3

¿Qué diferencia existe entre `long` y `unsigned long` en AVR?

### Ejercicio 5.4

¿Por qué se usa `unsigned long` para tiempos de `millis()`?

### Ejercicio 5.5

¿Qué indica el sufijo `F`?

### Ejercicio 5.6

¿Qué tamaños tienen normalmente `float` y `double` en AVR-GCC para el
ATmega328P? ¿Podemos asumir lo mismo en un PC?

### Ejercicio 5.7

¿`const` garantiza que un objeto se almacene en Flash?

### Ejercicio 5.8

Clasifica estas variables por su necesidad de persistir entre iteraciones:

```cpp
latest_weight_grams
current_level
now
raw_button_state
last_print_ms
```

---

## 6. Tara y promedio

### Ejercicio 6.1

Define:

```text
R = lectura bruta
O = offset
N = cuentas netas
```

y escribe la fórmula.

### Ejercicio 6.2

Con:

```text
R = -104200
O = -172700
```

calcula `N`.

### Ejercicio 6.3

Después de una tara, las lecturas netas son:

```text
-8, 5, 2, -3, 4
```

¿Es necesariamente un fallo que no sean exactamente cero?

### Ejercicio 6.4

Explica qué hace conceptualmente:

```cpp
scale.tare(20);
```

### Ejercicio 6.5

¿Qué errores reduce un promedio? ¿Qué errores no corrige?

### Ejercicio 6.6

Si el HX711 entrega 10 conversiones por segundo, estima cuánto pueden tardar 20
conversiones.

### Ejercicio 6.7

¿Por qué la tara automática de arranque puede producir un cero peligroso?

### Ejercicio 6.8

¿Qué diferencia existe entre:

```cpp
return;
```

dentro de `loop()` y:

```cpp
while (true) { }
```

---

## 7. Calibración

### Ejercicio 7.1

Calcula el factor con:

```text
masa conocida = 1500 g
cuentas netas = 68384
```

### Ejercicio 7.2

Con:

```text
R = -104200
O = -172700
K = 45.589332 cuentas/g
```

calcula la masa.

### Ejercicio 7.3

Si al añadir 1000 g las cuentas netas son `-46000`, ¿qué signo debe tener el
factor con el convenio de Bogde?

### Ejercicio 7.4

Comprueba dimensionalmente:

$$M = \frac{N}{K}$$

### Ejercicio 7.5

¿Por qué `set_scale(1.0F)` permite observar cuentas netas mediante
`get_units()`?

### Ejercicio 7.6

¿Por qué la biblioteca no sabe si devuelve gramos o kilogramos?

### Ejercicio 7.7

¿Imprimir seis decimales hace que el factor sea más preciso?

### Ejercicio 7.8

¿Qué se pierde al reiniciar el experimento interactivo?

### Ejercicio 7.9

¿Por qué una calibración con un punto no prueba la linealidad completa?

---

## 8. Comunicación serie

### Ejercicio 8.1

¿Qué diferencia existe entre:

```cpp
't'
"t"
```

### Ejercicio 8.2

¿Qué indica `Serial.available()`?

### Ejercicio 8.3

¿Qué hace `Serial.read()` con el buffer?

### Ejercicio 8.4

¿Por qué el monitor puede enviar tres bytes al introducir `t`?

### Ejercicio 8.5

Explica por qué `clear_serial_input()` se usa después de leer el comando.

### Ejercicio 8.6

¿Qué ocurre si el usuario envía rápidamente `tt` y la función vacía todo el
buffer?

### Ejercicio 8.7

Explica el flujo:

```cpp
case 't':
case 'T':
    perform_tare();
    break;
```

### Ejercicio 8.8

¿Por qué esperar a cualquier carácter es aceptable en el experimento de
calibración, pero no como diseño general del producto?

---

## 9. Pulsador y antirrebote

### Ejercicio 9.1

Dibuja el circuito mínimo del pulsador con `INPUT_PULLUP`.

### Ejercicio 9.2

¿Por qué el estado liberado es `HIGH`?

### Ejercicio 9.3

Explica qué es una entrada flotante.

### Ejercicio 9.4

Escribe una secuencia de rebote que empiece en `HIGH` y termine en `LOW`.

### Ejercicio 9.5

Diferencia:

```text
last_raw_button_state
stable_button_state
```

### Ejercicio 9.6

¿Qué ocurre con `last_button_change_ms` cada vez que cambia la lectura bruta?

### Ejercicio 9.7

¿Por qué una pulsación de 15 ms puede ignorarse?

### Ejercicio 9.8

¿Por qué mantener el pulsador durante dos segundos solo genera una tara?

### Ejercicio 9.9

¿Cuándo podría perderse una pulsación válida aunque el debounce sea correcto?

### Ejercicio 9.10

¿Qué ventaja y qué coste tiene cambiar `WEIGHT_SAMPLES` de 10 a 1?

---

## 10. Tiempo no bloqueante

### Ejercicio 10.1

Explica:

```cpp
if ((now - last_print_ms) < PRINT_PERIOD_MS)
{
    return;
}
```

### Ejercicio 10.2

Con:

```text
last_print_ms = 1000
now = 1320
periodo = 500
```

¿se imprime?

### Ejercicio 10.3

Con:

```text
last_print_ms = 1000
now = 1500
periodo = 500
```

¿se imprime?

### Ejercicio 10.4

Supón un contador de 8 bits para simplificar:

```text
start = 250
now = 4
```

Calcula `now - start` con aritmética sin signo módulo 256.

### Ejercicio 10.5

¿Por qué la forma anterior permite atravesar el rollover?

### Ejercicio 10.6

¿Qué diferencia existe entre:

```cpp
delay(500);
```

y comprobar `millis()`?

### Ejercicio 10.7

Si una tara bloquea durante dos segundos, ¿se imprimen cuatro mensajes atrasados
al terminar?

### Ejercicio 10.8

¿Por qué `is_ready()` ayuda a un bucle cooperativo?

---

## 11. Estado, `enum` e histéresis

### Ejercicio 11.1

¿Qué ventaja aporta:

```cpp
level_state_t
```

frente a usar números `0`, `1`, `2` y `3`?

### Ejercicio 11.2

¿Por qué hace falta `LEVEL_UNKNOWN`?

### Ejercicio 11.3

Clasifica la primera medida:

| Masa | Estado |
| ---: | --- |
| 499.9 g | ? |
| 500.0 g | ? |
| 999.9 g | ? |
| 1000.0 g | ? |

### Ejercicio 11.4

Partiendo de LOW, predice:

```text
500 → 519 → 520 → 1000 → 1019 → 1020 g
```

### Ejercicio 11.5

Partiendo de HIGH, predice:

```text
1000 → 981 → 980 → 500 → 481 → 480 g
```

### Ejercicio 11.6

Explica por qué 500 g puede mantener LOW o MEDIUM.

### Ejercicio 11.7

¿Qué ocurre desde LOW si una nueva lectura vale 1200 g?

### Ejercicio 11.8

¿Qué ocurre desde HIGH si una nueva lectura vale 100 g?

### Ejercicio 11.9

¿Por qué la histéresis es una máquina de estados aunque pudiera escribirse sin
`switch`?

### Ejercicio 11.10

¿Por qué `set_level_leds()` apaga primero los tres LED?

### Ejercicio 11.11

¿Qué significa exactamente:

```cpp
const char *
```

en el retorno de `level_to_string()`?

### Ejercicio 11.12

¿Por qué es válido devolver un puntero a `"LOW"` pero sería peligroso devolver un
puntero a un array local automático?

---

## 12. Flujo y validez de datos

### Ejercicio 12.1

Ordena las tareas de `setup()`.

### Ejercicio 12.2

Ordena las tareas de una iteración de `loop()`.

### Ejercicio 12.3

¿Por qué existen simultáneamente:

```cpp
latest_weight_grams
measurement_available
```

### Ejercicio 12.4

¿Por qué una tara debe ejecutar:

```cpp
measurement_available = false;
current_level = LEVEL_UNKNOWN;
```

### Ejercicio 12.5

¿Qué pasaría visualmente si no se apagaran los LED después de una tara?

### Ejercicio 12.6

¿Cuándo se actualiza el nivel: en cada iteración o solo con una conversión nueva?

### Ejercicio 12.7

Señala qué funciones pueden bloquear:

```text
process_serial_commands
tare_button_pressed
perform_tare
update_weight_measurement
print_weight_periodically
```

---

## 13. Diagnóstico razonado

### Caso 13.1

PlatformIO informa:

```text
HX711.h: No such file or directory
```

Enumera al menos cuatro comprobaciones.

### Caso 13.2

El monitor siempre muestra:

```text
HX711 not found
```

¿Qué demuestra y qué no demuestra ese mensaje?

### Caso 13.3

Las cuentas brutas cambian con la carga, la tara funciona, pero 1500 g se
muestran como 750 g. ¿Qué parámetro sospechas?

### Caso 13.4

La referencia de 1500 g se muestra correctamente, pero una masa de 500 g aparece
como 620 g. Enumera causas posibles.

### Caso 13.5

El botón provoca varias taras con el commit `3a9749a`. ¿Por qué?

### Caso 13.6

El botón no provoca varias taras con `25855fb`, pero a veces una pulsación muy
rápida no se registra. ¿Puede ser correcto?

### Caso 13.7

El estado impreso es MEDIUM a 500 g y, después de bajar desde 700 g, sigue
MEDIUM a 490 g. ¿Es un fallo?

### Caso 13.8

Después de reiniciar con un recipiente lleno, el firmware indica LOW al retirar
parte del contenido. Explica una causa probable.

### Caso 13.9

El monitor muestra un peso estable, pero el LED no enciende. ¿Qué capas
comprobarías en orden?

### Caso 13.10

El LED cambia bien, pero el monitor muestra caracteres ilegibles. ¿Está fallando
necesariamente la medida?

---

## 14. Modificaciones razonadas

No apliques estas modificaciones al historial de producción. Hazlas en una rama
o copia de práctica.

### Ejercicio 14.1

Cambia la masa conocida de 1500 g a la referencia real que tengas. Predice qué
ocurre si el número escrito no coincide con la masa física.

### Ejercicio 14.2

Modifica `TARE_SAMPLES` de 20 a 5. Predice cambios en tiempo y estabilidad.

### Ejercicio 14.3

Modifica `WEIGHT_SAMPLES` de 1 a 10 en `v0.1`. Predice respuesta del botón y
ruido.

### Ejercicio 14.4

Cambia `BUTTON_DEBOUNCE_MS` a 0. Predice el comportamiento.

### Ejercicio 14.5

Cambia `BUTTON_DEBOUNCE_MS` a 1000. Predice el comportamiento.

### Ejercicio 14.6

Cambia la histéresis a 0 g y recorre el umbral con una carga ruidosa.

### Ejercicio 14.7

Cambia la histéresis a 100 g. Calcula las cuatro fronteras.

### Ejercicio 14.8

Elimina el salto directo LOW → HIGH. Diseña una secuencia que haga visible la
diferencia.

### Ejercicio 14.9

Haz que `LEVEL_UNKNOWN` encienda los tres LED. ¿Qué ventaja diagnóstica y qué
riesgo de interpretación tendría?

### Ejercicio 14.10

Sustituye temporalmente:

```cpp
last_print_ms = now;
```

por:

```cpp
last_print_ms += PRINT_PERIOD_MS;
```

Investiga cómo cambia la deriva y qué ocurre después de un bloqueo largo.

---

## 15. Práctica física

### Ejercicio 15.1 — Comunicación

En `9a88a45`:

1. Registra diez lecturas descargadas.
2. Calcula mínimo, máximo y rango.
3. Aplica una masa.
4. Repite.
5. Explica qué ha demostrado la prueba.

### Ejercicio 15.2 — Tara

En `32e2abd`:

1. Anota offset.
2. Aplica una masa.
3. Retírala.
4. Repite tara.
5. Compara offsets.

### Ejercicio 15.3 — Calibración

En `09df97f`:

1. Documenta masa de referencia.
2. Documenta offset.
3. Documenta cuentas netas.
4. Calcula manualmente el factor.
5. Compáralo con la salida.

### Ejercicio 15.4 — Repetibilidad

Coloca y retira la misma masa cinco veces. Registra:

- Valor.
- Error respecto a la referencia.
- Dispersión.
- Tiempo hasta estabilizar.

### Ejercicio 15.5 — Botón

Comprueba:

- Pulsación normal.
- Pulsación mantenida.
- Pulsación muy breve.
- Pulsación durante tara.

Explica cada resultado.

### Ejercicio 15.6 — Histéresis

Acércate a 500 g desde abajo y desde arriba. Registra la masa aproximada de cada
transición.

Repite alrededor de 1000 g.

### Ejercicio 15.7 — Desconexión

Con alimentación retirada, desconecta DOUT. Vuelve a alimentar y observa el
diagnóstico.

No cambies conexiones con el circuito energizado si existe riesgo de
cortocircuito.

---

## 16. Arquitectura y crítica

### Ejercicio 16.1

Enumera al menos diez responsabilidades contenidas en el `main.cpp` de `v0.1`.

### Ejercicio 16.2

¿Qué variables globales pertenecen conceptualmente al botón?

### Ejercicio 16.3

¿Qué elementos pertenecen conceptualmente al indicador?

### Ejercicio 16.4

¿Qué elementos pertenecen conceptualmente a la báscula?

### Ejercicio 16.5

¿Por qué separar responsabilidades puede mejorar el código sin añadir ninguna
capacidad visible?

### Ejercicio 16.6

¿Qué dependencia directa impide sustituir fácilmente la biblioteca de Bogde?

### Ejercicio 16.7

Relaciona cada limitación con un hito posterior:

```text
archivo monolítico
factor no persistente
sin VERY_LOW
dependencia Bogde
dependencia Arduino
sin pruebas nativas
tara insegura al arrancar
```

### Ejercicio 16.8

¿Por qué no sería buena idea comenzar el proyecto directamente con todas las
capas finales si todavía no sabemos si la mecánica mide correctamente?

---

## 17. Autoevaluación final

Marca cada casilla cuando puedas explicarla con tus propias palabras:

- [ ] Puedo reconstruir los siete commits.
- [ ] Puedo explicar `lib_deps`.
- [ ] Puedo diferenciar clase, objeto y método.
- [ ] Puedo seguir `read()` hasta los pines.
- [ ] Puedo calcular cuentas netas.
- [ ] Puedo calcular un factor.
- [ ] Puedo diferenciar tara y calibración.
- [ ] Puedo explicar el signo del factor.
- [ ] Puedo explicar el debounce.
- [ ] Puedo explicar el rollover de `millis()`.
- [ ] Puedo predecir la histéresis.
- [ ] Puedo explicar `LEVEL_UNKNOWN`.
- [ ] Puedo identificar operaciones bloqueantes.
- [ ] Puedo diagnosticar fallos por capas.
- [ ] Puedo justificar la refactorización de `v0.2`.
