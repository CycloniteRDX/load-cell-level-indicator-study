# Lección 06 — Driver HX711 propio

## Referencia histórica

Esta lección estudia la evolución real comprendida entre:

```text
v0.4-very-low-warning
```

y:

```text
v0.5-custom-hx711-driver
```

La referencia anterior exacta es:

```text
10c4f212bd565145e62c6aea1e7bb692d3dbd74d
```

La primera modificación de la etapa es:

```text
63ffd9b56baa4a2369ce772309035c813487437b
```

La referencia final exacta es:

```text
1db15cf6164c47b1c4d7a6f53b9a6f66b25849a4
```

El tag anotado `v0.5-custom-hx711-driver` tiene como objeto:

```text
9c0f0c323f4b407a15ed75344b61e10599036225
```

y apunta al commit final indicado arriba.

Hasta `v0.4`, el módulo `scale` delegaba la comunicación con el HX711 en la
biblioteca externa Bogde. La aplicación sabía pedir una inicialización, una
tara, una lectura en gramos o unas cuentas netas, pero el proyecto todavía no
poseía la lógica que convertía los niveles eléctricos de `DOUT` y `PD_SCK` en
un valor con signo de 24 bits.

`v0.5` responde a esta pregunta:

```text
¿podemos sustituir Bogde por un driver pequeño, escrito principalmente en C,
sin cambiar el comportamiento visible de la aplicación?
```

La respuesta se construye en diez commits:

| Orden | Commit | Papel en la etapa |
| ---: | --- | --- |
| 1 | `63ffd9b` | Define responsabilidades, API, riesgos y plan de validación |
| 2 | `b514fd0` | Publica tipos y funciones del driver |
| 3 | `4dc331b` | Implementa inicialización y consulta de disponibilidad |
| 4 | `1f7ab8a` | Añade espera finita con timeout |
| 5 | `217efe6` | Lee 24 bits, protege el reloj y extiende el signo |
| 6 | `5d538c6` | Implementa selección de canal y ganancia |
| 7 | `e7af79d` | Implementa apagado y encendido del HX711 |
| 8 | `18ff3f6` | Sustituye Bogde dentro de `scale` |
| 9 | `36ce0aa` | Elimina `bogde/HX711` de PlatformIO |
| 10 | `1db15cf` | Registra validación, limitaciones y cierre del hito |

La idea arquitectónica fundamental es:

```text
antes

app
└── scale
    └── Bogde HX711
        └── Arduino
            └── HX711 físico

después

app
└── scale
    └── hx711_driver.c
        └── hx711_platform_arduino.cpp
            └── Arduino + AVR
                └── HX711 físico
```

La interfaz entre `app` y `scale` permanece igual. Se sustituye una dependencia
interior sin obligar a reescribir la lógica de producto.

## Archivos de la lección

- `README.md`: explicación histórica, eléctrica, binaria y arquitectónica.
- `annotated-source/`: copia didáctica completa del firmware de
  `v0.5-custom-hx711-driver`.
- `exercises.md`: ejercicios graduados.
- `solutions.md`: soluciones razonadas.

La fuente anotada conserva las mismas declaraciones, sentencias ejecutables y
configuración activa que el tag. Los comentarios didácticos no pertenecen al
firmware de producción.

---

## 1. Objetivos de aprendizaje

Al terminar esta lección deberíamos poder explicar:

1. Qué diferencia hay entre aplicación, módulo `scale`, driver y adaptador de
   plataforma.
2. Por qué se diseñó la interfaz antes de escribir la implementación.
3. Qué responsabilidades pertenecen al driver y cuáles quedan fuera.
4. Por qué el driver principal se escribió en C.
5. Cómo un archivo C puede llamarse desde C++ y viceversa.
6. Qué resuelven `#ifdef __cplusplus` y `extern "C"`.
7. Cómo `hx711_t` conserva el estado de una instancia sin memoria dinámica.
8. Por qué las funciones reciben `hx711_t *`.
9. Qué diferencia existe entre un puntero de dispositivo y uno de salida.
10. Qué expresa `const hx711_t *`.
11. Cómo los códigos `hx711_status_t` separan las clases de error.
12. Qué significan eléctricamente `DOUT` y `PD_SCK`.
13. Por qué el HX711 está disponible cuando `DOUT` está en nivel bajo.
14. Qué hace `hx711_init()` y en qué orden.
15. Por qué `initialized` se pone primero a `false`.
16. Qué diferencia existe entre `hx711_is_ready()` y
    `hx711_wait_ready()`.
17. Por qué una espera con timeout sigue siendo bloqueante mientras dura.
18. Cómo la resta de enteros sin signo tolera el rollover.
19. Cómo se reciben 24 bits en orden MSB-first.
20. Qué hacen `<<=`, `|=`, `&` y las máscaras hexadecimales.
21. Cómo se extiende el signo desde 24 hasta 32 bits.
22. Por qué el rango es `−8 388 608` a `8 388 607`.
23. Por qué se deshabilitan temporalmente las interrupciones.
24. Por qué se guarda y restaura `SREG`.
25. Cómo los pulsos 25, 26 y 27 seleccionan la conversión siguiente.
26. Por qué `hx711_gain_t` usa los valores `1`, `2` y `3`.
27. Por qué cambiar la ganancia exige descartar una lectura.
28. Cómo funciona el rollback si esa lectura falla.
29. Cómo se entra y se sale de power-down.
30. Qué estado recupera el HX711 al despertar.
31. Qué dependencia sigue existiendo en `hx711_platform_arduino.cpp`.
32. Cómo `scale` reemplaza las operaciones de Bogde.
33. Cómo se calculan promedio, tara, cuentas netas y gramos.
34. Qué comportamientos se conservaron sin cambiar `app`.
35. Por qué eliminar `lib_deps` es una validación importante.
36. Qué se comprobó físicamente y qué no.
37. Cómo interpretar una contradicción documental histórica.
38. Qué limitaciones quedan para pruebas, portabilidad y robustez.
39. Qué preparó `v0.5` para la HAL de la siguiente lección.

---

## 2. Antes de programar: definir el problema

### 2.1 Una biblioteca ocultaba trabajo útil

Usar Bogde fue una buena decisión para llegar pronto a un producto mínimo. La
biblioteca ya resolvía:

- Configuración de pines.
- Comprobación de `DOUT`.
- Generación del reloj.
- Lectura de 24 bits.
- Conversión a número con signo.
- Selección de ganancia.
- Promedios.
- Tara.
- Conversión mediante un factor.

Eso permitió aprender primero la aplicación. Sin embargo, para comprender
drivers y preparar futuras plataformas era necesario recuperar control sobre
la capa inferior.

El objetivo no era demostrar que una biblioteca es mala. Era cambiar el objeto
de aprendizaje:

```text
v0.1–v0.4
→ aprender el producto apoyándose en una biblioteca

v0.5
→ aprender el protocolo sustituyendo esa biblioteca
```

### 2.2 No cambiar dos problemas a la vez

El hito conserva:

- Arduino Core.
- ATmega328P.
- Pines existentes.
- Interfaz pública de `scale`.
- Fórmula de calibración.
- Flujo de tara.
- EEPROM.
- Botones.
- Serial.
- Indicadores LED.

Solo se cambia la ruta que comunica `scale` con el HX711. Esta limitación de
alcance reduce el espacio de diagnóstico.

Si al mismo tiempo se hubiesen eliminado Arduino, cambiado la placa y
reescrito la aplicación, un fallo tendría muchas más causas posibles.

### 2.3 Diseño antes de implementación

El primer commit, `63ffd9b`, añade únicamente
`docs/hx711-driver-notes.md`. Define:

- Responsabilidades y exclusiones.
- API propuesta.
- Estructuras y códigos de estado.
- Interoperabilidad C/C++.
- Secuencia de lectura.
- Extensión de signo.
- Timeout.
- Selección de ganancia.
- Control de potencia.
- Archivos previstos.
- Orden de implementación.
- Pruebas físicas.
- Criterio de terminado.

Este commit no hace funcionar el hardware. Su valor es convertir una intención
vaga en un contrato revisable antes de que los detalles del código oculten las
decisiones.

---

## 3. Fronteras de responsabilidad

### 3.1 Qué pertenece al driver

El driver conoce:

- Pines de datos y reloj de su instancia.
- Estado de inicialización.
- Canal y ganancia deseados.
- Señal activa-baja de disponibilidad.
- Timeout de comunicación.
- Secuencia de pulsos.
- Orden de bits.
- Representación con signo.
- Entrada y salida de power-down.
- Errores de su propia operación.

### 3.2 Qué no pertenece al driver

El driver no conoce:

- Gramos.
- Masa de calibración.
- Factor cuentas/gramo.
- Offset de tara.
- Promedios de producto.
- EEPROM.
- Pulsadores.
- LED.
- Consola.
- Estados de nivel.

Esas responsabilidades viven en `scale`, almacenamiento o aplicación.

Un criterio práctico es:

```text
si el dato sigue teniendo sentido al sustituir HX711 por NAU7802 o ADS1232
→ probablemente pertenece por encima del driver

si describe pulsos, DOUT, PD_SCK o el formato de 24 bits del HX711
→ pertenece al driver
```

### 3.3 Driver, biblioteca y HAL no son sinónimos

| Término | Papel en esta etapa |
| --- | --- |
| Driver | Implementa el protocolo específico del HX711 |
| Biblioteca Bogde | Dependencia externa anterior |
| `scale` | Servicio de medida de alto nivel |
| Adaptador de plataforma | Traduce operaciones a Arduino/AVR |
| HAL del proyecto | Abstracción general todavía no creada en `v0.5` |

`hx711_platform.h` es una frontera local al driver. Anticipa una HAL, pero no es
todavía la HAL coherente de todo el firmware que aparecerá en `v0.6`.

---

## 4. La interfaz física del HX711

### 4.1 Del puente a un resultado digital

La célula produce una diferencia de tensión muy pequeña. El HX711 la amplifica,
la convierte y deja el resultado en un registro interno de 24 bits.

```text
tensión diferencial
→ PGA del HX711
→ conversión ADC
→ palabra de 24 bits
→ driver
→ int32_t
→ scale
→ cuentas netas
→ gramos
```

### 4.2 `DOUT`

`DOUT` es una salida del HX711 y cumple dos papeles:

1. Antes de leer, indica disponibilidad.
2. Durante los pulsos, entrega los bits.

| Nivel de `DOUT` | Interpretación antes de leer |
| --- | --- |
| HIGH | Conversión todavía no disponible |
| LOW | Conversión lista |

Por eso:

```c
return !hx711_platform_read_pin(device->data_pin);
```

La plataforma expresa HIGH como `true`. El operador `!` invierte la señal
activa-baja para que «listo» resulte `true`.

### 4.3 `PD_SCK`

`PD_SCK` es una salida del microcontrolador. Sirve para:

- Desplazar los 24 bits.
- Seleccionar canal y ganancia.
- Poner el integrado en power-down.
- Despertarlo.

Debe permanecer normalmente LOW. Si queda HIGH más de `60 µs`, el HX711 entra
en power-down. La señal de reloj tiene una segunda semántica dependiente del
tiempo.

### 4.4 No es SPI

El protocolo recuerda a un registro de desplazamiento, pero no es un periférico
SPI estándar:

- No existe `CS`.
- Solo hay una línea de datos de salida.
- `DOUT` también indica disponibilidad.
- Los pulsos adicionales seleccionan la próxima conversión.
- Mantener el reloj HIGH controla potencia.

La implementación mediante GPIO permite expresar estas reglas especiales.

---

## 5. Segundo commit: contrato público en C

### 5.1 Referencia

```text
b514fd0 — feat: add HX711 driver public interface
```

Añade `include/hx711_driver.h`. Todavía no existe ninguna definición. El
proyecto declara qué operaciones ofrecerá antes de escribir cómo funcionan.

### 5.2 Estado de una instancia

```c
typedef struct
{
    uint8_t data_pin;
    uint8_t clock_pin;
    hx711_gain_t gain;
    bool initialized;
} hx711_t;
```

La estructura reúne datos relacionados. El driver no necesita variables
globales propias ni `malloc()`.

```c
hx711_t hx711_device;
hx711_init(&hx711_device, 2U, 3U);
```

`&hx711_device` es la dirección de la estructura. Dentro de la función:

```c
device->gain
```

equivale conceptualmente a:

```c
(*device).gain
```

### 5.3 Puntero de dispositivo y puntero de salida

En:

```c
hx711_read_raw(&hx711_device, &raw_value);
```

los dos argumentos son direcciones, pero cumplen papeles distintos:

| Puntero | Papel |
| --- | --- |
| `device` | Acceder al estado y configuración |
| `raw_value` | Devolver al llamador el valor medido |

El código de estado usa el retorno ordinario. El dato se escribe mediante:

```c
*raw_value = (int32_t)raw_data;
```

Esto permite comunicar simultáneamente el resultado de la operación y el de la
medida.

### 5.4 `const hx711_t *`

`hx711_is_ready()` y `hx711_wait_ready()` prometen no modificar la estructura a
través del puntero. No significa que el HX711 físico no cambie; describe el
acceso al objeto C.

### 5.5 Códigos de estado

| Estado | Significado |
| --- | --- |
| `HX711_STATUS_OK` | Operación completada |
| `HX711_STATUS_INVALID_ARGUMENT` | Puntero o configuración no aceptada |
| `HX711_STATUS_NOT_INITIALIZED` | Secuencia de uso incorrecta |
| `HX711_STATUS_TIMEOUT` | El periférico no respondió a tiempo |

Un `bool` solo distinguiría éxito y fracaso. El `enum` conserva la causa.

### 5.6 Ganancia codificada como pulsos

```c
typedef enum
{
    HX711_GAIN_A_128 = 1,
    HX711_GAIN_B_32  = 2,
    HX711_GAIN_A_64  = 3
} hx711_gain_t;
```

Los valores se reutilizan después como número de pulsos adicionales. Es
compacto, aunque acopla intencionadamente la representación del `enum` al
protocolo.

---

## 6. Interoperabilidad entre C y C++

### 6.1 Dos lenguajes en el mismo firmware

```text
hx711_driver.c              → C
scale.cpp                   → C++
hx711_platform_arduino.cpp  → C++
```

Los objetos resultantes se enlazan en un mismo programa.

### 6.2 El problema del name mangling

C++ permite sobrecarga y codifica información en el símbolo enlazado. C no usa
ese esquema. La cabecera resuelve el contrato:

```c
#ifdef __cplusplus
extern "C" {
#endif

/* declaraciones */

#ifdef __cplusplus
}
#endif
```

Cuando compila C, `__cplusplus` no existe. Cuando compila C++, las declaraciones
reciben linkage C.

### 6.3 El adaptador también usa `extern "C"`

`hx711_platform_arduino.cpp` implementa funciones llamadas desde
`hx711_driver.c`:

```cpp
extern "C" void hx711_platform_write_pin(...)
```

Así puede utilizar Arduino C++ y publicar símbolos enlazables desde C.

### 6.4 Lo que `extern "C"` no hace

No convierte C++ en C, no sustituye una cabecera correcta y no vuelve
compatibles construcciones arbitrarias. Controla principalmente el linkage.

---

## 7. Tercer commit: inicialización y disponibilidad

### 7.1 Referencia

```text
4dc331b — feat: implement HX711 initialization and readiness check
```

Añade:

```text
src/hx711_driver.c
src/hx711_platform.h
src/hx711_platform_arduino.cpp
```

### 7.2 Secuencia de `hx711_init()`

1. Rechaza `device == NULL`.
2. Marca `initialized = false`.
3. Guarda los pines.
4. Selecciona A/128 como estado inicial.
5. Configura `DOUT` como entrada.
6. Configura `PD_SCK` como salida.
7. Fuerza `PD_SCK` LOW.
8. Marca `initialized = true`.
9. Devuelve `OK`.

Marcar primero la instancia como no inicializada evita confundir un estado
parcial con uno válido.

Las funciones de configuración no devuelven error. «Inicializada» significa que
se ejecutó la secuencia; la respuesta eléctrica se comprueba después.

### 7.3 Consulta instantánea

`hx711_is_ready()`:

- No espera.
- No modifica la estructura.
- Devuelve `false` para `NULL`.
- Devuelve `false` si no se inicializó.
- Lee el pin una vez.

Es adecuada para un superloop:

```text
¿hay dato?
├── no → seguir con otras tareas
└── sí → iniciar lectura
```

No distingue «todavía no listo» de «uso inválido». Las operaciones con
diagnóstico detallado usan `hx711_status_t`.

---

## 8. Cuarto commit: timeout finito

### 8.1 Referencia

```text
1f7ab8a — feat: add HX711 readiness timeout
```

### 8.2 Por qué no esperar para siempre

Un bucle ilimitado podría congelar el firmware si el módulo está desconectado,
sin alimentación, mal cableado o averiado. El timeout transforma ese bloqueo
infinito en un error observable.

### 8.3 Recorrido temporal

```c
const uint32_t start_time_ms = hx711_platform_millis();

while (!hx711_is_ready(device))
{
    const uint32_t elapsed_time_ms =
        hx711_platform_millis() - start_time_ms;

    if (elapsed_time_ms >= timeout_ms)
    {
        return HX711_STATUS_TIMEOUT;
    }
}
```

El código mide una diferencia, no espera una fecha absoluta.

### 8.4 Rollover

`uint32_t` trabaja módulo `2^32`. Si:

```text
inicio = 4 294 967 290
ahora  = 4
```

la resta sin signo produce `10`. Han transcurrido diez unidades aunque el
contador haya vuelto a cero.

### 8.5 Finito no significa no bloqueante

`hx711_wait_ready()` hace busy-wait. Retiene el flujo hasta disponibilidad o
timeout. Es bloqueante durante un tiempo acotado.

El proyecto usa:

- `hx711_is_ready()` para consultar y devolver inmediatamente.
- `hx711_wait_ready()` cuando ya decidió esperar una operación.

---

## 9. Quinto commit: lectura bruta de 24 bits

### 9.1 Referencia

```text
217efe6 — feat: implement raw HX711 reading
```

### 9.2 Validación previa

Antes de tocar el reloj:

1. Comprueba los dos punteros.
2. Comprueba `initialized`.
3. Comprueba la ganancia.
4. Espera disponibilidad hasta `1000 ms`.

Si falla, no escribe el parámetro de salida.

### 9.3 Acumulador sin signo

```c
uint32_t raw_data = 0U;
```

Aunque el dato final tenga signo, el montaje bit a bit se hace sobre un entero
sin signo. Los desplazamientos y máscaras quedan definidos como operaciones
binarias.

### 9.4 Orden MSB-first

En cada iteración:

```c
raw_data <<= 1U;

if (data_pin_is_high)
{
    raw_data |= 1U;
}
```

El desplazamiento abre un hueco a la derecha. El OR introduce el bit.

Ejemplo simplificado con `1011`:

| Bit | Antes | Tras `<< 1` | Resultado |
| ---: | ---: | ---: | ---: |
| 1 | `0000` | `0000` | `0001` |
| 0 | `0001` | `0010` | `0010` |
| 1 | `0010` | `0100` | `0101` |
| 1 | `0101` | `1010` | `1011` |

### 9.5 Formación de cada pulso

```text
PD_SCK HIGH
→ esperar 1 µs
→ leer DOUT
→ PD_SCK LOW
→ esperar 1 µs
```

Las llamadas Arduino añaden también su propio tiempo de ejecución.

### 9.6 Operadores

| Expresión | Función |
| --- | --- |
| `raw_data <<= 1U` | Desplaza los bits |
| `raw_data \|= 1U` | Pone a uno el bit 0 |
| `raw_data & mask` | Aísla bits de una máscara |
| `raw_data \|= 0xFF000000UL` | Pone a uno los ocho bits altos |

`|` y `&` no deben confundirse con `||` y `&&`.

---

## 10. Complemento a dos y extensión de signo

### 10.1 Rango de 24 bits

```text
mínimo = -2^23     = -8 388 608
máximo =  2^23 - 1 =  8 388 607
```

El bit 23 es el signo.

| Patrón | Interpretación |
| --- | ---: |
| `0x000000` | `0` |
| `0x000001` | `1` |
| `0x7FFFFF` | `8 388 607` |
| `0x800000` | `−8 388 608` |
| `0xFFFFFF` | `−1` |

### 10.2 Comprobar el signo

```c
if ((raw_data & 0x00800000UL) != 0U)
```

`0x00800000` tiene únicamente el bit 23 a uno.

### 10.3 Extender a 32 bits

```c
raw_data |= 0xFF000000UL;
```

Para un número negativo, los ocho bits nuevos deben ser unos:

```text
0xFFFFFF → 0xFFFFFFFF → -1
0x800000 → 0xFF800000 → -8 388 608
```

Para un positivo, los bits altos permanecen en cero. Finalmente:

```c
*raw_value = (int32_t)raw_data;
```

interpreta el patrón extendido como entero con signo.

En C estándar, convertir un `uint32_t` cuyo valor supera `INT32_MAX` a
`int32_t` produce un resultado definido por la implementación. En el objetivo
AVR-GCC de este proyecto, con representación de complemento a dos, el patrón se
interpreta como pretende el driver. Una biblioteca destinada a plataformas con
representaciones desconocidas debería documentar o evitar esa dependencia.

---

## 11. Región crítica y temporización

### 11.1 El riesgo de una interrupción

Una interrupción puede ocurrir entre poner `PD_SCK` HIGH y devolverlo a LOW. Si
su rutina tarda más de `60 µs`, el HX711 podría interpretar el HIGH como
power-down. La lectura quedaría corrompida.

### 11.2 Guardar antes de deshabilitar

El adaptador ejecuta:

```cpp
const uint8_t previous_state = SREG;
cli();
```

`SREG` es el registro de estado del AVR e incluye el bit global de
interrupciones. Al terminar:

```cpp
SREG = (uint8_t)previous_state;
```

restaura el contexto exacto.

### 11.3 Por qué no terminar siempre con `sei()`

Si el llamador ya tenía las interrupciones deshabilitadas, ejecutar `sei()` al
salir las habilitaría sin autorización. Guardar y restaurar permite usar el
driver dentro de otra región crítica.

### 11.4 Tipo opaco

```c
typedef uintptr_t hx711_platform_critical_state_t;
```

El driver transporta un estado sin conocer su representación. Hoy contiene el
byte `SREG`; otro backend podría usar otra forma.

### 11.5 Coste

Las interrupciones permanecen deshabilitadas durante:

```text
24 pulsos de datos
+
1 a 3 pulsos de selección
```

Durante ese intervalo se retrasan ISR, actualización de la base de tiempo y
recepción serie. Es corto, pero no gratuito. La elección prioriza que ningún
pulso HIGH se alargue accidentalmente.

---

## 12. Sexto commit: canal y ganancia

### 12.1 Referencia

```text
5d538c6 — feat: implement HX711 gain selection
```

### 12.2 Los pulsos configuran la próxima conversión

| Pulsos extra | Pulsos totales | Canal | Ganancia |
| ---: | ---: | :---: | ---: |
| 1 | 25 | A | 128 |
| 2 | 26 | B | 32 |
| 3 | 27 | A | 64 |

La selección no cambia el valor que acabamos de recibir. Define la conversión
siguiente:

```text
leer resultado de configuración anterior
→ enviar pulsos de nueva configuración
→ iniciar próxima conversión con la nueva configuración
```

### 12.3 Helper de validación

`hx711_gain_is_valid()` concentra los tres valores aceptados y tiene linkage
interno mediante `static`.

### 12.4 Idempotencia

Si se solicita la ganancia ya guardada, `hx711_set_gain()` devuelve `OK` sin
esperar ni generar pulsos.

### 12.5 Lectura descartada

El driver:

1. Guarda `previous_gain`.
2. Escribe la nueva ganancia en la estructura.
3. Llama a `hx711_read_raw()`.
4. Descarta el valor recibido.
5. Mantiene la configuración si hubo éxito.
6. Restaura el campo anterior si hubo error.

La lectura recibida todavía corresponde a la selección anterior. Sus pulsos
finales programan la siguiente.

### 12.6 Rollback

Si `read_raw()` retorna timeout antes de generar pulsos, el hardware no recibió
la nueva selección. Restaurar `device->gain` mantiene coherencia.

El rollback no puede deshacer señales físicas arbitrarias. Funciona aquí porque
los retornos de error ocurren antes de comenzar la secuencia de pulsos.

---

## 13. Séptimo commit: control de potencia

### 13.1 Referencia

```text
e7af79d — feat: implement HX711 power control
```

### 13.2 Power-down

```c
write LOW;
write HIGH;
delay 70 us;
```

El LOW inicial asegura un flanco definido. El HIGH se mantiene por encima del
mínimo de `60 µs` y queda alto al retornar.

### 13.3 Power-up

Bajar `PD_SCK` despierta el integrado. Tras despertar, el HX711 vuelve a canal A
con ganancia 128.

Si la estructura recuerda otra selección, se descarta una conversión para
emitir los pulsos que la restaurarán en la siguiente.

### 13.4 Estado no representado

`hx711_t` no posee un campo `powered_down`. El driver no puede rechazar dos
apagados consecutivos ni una lectura pedida mientras el pin continúa HIGH. Su
modelo de estado es suficiente para el hito, pero no representa toda la vida del
periférico.

### 13.5 Evidencia disponible

Las funciones se implementaron y compilaron. La aplicación normal no las usa y
la documentación narrativa indica que no hubo una prueba física dedicada de
ciclos repetidos.

```text
implementado según el protocolo
≠
validado físicamente
```

---

## 14. La capa de plataforma provisional

### 14.1 Contrato interno

`hx711_platform.h` ofrece:

- Configurar entrada y salida.
- Leer y escribir pines.
- Leer milisegundos.
- Esperar microsegundos.
- Entrar en región crítica.
- Restaurar región crítica.

`hx711_driver.c` solo conoce esas operaciones.

### 14.2 Implementación Arduino/AVR

| Operación | Implementación actual |
| --- | --- |
| Configurar pin | `pinMode()` |
| Leer pin | `digitalRead()` |
| Escribir pin | `digitalWrite()` |
| Tiempo en ms | `millis()` |
| Pausa en µs | `delayMicroseconds()` |
| Entrar en crítica | Guardar `SREG` + `cli()` |
| Salir de crítica | Restaurar `SREG` |

### 14.3 Protocolo portable no equivale a producto portable

La lógica C no incluye Arduino, pero el adaptador conserva:

- Arduino Core.
- Números de pin Arduino.
- Acceso digital Arduino.
- Temporización Arduino.
- Registro AVR.

La separación concentra la deuda. No la elimina todavía.

### 14.4 Punto de sustitución

La intención futura es reemplazar:

```text
hx711_platform_arduino.cpp
```

sin reescribir:

```text
hx711_driver.c
hx711_driver.h
```

La Lección 07 generalizará la idea con una HAL de proyecto.

---

## 15. Octavo commit: integración en `scale`

### 15.1 Referencia

```text
18ff3f6 — refactor: use custom HX711 driver in scale module
```

Es un refactor interno cuyo objetivo es conservar el comportamiento visible.

### 15.2 La interfaz pública no cambia

`scale.h` conserva las mismas siete funciones. Por eso `app.cpp` no cambia en
toda la etapa:

```text
cambia la implementación interna
→ el contrato se conserva
→ los clientes permanecen intactos
```

### 15.3 Estado que antes poseía Bogde

Antes:

```cpp
static HX711 hx711;
```

Después:

```cpp
static hx711_t hx711_device;
static int32_t tare_offset = 0;
static float current_calibration_factor = 1.0F;
```

`scale` asume explícitamente la instancia, la tara y el factor.

### 15.4 Inicialización

`scale_init()`:

1. Llama a `hx711_init()`.
2. Espera la primera conversión hasta `2000 ms`.
3. Reinicia la tara a cero.
4. Reinicia el factor a `1.0F`.

Después, `app_init()` carga el factor persistente o el respaldo y realiza la
tara inicial como antes.

### 15.5 Promedio

Bogde ofrecía el promedio. Ahora `scale_read_average_raw()`:

```text
lee cada int32_t
→ suma
→ divide por número de muestras
```

La configuración histórica es:

```text
TARE_SAMPLES        = 20
WEIGHT_SAMPLES      = 1
CALIBRATION_SAMPLES = 20
```

La magnitud máxima teórica acumulada para 20 muestras es:

```text
8 388 608 × 20 = 167 772 160
```

y cabe en `int32_t`. Si se aumentase mucho el número de muestras habría que
reevaluar el acumulador.

### 15.6 Tara transaccional simple

La tara se lee en una variable temporal. El offset anterior solo se reemplaza
si se obtienen todas las muestras. Al fallar se conserva, pero la función
devuelve `void` y el llamador no recibe diagnóstico.

### 15.7 Lectura de peso

```text
comprobar puntero
→ consultar DOUT sin esperar
→ leer/promediar
→ restar tara
→ dividir por factor
→ escribir gramos
```

Fórmulas:

```text
cuentas netas = media bruta - offset de tara

gramos = cuentas netas / factor de calibración
```

Con `WEIGHT_SAMPLES = 1`, la conversión ya estaba lista. Si se aumentase el
número, las muestras adicionales implicarían esperas finitas.

### 15.8 Cuentas netas para calibración

`scale_read_net_counts()` solicita un número explícito de muestras y puede
esperar cada conversión. La calibración acepta ese bloqueo porque es un flujo
controlado que necesita estabilidad.

### 15.9 De estados ricos a `bool`

El driver distingue argumento inválido, no inicializado y timeout. `scale`
reduce todos a `false`. Mantiene la interfaz simple, pero pierde detalle para
diagnóstico.

---

## 16. Noveno commit: eliminar Bogde

### 16.1 Referencia

```text
36ce0aa — chore: remove Bogde HX711 dependency
```

Elimina:

```ini
lib_deps =
    bogde/HX711
```

### 16.2 Orden de la migración

```text
crear driver
→ integrar driver
→ confirmar que no quedan símbolos de Bogde
→ eliminar dependencia
→ compilar en limpio
```

Una build incremental podría conservar objetos o paquetes anteriores. La
comprobación significativa incluye `pio run -t clean` o un entorno limpio.

El tag ya no declara Bogde, aunque tampoco fija una versión exacta de
`platform = atmelavr`.

---

## 17. Décimo commit: validación y cierre

### 17.1 Referencia

```text
1db15cf — docs: record custom HX711 driver validation
```

### 17.2 Lecturas físicas

Sin carga se registraron valores próximos a:

```text
-171353
-171276
-170999
-171151
-170963
```

Con `1.5 kg`:

```text
-102327
-102575
-102344
-102659
-102444
```

Tras retirar la carga:

```text
-172031
-172231
-172091
-172139
-172187
```

La diferencia aproximada fue `69 600 cuentas` y la sensibilidad provisional:

```text
69 600 / 1500 g ≈ 46.4 cuentas/g
```

No es calibración final porque el montaje mecánico era provisional.

### 17.3 Qué respalda la prueba

- Inicialización.
- Disponibilidad activa-baja.
- Orden de bits.
- Extensión de signo.
- Selección A/128.
- Respuesta coherente a una carga.
- Retorno aproximado después de descargar.
- Ausencia de timeout en uso normal.

Los números negativos coherentes son evidencia relevante de que la extensión de
signo funciona.

### 17.4 Integración

También se comprobaron tara, medida, promedio, calibración persistente, botón,
flujo Serial, LED y reinicio. Esto valida que el cambio interno no rompió el
contrato superior.

---

## 18. Una contradicción documental real

### 18.1 Las dos afirmaciones

La sección de limitaciones dice que power-down y power-up no recibieron una
prueba física dedicada. La checklist final marca esa prueba con `[x]`.

No pueden ser verdaderas simultáneamente.

### 18.2 Interpretación basada en evidencia

El resto del documento coincide con la primera afirmación:

- La aplicación normal no usa esas funciones.
- No se documentan ciclos.
- No aparecen medidas de consumo o recuperación.
- La limitación se repite.

La casilla marcada debe considerarse un error documental y la prueba permanece
pendiente.

### 18.3 Flujo correcto

No debemos cambiar la copia histórica ni fingir una prueba. En producción
correspondería:

```text
corregir la casilla en un commit posterior
→ o ejecutar y registrar realmente la prueba
```

La checklist orienta; la evidencia manda.

---

## 19. Memoria, tipos y representación

### 19.1 Estado en SRAM

En `scale.cpp` tienen duración estática:

```text
hx711_device
tare_offset
current_calibration_factor
```

No debe calcularse `sizeof(hx711_t)` sumando campos sin comprobar padding y
tamaño del `enum` en la ABI real.

### 19.2 Variables automáticas

Índices, códigos, acumuladores y temporales suelen vivir en pila o registros y
dejan de existir al regresar.

### 19.3 Tipos

| Tipo | Uso principal |
| --- | --- |
| `uint8_t` | Pines, muestras, índices y pulsos pequeños |
| `uint32_t` | Tiempo, acumulación binaria y máscaras |
| `int32_t` | Lectura HX711 con signo y tara |
| `float` | Factor, cuentas netas públicas y gramos |

### 19.4 `NULL` frente a `nullptr`

`scale.cpp` cambia `nullptr` por `NULL` al aproximarse a una interfaz C. El
archivo sigue siendo C++ y podría usar `nullptr`; el cambio no era obligatorio.
El driver C sí necesita `NULL`.

### 19.5 Por qué no aparece `volatile`

Ninguna ISR modifica `hx711_t`. El pin se consulta mediante una función que
accede al hardware. Añadir `volatile` al acumulador no mejora el protocolo.

Los registros AVR declarados por sus cabeceras ya poseen el tratamiento
adecuado.

---

## 20. Flujo completo de una medida

```text
loop()
→ app_update()
→ scale_read_weight(&weight)
→ hx711_is_ready(&device)
→ hx711_platform_read_pin(DOUT)
→ digitalRead()
```

Si hay conversión:

```text
leer 24 bits
→ emitir 1 pulso para A/128
→ restaurar SREG
→ extender signo
→ restar tara
→ dividir por factor
→ entregar gramos
```

El dato cambia de representación:

```text
nivel del pin
→ bit
→ uint32_t
→ int32_t
→ promedio
→ cuentas netas
→ float gramos
```

Si `DOUT` está HIGH durante operación normal, `scale_read_weight()` devuelve
`false` inmediatamente y `app` continúa.

En tara o calibración, un timeout invalida el promedio y evita un bloqueo
infinito.

---

## 21. Errores frecuentes al interpretar el driver

### 21.1 «Ganancia 128 significa 128 pulsos»

No. Significa ganancia analógica 128 y un pulso adicional.

### 21.2 «Los pulsos extra afectan al dato recién leído»

No. Configuran el siguiente.

### 21.3 «El HX711 entrega un `int32_t`»

No. Entrega 24 niveles binarios; el driver construye el entero.

### 21.4 «Timeout significa no bloqueante»

No. Significa bloqueo finito.

### 21.5 «`extern "C"` convierte C++ en C»

No. Controla linkage.

### 21.6 «Restaurar con `sei()` siempre sirve»

No si las interrupciones estaban deshabilitadas antes.

### 21.7 «La capa de plataforma ya elimina Arduino»

No. Lo concentra en un archivo.

### 21.8 «Compilar valida el protocolo»

No. Faltan niveles eléctricos, orden temporal y respuesta real.

### 21.9 «La checklist demuestra la prueba de potencia»

No cuando contradice la evidencia narrativa.

---

## 22. Limitaciones de `v0.5`

- No hay pruebas unitarias simuladas del protocolo.
- El adaptador incluye Arduino y `SREG` de AVR.
- `scale` reduce códigos detallados a `bool`.
- `scale_tare()` no comunica su fallo.
- La estructura no recuerda estado de potencia.
- `digitalWrite()` añade coste y variabilidad.
- El acumulador de 32 bits depende del número de muestras.
- La aplicación integra una sola instancia.
- Solo utiliza A/128.
- Power-down/power-up no tienen prueba física dedicada.
- El montaje no tiene caracterización metrológica final.

Una plataforma falsa debería registrar pulsos, suministrar bits, simular
timeout y comprobar signo, selección, rollback y potencia.

---

## 23. Alternativas de diseño

### 23.1 Mantener Bogde

Reduce código y riesgo, pero oculta el protocolo que se pretende aprender.

### 23.2 Clase C++ propia

Sería válida, pero practicaría menos directamente structs, punteros y enlace C.

### 23.3 Estado global dentro del driver

Simplificaría firmas, pero impediría varias instancias y dificultaría pruebas.

### 23.4 Callbacks en cada `hx711_t`

Aumentarían inyección y portabilidad, pero también tamaño y complejidad. `v0.5`
elige funciones de plataforma globales.

### 23.5 Registros AVR desde el principio

Mezclarían protocolo HX711 y aprendizaje de GPIO/timers AVR. El roadmap los
separa deliberadamente.

### 23.6 Periférico SPI

La disponibilidad activa-baja, la selección posterior y power-down hacen más
claro el bit-banging explícito que forzar una transacción SPI convencional.

---

## 24. Validación práctica

### 24.1 Historial

```bash
git log --oneline --reverse \
  v0.4-very-low-warning..v0.5-custom-hx711-driver
```

Debe mostrar los diez commits.

### 24.2 Diferencia total

```bash
git diff --stat \
  v0.4-very-low-warning..v0.5-custom-hx711-driver
```

Afecta a:

```text
docs/hx711-driver-notes.md
docs/project-seed.md
include/hx711_driver.h
platformio.ini
src/hx711_driver.c
src/hx711_platform.h
src/hx711_platform_arduino.cpp
src/scale.cpp
```

### 24.3 Compilación limpia

```bash
git switch --detach v0.5-custom-hx711-driver
pio run -t clean
pio run -e nanoatmega328new
```

Debe hacerse en una copia, worktree o estado sin cambios pendientes.

### 24.4 Analizador lógico

Observar `DOUT` y `PD_SCK` permite comprobar:

- `DOUT` cae antes de leer.
- Existen 25 pulsos con A/128.
- Cada HIGH dura mucho menos de `60 µs`.
- `PD_SCK` queda LOW.
- Los bits reconstruidos coinciden con la trama.

### 24.5 Casos de signo

```text
0x000000 → 0
0x000001 → 1
0x7FFFFF → 8388607
0x800000 → -8388608
0xFFFFFF → -1
```

### 24.6 Integración física

1. Arrancar.
2. Observar cuentas sin carga.
3. Aplicar una masa.
4. Comprobar cambio coherente.
5. Ejecutar tara.
6. Reiniciar y cargar calibración.
7. Ejecutar calibración por Serial.
8. Observar los LED.

### 24.7 Prueba de potencia pendiente

Para cerrarla se necesita ejecutar apagado, verificar `PD_SCK` HIGH y consumo,
despertar, esperar conversión válida, comprobar configuración y repetir ciclos.

### 24.8 Fuente anotada

Al retirar solo comentarios y espacios, cada token debe coincidir con el tag.
La explicación no autoriza a modernizar silenciosamente el código histórico.

---

## 25. Práctica guiada con Git

### 25.1 Diseño

```bash
git show 63ffd9b -- docs/hx711-driver-notes.md
```

### 25.2 API antes de implementación

```bash
git show b514fd0:include/hx711_driver.h
git show 4dc331b:src/hx711_driver.c
```

### 25.3 Timeout aislado

```bash
git diff 4dc331b..1f7ab8a -- src/hx711_driver.c
```

### 25.4 Trama y región crítica

```bash
git diff 1f7ab8a..217efe6 -- \
  src/hx711_driver.c \
  src/hx711_platform.h \
  src/hx711_platform_arduino.cpp
```

### 25.5 Ganancia

```bash
git diff 217efe6..5d538c6 -- src/hx711_driver.c
```

### 25.6 Integración

```bash
git diff v0.4-very-low-warning..18ff3f6 -- src/scale.cpp
```

`scale.h` y `app.cpp` no cambian.

### 25.7 Ausencia de Bogde ejecutable

```bash
git grep -n -i bogde v0.5-custom-hx711-driver -- ':!docs/**'
```

### 25.8 Tag anotado

```bash
git cat-file -t v0.5-custom-hx711-driver
git cat-file -p v0.5-custom-hx711-driver
git rev-list -n 1 v0.5-custom-hx711-driver
```

---

## 26. Criterio para terminar la lección

Podemos considerar dominada la etapa cuando seamos capaces de:

1. Dibujar las capas desde `app` hasta el HX711.
2. Clasificar responsabilidades en driver o `scale`.
3. Explicar por qué se documentó el diseño primero.
4. Declarar una `hx711_t` y pasar su dirección.
5. Diferenciar `device`, `&device`, `*pointer` y `pointer->field`.
6. Explicar `const hx711_t *`.
7. Seguir `extern "C"` en cabecera y adaptador.
8. Predecir códigos de estado.
9. Explicar por qué DOUT LOW significa listo.
10. Recorrer `hx711_init()`.
11. Distinguir consulta y espera finita.
12. Explicar el rollover.
13. Reconstruir una trama MSB-first.
14. Usar desplazamiento, OR y AND.
15. Extender `0x800000` y `0xFFFFFF`.
16. Justificar la región crítica.
17. Explicar la restauración de `SREG`.
18. Relacionar pulsos 25–27 con canal y ganancia.
19. Explicar la configuración de la siguiente conversión.
20. Justificar lectura descartada y rollback.
21. Describir power-down y power-up.
22. Identificar la ausencia de estado de potencia.
23. Explicar `hx711_platform.h`.
24. Señalar la dependencia Arduino/AVR restante.
25. Reconstruir promedio, tara y gramos.
26. Explicar por qué `app.cpp` no cambia.
27. Justificar la eliminación de `lib_deps`.
28. Interpretar las lecturas físicas.
29. Separar protocolo y metrología.
30. Detectar la contradicción de la prueba de potencia.
31. Proponer pruebas simuladas.
32. Recuperar y comparar los diez commits.
33. Relacionar las limitaciones con `v0.6`.

---

## 27. Fuentes primarias y referencias

### Historial del proyecto

- [Repositorio de producción](https://github.com/CycloniteRDX/load-cell-level-indicator).
- [Diseño, `63ffd9b`](https://github.com/CycloniteRDX/load-cell-level-indicator/commit/63ffd9b56baa4a2369ce772309035c813487437b).
- [Interfaz, `b514fd0`](https://github.com/CycloniteRDX/load-cell-level-indicator/commit/b514fd07c8b5a8494f456d3509fe49130e6a1a83).
- [Inicialización, `4dc331b`](https://github.com/CycloniteRDX/load-cell-level-indicator/commit/4dc331b7c27af68a95fb801393ccaa3eee166a00).
- [Timeout, `1f7ab8a`](https://github.com/CycloniteRDX/load-cell-level-indicator/commit/1f7ab8aeea51501cd7b66d8bf3f39c3991e8d6c4).
- [Lectura, `217efe6`](https://github.com/CycloniteRDX/load-cell-level-indicator/commit/217efe6279da594997f1d6c6536bce1790168629).
- [Ganancia, `5d538c6`](https://github.com/CycloniteRDX/load-cell-level-indicator/commit/5d538c6f7e1b16ed81aa41e2d43cd3d019ed921d).
- [Potencia, `e7af79d`](https://github.com/CycloniteRDX/load-cell-level-indicator/commit/e7af79de2e995d991f61574a69595479180df57a).
- [Integración, `18ff3f6`](https://github.com/CycloniteRDX/load-cell-level-indicator/commit/18ff3f6d54c575b201a8f0d36a1d9951f4ba7506).
- [Eliminación de Bogde, `36ce0aa`](https://github.com/CycloniteRDX/load-cell-level-indicator/commit/36ce0aa40200429ec2da7fd47d2254e7a12bbce4).
- [Validación, `1db15cf`](https://github.com/CycloniteRDX/load-cell-level-indicator/commit/1db15cf6164c47b1c4d7a6f53b9a6f66b25849a4).

### Hardware y lenguaje

- [Datasheet HX711 de Avia Semiconductor](https://cdn.sparkfun.com/datasheets/Sensors/ForceFlex/hx711_english.pdf).
- [Datasheet del ATmega328P](https://ww1.microchip.com/downloads/en/DeviceDoc/Atmel-42735-8-bit-AVR-Microcontroller-ATmega328-328P_Datasheet.pdf).
- [ArduinoCore-avr](https://github.com/arduino/ArduinoCore-avr).
- [Tipos enteros de anchura fija en C](https://en.cppreference.com/w/c/types/integer).
- [Linkage de lenguaje en C++](https://en.cppreference.com/w/cpp/language/language_linkage).

El datasheet define el protocolo. El comportamiento exacto de la versión lo
determina el código recuperado del tag.

---

## 28. Resumen

`v0.5` sustituye una dependencia externa por una cadena propia:

```text
aplicación estable
→ scale estable hacia arriba
→ driver C nuevo hacia abajo
→ adaptador Arduino/AVR provisional
→ HX711
```

Escribir un driver exige definir estado, contrato, errores, tipos, orden
temporal, formato binario, signo, configuración diferida, regiones críticas,
responsabilidades y validación.

La transformación es:

```text
antes:
pedir a una biblioteca una medida

después:
poseer y comprender el camino
desde DOUT/PD_SCK hasta las cuentas ADC
```

La deuda queda localizada:

```text
hx711_driver.c ya no conoce Arduino
pero hx711_platform_arduino.cpp sí
```

La Lección 07 estudiará `v0.6-project-hal`: una abstracción común para que la
separación de plataforma deje de ser local al HX711 y pase a toda la
arquitectura.
