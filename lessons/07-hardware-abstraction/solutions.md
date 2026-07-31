# Soluciones — Lección 07

## 1. Historia y alcance

### Solución 1.1

Inicial: `v0.5-custom-hx711-driver`. Final: `v0.6-project-hal`.

### Solución 1.2

```text
7f837ba → diseño
5a4d3c1 → GPIO HAL
b0c690f → tiempo y región crítica
7e6b19d → adaptador HX711
99de459 → LED físicos
d7d02fe → botón
5d9c3f8 → indicadores temporales
c9aa4e5 → tiempo de aplicación
879c535 → alineación de tipos
d9076b4 → validación
```

### Solución 1.3

Fija alcance, contratos, orden, riesgos y criterio de terminado antes de que
los detalles de implementación conviertan «crear una HAL» en una reescritura
indefinida.

### Solución 1.4

GPIO, tiempo y regiones críticas.

### Solución 1.5

Por ejemplo: retirar Arduino, sustituir `setup()`/`loop()`, abstraer Serial,
abstraer EEPROM, cambiar la máquina de estados o añadir STM32.

### Solución 1.6

Es una refactorización arquitectónica. Pretende cambiar cómo se obtienen los
servicios de hardware, no qué hace el producto. Una diferencia visible podría
ser una regresión.

### Solución 1.7

`hx711_driver.c`.

### Solución 1.8

Separar hitos reduce variables. Primero se crea y valida la costura usando el
backend conocido; después los tests aprovechan esa costura. Si ambos fallasen a
la vez sería más difícil saber si el defecto está en la HAL o en el test.

---

## 2. Interfaz, backend y adaptador

### Solución 2.1

Contrato que expresa operaciones y tipos que los consumidores pueden usar sin
conocer la implementación concreta.

### Solución 2.2

Unidad de implementación que traduce el contrato HAL a una plataforma, API o
registros concretos.

### Solución 2.3

Pieza que traduce las operaciones específicas esperadas por el driver
`hx711_platform_*` a las primitivas generales `hal_*`.

### Solución 2.4

`hal_gpio.h` es interfaz; `hal_gpio_arduino.cpp`, backend;
`hx711_platform.c`, adaptador.

### Solución 2.5

Los gramos dependen de tara y calibración y pertenecen a `scale`. El adaptador
solo debe traducir operaciones de plataforma.

### Solución 2.6

Se perdería el aislamiento: portar, simular o cambiar GPIO exigiría editar el
driver y volver a validar lógica de protocolo mezclada con la plataforma.

### Solución 2.7

No. Elegir LED según peso es política de nivel. GPIO solo debe escribir el
nivel solicitado en el pin indicado.

### Solución 2.8

Cambiar la firma obliga a adaptar consumidores y posiblemente contratos de
test. Cambiar solo el backend conserva el código consumidor si la semántica del
contrato permanece.

---

## 3. Dirección de dependencias

### Solución 3.1

```text
aplicación
→ módulo de producto
→ interfaz HAL
→ backend
→ hardware
```

### Solución 3.2

La capa inferior quedaría acoplada a una política superior y no podría usarse
por otros módulos ni sustituirse limpiamente.

### Solución 3.3

El consumidor depende de una interfaz estable; el backend implementa esa
interfaz. Ninguno de los consumidores depende del backend concreto.

### Solución 3.4

Ejemplo incorrecto: `button.cpp` llama a `hal_gpio_read()`, mientras
`hal_gpio_read()` llama a `button_is_enabled()`. Ambas capas se necesitan para
compilar y la HAL conoce política de botón.

### Solución 3.5

No. Solo la medición HX711 usa driver y adaptador. Un LED o botón puede llamar
directamente a las interfaces HAL correspondientes.

### Solución 3.6

```text
indicador lógico
→ indicator_leds.cpp
→ hal_gpio_write
→ hal_gpio_arduino.cpp
→ digitalWrite
→ pin
```

### Solución 3.7

```text
app → scale → hx711_driver → hx711_platform → HAL → backends → HX711
```

### Solución 3.8

Una capa sin responsabilidad o sustitución real añade navegación, llamadas y
mantenimiento. Debe existir porque separa decisiones, no por contar más capas.

---

## 4. GPIO y tipos de pin

### Solución 4.1

Entrada, entrada con pull-up, salida, lectura y escritura.

### Solución 4.2

Un alias de `uint8_t`.

### Solución 4.3

No. En este caso ambos nombres designan el mismo tipo subyacente y pueden
convertirse de forma compatible.

### Solución 4.4

Documenta intención, centraliza la representación y permite cambiar la firma
de la HAL de forma más localizada.

### Solución 4.5

Evalúa `digitalRead(pin) == HIGH`; el resultado es `true` para alto y `false`
para bajo.

### Solución 4.6

El ternario convierte `true` en `HIGH` y `false` en `LOW` dentro del backend.
Las constantes Arduino no salen a la interfaz.

### Solución 4.7

Un byte puede no codificar toda la identidad. Habría que cambiar el tipo por
una estructura, dos valores o un identificador codificado y adaptar
configuración/backends.

### Solución 4.8

Con referencia común, un pin cercano a VCC debería corresponder a `true`; cerca
de GND, a `false`. Deben respetarse límites eléctricos y usar alta impedancia.

---

## 5. Pull-up y botón activo-bajo

### Solución 5.1

HIGH, representado como `true`.

### Solución 5.2

LOW, representado como `false`.

### Solución 5.3

Porque negar `false` produce `true`; esa rama expresa que el nivel bajo estable
inicia una pulsación.

### Solución 5.4

GPIO no sabe qué circuito ni polaridad funcional usa el consumidor. El mismo
nivel podría significar cosas distintas en otro botón o sensor.

### Solución 5.5

`stable_state`. Si el estado es `true`, no es LOW y el botón está liberado.

### Solución 5.6

El reposo se interpretaría como pulsación permanente y la pulsación real como
liberación. Debounce, eventos y hold quedarían invertidos.

### Solución 5.7

Detección de transiciones brutas, reinicio del tiempo, espera de estabilidad,
aceptación de una transición, un evento por pulsación y un hold por ciclo.

### Solución 5.8

Comprobar primero tensión liberado/pulsado, después pulsaciones con rebote real
y finalmente mantener más de tres segundos verificando un único evento largo.

---

## 6. Tiempo y rollover

### Solución 6.1

`uint32_t`.

### Solución 6.2

Fija exactamente 32 bits y no depende de la anchura de `unsigned long` en cada
arquitectura.

### Solución 6.3

No. Es un contador de tiempo desde el arranque con rollover normal.

### Solución 6.4

```text
0x00000018 - 0xFFFFFFF0 mod 2^32 = 0x28 = 40 ms
```

### Solución 6.5

La aritmética sin signo tiene semántica modular definida. Mezclar tipos o usar
un signo con overflow puede cambiar promociones y comportamiento.

### Solución 6.6

`delayMicroseconds()`.

### Solución 6.7

No. Sigue bloqueando hasta que el backend termina.

### Solución 6.8

Los pulsos necesitan una espera corta dentro de una transacción. Un parpadeo
largo debe conservar estado y devolver el control para que la aplicación siga
atendiendo otras tareas.

---

## 7. Regiones críticas

### Solución 7.1

`hal_critical_enter()` y `hal_critical_exit(previous_state)`.

### Solución 7.2

Para que el llamador conserve el estado anterior y pueda restaurarlo, en vez de
suponer que antes siempre estaban habilitadas las interrupciones.

### Solución 7.3

`SREG`.

### Solución 7.4

Después de `cli()` el bit global ya estaría borrado y no se sabría cómo estaba
al entrar.

### Solución 7.5

Activaría interrupciones aunque el llamador las hubiese deshabilitado antes.
Rompería regiones anidadas y contextos críticos exteriores.

### Solución 7.6

Solo debe guardar y devolver el valor; no depende de que sea un byte, SREG o
una representación concreta.

### Solución 7.7

La exterior guarda «habilitadas» y las apaga. La interior guarda
«deshabilitadas» y al salir conserva apagadas. La exterior restaura finalmente
«habilitadas». Cada nivel devuelve su propia fotografía.

### Solución 7.8

`PD_SCK`. Se evita que una interrupción alargue demasiado la fase HIGH y haga
que el HX711 interprete accidentalmente una orden de power-down.

---

## 8. C, C++ y cabeceras

### Solución 8.1

`__cplusplus`.

### Solución 8.2

Evita el name mangling C++ en esas declaraciones/definiciones para que C y C++
coincidan en el nombre enlazado.

### Solución 8.3

C++.

### Solución 8.4

No. Solo cambia el linkage. El cuerpo conserva las reglas de C++.

### Solución 8.5

C.

### Solución 8.6

La interfaz solo necesita tipos estándar. Incluir Arduino propagaría una
dependencia concreta a todos los consumidores y dificultaría tests nativos.

### Solución 8.7

Un error de enlazado por referencia indefinida al símbolo C esperado, aunque
exista otro símbolo C++ decorado con nombre fuente parecido.

### Solución 8.8

Los consumidores y backends pueden migrarse unidad por unidad. La misma
cabecera sirve a ambos lenguajes y evita una reescritura simultánea.

---

## 9. Migración del HX711

### Solución 9.1

Desaparece `hx711_platform_arduino.cpp` y aparece `hx711_platform.c`.

### Solución 9.2

`hal_gpio`, `hal_time` y `hal_critical`.

### Solución 9.3

Hace explícita la traducción entre el tipo de pin del puerto interno del driver
y el tipo semántico publicado por GPIO HAL.

### Solución 9.4

No. Solo convierte la representación. La validez física depende de
configuración y backend.

### Solución 9.5

Cada interfaz define su propio contenedor opaco. El adaptador transporta el
valor de una a otra sin que el driver conozca la representación HAL.

### Solución 9.6

Un test del driver puede proporcionar fakes de `hx711_platform_*` y controlar
exactamente DOUT, tiempo, pulsos y región crítica sin usar la HAL real.

### Solución 9.7

No. `hx711_driver.c` permanece sin cambios.

### Solución 9.8

Capturar `PD_SCK` y `DOUT` con analizador lógico antes/después, verificando 24
pulsos de datos, pulsos adicionales y anchuras compatibles.

---

## 10. Migración de módulos

### Solución 10.1

`pinMode()` y `digitalWrite()`.

### Solución 10.2

Son política de producto, no acceso al hardware. La rama debe conservar el
comportamiento y cambiar solo la fuente de tiempo/GPIO.

### Solución 10.3

`hal_time_millis()`.

### Solución 10.4

La decisión de imprimir cada `PRINT_PERIOD_MS`.

### Solución 10.5

Por `Serial`, `F()`, `delay()` y el entorno Arduino restante.

### Solución 10.6

Debounce, un evento por pulsación, hold único, tiempos configurables,
protección de puntero y ejecución no bloqueante.

### Solución 10.7

Si el estado interno/transiciones cambian con un fake correcto, sospechar de
política. Si la política recibe niveles o tiempos distintos a los solicitados,
sospechar del backend o adaptación.

### Solución 10.8

Probar una lectura/peso, tara, pulsación breve, hold de calibración, cada LED,
parpadeo VERY_LOW y patrón temporal de operación.

---

## 11. Backends y build

### Solución 11.1

`hal_gpio_arduino.cpp`.

### Solución 11.2

`hal_time_arduino.cpp`.

### Solución 11.3

`hal_critical_avr.c`.

### Solución 11.4

Ambos publicarían el mismo símbolo externo y el enlazador informaría de una
definición múltiple.

### Solución 11.5

Una referencia indefinida a `hal_time_millis` o `hal_time_delay_us` en el
enlazado.

### Solución 11.6

La configuración del sistema de build, en este proyecto los entornos y filtros
de PlatformIO.

### Solución 11.7

El compilador comprueba tipos, no que unidades, polaridad, rollover, pull-up o
efectos eléctricos coincidan con lo prometido.

### Solución 11.8

Ejemplos: `read` normaliza alto/bajo a bool; `write(true)` produce el nivel alto
documentado; la configuración pull-up habilita una resistencia interna sin
cambiar la dirección prevista.

---

## 12. Dependencias restantes y límites

### Solución 12.1

`main.cpp`, `app.cpp`, `calibration_storage.cpp`,
`hal_gpio_arduino.cpp` y `hal_time_arduino.cpp`; además PlatformIO selecciona
el framework.

### Solución 12.2

Porque todavía proporciona runtime, GPIO y tiempo de backends, Serial, EEPROM
y otras funciones usadas directamente.

### Solución 12.3

EEPROM mediante `calibration_storage.cpp`.

### Solución 12.4

La consola serie.

### Solución 12.5

No. Solo esa frontera evita dependencias concretas. El conjunto conserva otras
dependencias y necesita backends e inicialización para cada plataforma.

### Solución 12.6

Un byte basado en numeración Arduino quizá no pueda representar puerto y pin
de otra familia ni su modelo de configuración.

### Solución 12.7

Se inventan operaciones y semánticas sin casos reales, aumentando API, tests y
coste de backends, y puede descubrirse tarde que la abstracción no encaja.

### Solución 12.8

Puede añadir llamadas y conversiones. Se acepta porque la frecuencia y escala
del proyecto hacen pequeño el coste y el aislamiento mejora migración y tests.

---

## 13. Validación, deuda y siguiente etapa

### Solución 13.1

Ejemplos: inicio, HX711, tara, peso, botones, debounce, hold, LED, parpadeo,
patrones, salida serie y calibración persistente.

### Solución 13.2

Que en las comprobaciones realizadas no apareció una diferencia funcional
respecto a la versión anterior. No equivale a una demostración exhaustiva.

### Solución 13.3

Solo recorre entradas y tiempos concretos. Puede no provocar timeout, punteros
inválidos, rollover, secuencias extremas o estados raros.

### Solución 13.4

Están implementados, pero no existe una prueba física dedicada registrada; una
checklist histórica los marcó por error como completados.

### Solución 13.5

El repositorio de estudio reconstruye lo ocurrido. Cambiar ahora la historia
confundiría corrección posterior con validación original. La deuda se tratará
después como trabajo nuevo y trazable.

### Solución 13.6

`7dcaf4e — docs: define native unit test strategy`.

### Solución 13.7

Enlaza `button.cpp` con funciones falsas que devuelven niveles y tiempo
controlados. El test simula rebotes, pulsaciones y hold sin hardware.

### Solución 13.8

La arquitectura ya separa la lógica del mecanismo físico. Un fake puede ocupar
el mismo punto de sustitución que un backend real; no hay que reescribir el
módulo para hacerlo comprobable.
