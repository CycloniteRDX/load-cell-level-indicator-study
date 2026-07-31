# Soluciones — Lección 06

## 1. Historia y alcance

### Solución 1.1

Inicial: `v0.4-very-low-warning`. Final:
`v0.5-custom-hx711-driver`.

### Solución 1.2

```text
63ffd9b → diseño
b514fd0 → API pública
4dc331b → inicialización y ready
1f7ab8a → timeout
217efe6 → lectura de 24 bits
5d538c6 → canal y ganancia
e7af79d → potencia
18ff3f6 → integración en scale
36ce0aa → retirada de Bogde
1db15cf → validación y cierre
```

### Solución 1.3

Permite revisar alcance, responsabilidades, API, riesgos y pruebas antes de
mezclarlos con detalles de implementación. El diseño puede corregirse cuando
aún no existe código dependiente.

### Solución 1.4

Se sustituye `bogde/HX711`. Permanecen Arduino Core, PlatformIO, ATmega328P y la
placa Nano.

### Solución 1.5

Separar cambios reduce causas posibles. Primero se valida el protocolo propio
usando una plataforma conocida. Eliminar Arduino a la vez mezclaría driver,
GPIO, tiempo, interrupciones y arranque bare-metal.

### Solución 1.6

`scale` conserva `scale.h`.

### Solución 1.7

`app` depende del contrato de `scale`, no de Bogde. Como las firmas y
significados públicos se conservan, no necesita conocer la sustitución interna.

### Solución 1.8

Revela causalidad: primero contrato, después operaciones pequeñas, luego
integración y eliminación. En el tag final todas las decisiones aparecen
simultáneamente y es más difícil aislar el propósito de cada bloque.

---

## 2. Capas y responsabilidades

### Solución 2.1

```text
aplicación
→ scale
→ driver HX711
→ adaptador Arduino/AVR
→ HX711 físico
```

### Solución 2.2

La extensión de signo pertenece al driver porque interpreta el formato del
HX711. La conversión a gramos pertenece a `scale` porque usa tara y calibración.

### Solución 2.3

En `scale`. La tara es una referencia de la medida del producto, no una regla
del protocolo. Otro ADC también necesitaría una tara.

### Solución 2.4

No. La EEPROM conserva calibración y pertenece a almacenamiento o nivel
superior. El driver debe seguir sirviendo aunque se use otra política de
persistencia.

### Solución 2.5

Ejemplos:

```text
gramos       → permanece por encima; también sirve con NAU7802
tara         → permanece por encima
pulsos extra → desaparece o cambia; es específico del HX711
```

### Solución 2.6

No. Es un puerto interno del driver. La HAL completa y coherente de GPIO, tiempo
y otros servicios del proyecto empieza en `v0.6`.

### Solución 2.7

El driver implementa un dispositivo concreto. Una biblioteca es un paquete
reutilizable que puede incluir driver y utilidades. El adaptador traduce
operaciones abstractas del driver a una plataforma concreta.

### Solución 2.8

Acoplaría el protocolo a unidades, calibración y política de promedio. Cambiar a
otro ADC obligaría a reescribir lógica de producto y probarla de nuevo.

---

## 3. Interfaz C y enlace C++

### Solución 3.1

`hx711_driver.c` se compila como C. `scale.cpp` y
`hx711_platform_arduino.cpp` se compilan como C++.

### Solución 3.2

`__cplusplus`.

### Solución 3.3

Solicita linkage C para que el nombre del símbolo esperado desde C++ coincida
con el producido por la unidad C. Evita el name mangling C++ en esas funciones.

### Solución 3.4

El contrato debe ser coherente para todos los consumidores y para las
definiciones del adaptador. Centralizarlo en cabeceras evita declaraciones
manuales divergentes y también cubre llamadas C hacia funciones implementadas
en C++.

### Solución 3.5

No. El archivo y cuerpo siguen compilándose como C++. Solo cambia el linkage de
la función.

### Solución 3.6

`stdbool.h` aporta `bool`, `true` y `false` a C. `stdint.h` aporta tipos con
anchuras explícitas como `uint8_t` e `int32_t`.

### Solución 3.7

La API pública está destinada a otros módulos. La interfaz de plataforma es un
detalle interno del driver y no debe convertirse en dependencia de `app`.

### Solución 3.8

Un error de enlazado: referencia indefinida al símbolo esperado, aunque una
función con nombre fuente parecido exista en otro objeto.

---

## 4. Estructura, punteros y estados

### Solución 4.1

`data_pin`, `clock_pin`, `gain` e `initialized`.

### Solución 4.2

La dirección de memoria de la variable `hx711_device`.

### Solución 4.3

`device->gain` equivale a `(*device).gain`: desreferenciar el puntero y acceder
al campo de la estructura resultante.

### Solución 4.4

`device` da acceso al estado del periférico. `raw_value` señala dónde publicar
la medición. El primero puede leerse y modificarse; el segundo es salida.

### Solución 4.5

Que la función no modificará la estructura a través de ese puntero. No promete
que el hardware ni el tiempo permanezcan invariables.

### Solución 4.6

`NULL` no designa un objeto válido. Desreferenciarlo produce comportamiento
indefinido y normalmente termina en acceso inválido.

### Solución 4.7

La API admite dos estructuras distintas. La integración actual limita el uso al
declarar una sola `static hx711_t hx711_device` dentro de `scale.cpp`.

### Solución 4.8

Puede haber padding, alineación y un tamaño de `enum` decidido por ABI y flags.
Hay que medir con `sizeof` en la configuración real.

---

## 5. Inicialización y disponibilidad

### Solución 5.1

Validar puntero, marcar no inicializado, guardar pines, fijar A/128, configurar
DOUT entrada, configurar PD_SCK salida, escribir LOW, marcar inicializado y
devolver OK.

### Solución 5.2

Si la secuencia quedase incompleta, otras funciones rechazarían el objeto en vez
de usar un estado parcialmente configurado.

### Solución 5.3

`DOUT` es entrada para el microcontrolador. `PD_SCK` es salida.

### Solución 5.4

LOW.

### Solución 5.5

La plataforma devuelve `true` para HIGH y `false` para LOW. La negación produce
`true` precisamente cuando la señal activa-baja está en LOW.

### Solución 5.6

`false`. No permite distinguir puntero inválido de «conversión todavía no
lista».

### Solución 5.7

No. Solo demuestra que el software ejecutó la secuencia. La disponibilidad o
una lectura física aportan evidencia de respuesta.

### Solución 5.8

Con el montaje correctamente alimentado, observar DOUT con osciloscopio o
analizador: debe estar HIGH durante conversión y caer a LOW al estar lista. La
sonda debe compartir masa y respetar niveles.

---

## 6. Timeout y tiempo

### Solución 6.1

`is_ready()` consulta una vez y retorna `bool`. `wait_ready()` sondea hasta que
hay dato o vence y retorna un código.

### Solución 6.2

Porque mantiene el control dentro de un `while` y no permite que el llamador
avance mientras espera.

### Solución 6.3

`HX711_STATUS_TIMEOUT`.

### Solución 6.4

Entra en el bucle, calcula un transcurrido mayor o igual que cero y retorna
timeout en la primera iteración. Si ya estaba listo, no entra y retorna OK.

### Solución 6.5

```text
0x00000004 - 0xFFFFFFFA mod 2^32 = 10
```

### Solución 6.6

El sondeo puede observar el contador después del instante exacto por jitter o
duración de instrucciones. `>=` garantiza vencimiento aunque se salte el valor
exacto.

### Solución 6.7

Sí. Es busy-wait y puede ejecutar miles de consultas sin realizar otra tarea
hasta que venza.

### Solución 6.8

Con alimentación desconectada y conexiones preparadas de forma segura, arrancar
sin el módulo o retirar DOUT según un procedimiento controlado. Verificar que el
firmware detecta fallo en tiempo finito. Reconectar con el sistema apagado para
evitar transitorios o cortos.

---

## 7. Lectura y operaciones binarias

### Solución 7.1

Se leen 24 bits.

### Solución 7.2

MSB primero.

### Solución 7.3

```text
0 → recibir 1 → 1
1 << 1 = 10; recibir 0 → 10
10 << 1 = 100; recibir 1 → 101
101 << 1 = 1010; recibir 1 → 1011
1011 << 1 = 10110; recibir 0 → 10110
```

### Solución 7.4

`|` combina bits. `||` evalúa verdad lógica y produce verdadero o falso con
cortocircuito.

### Solución 7.5

Desplaza los bits acumulados y deja libre el bit 0 para el siguiente bit.

### Solución 7.6

Facilita desplazamientos y máscaras sin tratar temporalmente el patrón como
número negativo. El signo se interpreta solo después de completar la palabra.

### Solución 7.7

Solo después de leer los pulsos, salir de la región crítica y extender el signo.
Los errores previos dejan el destino sin modificar.

### Solución 7.8

DOUT y PD_SCK. Buscar DOUT LOW antes de leer, 24 pulsos de datos, pulsos extra,
duraciones HIGH seguras, nivel final LOW y bits correspondientes al resultado.

---

## 8. Signo de 24 bits

### Solución 8.1

`−8 388 608` y `8 388 607`.

### Solución 8.2

El bit 23, contando desde cero.

### Solución 8.3

```text
0x000001 → 1
0x7FFFFF → 8 388 607
0xFFFFFF → -1
```

### Solución 8.4

`0xFF800000`, que representa `−8 388 608` en `int32_t`.

### Solución 8.5

`16 777 215` como `uint32_t`, en vez de `−1`.

### Solución 8.6

`0x00800000UL` aísla el bit 23. `0xFF000000UL` pone a uno los bits 31 a 24 para
extender un negativo.

### Solución 8.7

Sin extensión, los patrones negativos aparecerían como grandes positivos. La
serie negativa estable y coherente con carga respalda la interpretación
correcta.

### Solución 8.8

`0x000000`, `0x000001`, `0x7FFFFF`, `0x800000` y `0xFFFFFF`. Cubren cero,
positivo pequeño, máximo positivo, mínimo negativo y menos uno.

---

## 9. Región crítica y plataforma

### Solución 9.1

Puede interrumpir mientras PD_SCK está HIGH y alargar ese nivel más de 60 µs,
que el HX711 interpreta como power-down.

### Solución 9.2

`SREG`.

### Solución 9.3

Si ya estaban deshabilitadas, `sei()` cambiaría el estado del llamador. Restaurar
SREG conserva el estado previo.

### Solución 9.4

El byte de SREG ensanchado y transportado como el tipo opaco
`hx711_platform_critical_state_t`.

### Solución 9.5

ISR de temporización, recepción serie y cualquier periférico atendido por
interrupciones. Se retrasan, no necesariamente se pierden si el hardware y los
buffers lo toleran.

### Solución 9.6

```text
configure_input  → pinMode(INPUT)
configure_output → pinMode(OUTPUT)
read_pin         → digitalRead
write_pin        → digitalWrite
millis           → millis
delay_us         → delayMicroseconds
critical         → SREG + cli/restauración
```

### Solución 9.7

Solo depende de un contrato C abstracto y del protocolo. El adaptador incluye
Arduino y registros AVR concretos.

### Solución 9.8

Reimplementar GPIO, tiempo, microesperas y región crítica con STM32 HAL, LL o
registros, manteniendo preferiblemente `hx711_driver.c` y su cabecera.

---

## 10. Canal y ganancia

### Solución 10.1

```text
25 → A, 128
26 → B, 32
27 → A, 64
```

### Solución 10.2

Representan uno, dos o tres pulsos adicionales. El bucle usa directamente el
valor del enum.

### Solución 10.3

Canal A, ganancia 128.

### Solución 10.4

A la conversión siguiente.

### Solución 10.5

Valida puntero, inicialización y ganancia; retorna si ya coincide; guarda la
anterior; escribe la nueva; lee y descarta una conversión para emitir pulsos; si
falla restaura el campo; si funciona conserva la nueva.

### Solución 10.6

Porque el valor recibido se produjo con la selección anterior. Los pulsos al
final son los que programan la nueva.

### Solución 10.7

Cuando `hx711_read_raw()` no retorna OK. Restaura `device->gain` a
`previous_gain`.

### Solución 10.8

Usar enumeradores sin significado numérico y un `switch` privado:

```c
static uint8_t gain_to_pulses(hx711_gain_t gain);
```

Así cambiar el valor del enum no cambia silenciosamente el protocolo.

---

## 11. Potencia

### Solución 11.1

60 µs como mínimo.

### Solución 11.2

Da 10 µs de margen sobre el mínimo.

### Solución 11.3

LOW en PD_SCK.

### Solución 11.4

Canal A, ganancia 128.

### Solución 11.5

Si el estado deseado guardado no es A/128, hay que emitir al final de una
lectura los pulsos que configuran la próxima conversión.

### Solución 11.6

No puede validar la secuencia de llamadas ni rechazar lecturas mientras está
apagado. El estado software no modela esa condición.

### Solución 11.7

No según la evidencia narrativa. Están implementadas y compiladas, pero la
prueba dedicada sigue pendiente; la casilla marcada es contradictoria.

### Solución 11.8

Medir lectura y consumo iniciales, apagar, comprobar PD_SCK HIGH y reducción de
consumo, despertar, esperar dato válido, comprobar configuración y lectura, y
repetir varios ciclos documentando fallos.

---

## 12. Integración en `scale`

### Solución 12.1

`hx711_device`, `tare_offset` y `current_calibration_factor`.

### Solución 12.2

```text
cuentas netas = promedio bruto - offset
gramos = cuentas netas / factor
```

### Solución 12.3

Peso: 1. Tara: 20. Calibración: 20.

### Solución 12.4

```text
8 388 608 × 20 = 167 772 160
```

Es menor que `2 147 483 647`, máximo de `int32_t`. Debe considerarse también el
extremo positivo `8 388 607`, igualmente seguro.

### Solución 12.5

Se conserva. Solo se asigna `tare_offset = new_tare_offset` si el promedio
completo devuelve `true`.

### Solución 12.6

Se pierde si el fallo fue timeout, uso sin inicializar o argumento inválido. La
aplicación solo ve `false`.

### Solución 12.7

Conserva el comportamiento cooperativo: si no hay conversión, retorna sin
iniciar una espera. Con una muestra, la lectura posterior usa el dato ya listo.

### Solución 12.8

Después de la primera conversión disponible tendría que esperar nueve
conversiones adicionales, cada una con timeout. La llamada dejaría de ser
rápida y podría bloquear cerca del periodo de muestreo multiplicado por nueve.

---

## 13. Validación, diagnóstico y Git

### Solución 13.1

Aproximadamente 69 600 cuentas.

### Solución 13.2

```text
69 600 / 1500 = 46.4 cuentas/g
```

### Solución 13.3

El soporte era provisional y no se caracterizaron repetibilidad, linealidad,
deriva, montaje definitivo ni masas trazables. Es una comprobación funcional.

### Solución 13.4

La narrativa y limitaciones dicen que no se hizo la prueba dedicada, mientras
la checklist la marca completada. La ausencia de resultados específicos apoya
que la marca es un error.

### Solución 13.5

Resultados reproducibles y documentados: procedimiento, condiciones,
observaciones y medidas. Una casilla aislada no supera evidencia detallada
contraria.

### Solución 13.6

```bash
git log --oneline --reverse \
  v0.4-very-low-warning..v0.5-custom-hx711-driver
```

### Solución 13.7

Revisar `platformio.ini`, buscar includes/símbolos fuera de documentación,
limpiar el build y compilar sin el paquete:

```bash
git grep -n -i bogde v0.5-custom-hx711-driver -- ':!docs/**'
pio run -t clean
pio run -e nanoatmega328new
```

### Solución 13.8

Ejemplos:

```text
adaptador Arduino/AVR específico
→ crear HAL común y backend sustituible

funciones de plataforma locales al HX711
→ unificar GPIO, tiempo y crítica para todo el firmware

dificultad de simular hardware
→ inyectar backends falsos y preparar pruebas nativas
```
