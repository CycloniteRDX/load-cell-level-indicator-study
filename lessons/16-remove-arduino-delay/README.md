# Lección 16 — Espera sin Arduino

## Referencia histórica

Esta lección estudia la evolución real comprendida entre:

```text
v0.14-direct-avr-uart
```

y:

```text
v0.15-remove-arduino-delay
```

La referencia anterior exacta es:

```text
5ee6f9f17163e567b9ac75a10e92c163b1771242
```

La primera modificación de la etapa es el ajuste documental:

```text
f6d2afe63224d8e2c66e4e2206216cb19ece85e4
```

La estrategia de eliminación de `delay()` comienza en:

```text
90a01ba3f8f65febc125d271da77848eff091880
```

La referencia final exacta es:

```text
a20ab4fdd0595ce1a2a6b3c1c2d54f00244eca7f
```

El tag anotado `v0.15-remove-arduino-delay` tiene como objeto:

```text
a48e4449509e323455d1608fb6c115be0f130a52
```

y apunta al commit final indicado arriba.

La etapa real contiene siete commits:

| Orden | Commit | Tipo | Papel en la etapa |
| ---: | --- | --- | --- |
| 1 | `f6d2afe` | Documentación | Corrige memoria histórica y formato UART |
| 2 | `90a01ba` | Diseño | Define la estrategia para retirar `delay()` |
| 3 | `bd26d8d` | Implementación | Añade `hal_time_delay_ms()` |
| 4 | `42904f6` | Test | Añade el fake y seis pruebas nativas |
| 5 | `6bdd881` | Refactor | Migra las tres esperas de `app.cpp` |
| 6 | `407c156` | Documentación | Registra build y validación física |
| 7 | `a20ab4f` | Merge | Integra `feature/remove-arduino-delay` |

La idea arquitectónica central es:

```mermaid
flowchart TD
    A["app.cpp"] --> B["hal_time_delay_ms()"]
    B --> C["hal_time_millis()"]
    C --> D["hal_time_avr.c"]
    D --> E["Timer1 + ISR"]
```

La fuente del tiempo pasa a ser completamente propiedad del proyecto dentro de
`app.cpp`. La operación sigue siendo bloqueante: esta etapa cambia quién
proporciona la espera, no rediseña el flujo de la aplicación.

## Archivos de la lección

- `README.md`: historia, algoritmo, temporización, límites y validación.
- `annotated-source/`: firmware, configuración y ocho suites de `v0.15`.
- `exercises.md`: 104 ejercicios graduados.
- `solutions.md`: 104 soluciones razonadas.

La fuente anotada contiene 64 archivos de código o configuración. Conserva las
directivas, declaraciones, sentencias y valores efectivos del tag. Los
comentarios educativos pertenecen únicamente al repositorio de estudio.

---

## 1. Objetivos de aprendizaje

Al terminar esta lección deberíamos poder explicar:

1. Qué dependencia de Arduino quedaba en `app.cpp`.
2. Por qué retirar `delay()` no equivale a retirar todo Arduino.
3. Qué contrato añade `hal_time_delay_ms()`.
4. Por qué la implementación común vive fuera del backend AVR.
5. Cómo funciona una espera ocupada basada en un contador.
6. Qué diferencia existe entre bloquear el superloop y bloquear interrupciones.
7. Por qué Timer1 debe continuar interrumpiendo durante la espera.
8. Por qué una lectura de 32 bits sigue necesitando atomicidad en AVR.
9. Cómo se calcula tiempo transcurrido con resta unsigned.
10. Por qué el cálculo sigue funcionando al desbordar `uint32_t`.
11. Qué significa detenerse en el límite exacto.
12. Por qué también es correcto saltar más allá del límite.
13. Qué precisión real ofrece un contador de un milisegundo.
14. Por qué una espera de cero no consulta el reloj.
15. Qué precondiciones evitan un bloqueo infinito.
16. Por qué no debe llamarse desde una ISR.
17. Cuándo usar `hal_time_delay_ms()` y `hal_time_delay_us()`.
18. Qué ocurre con Timer0 después de retirar `delay()`.
19. Qué tres llamadas se migran en `app.cpp`.
20. Por qué los dos bucles fatales siguen siendo infinitos.
21. Qué ocurre con botones y USART durante la espera inicial.
22. Por qué la tara posterior descarta comandos acumulados.
23. Qué parte de la aplicación ya no conoce Arduino.
24. Qué dependencia permanece en `main.cpp`.
25. Cómo sustituye el fake a `hal_time_millis()` mediante enlazado.
26. Qué controla `time_step`.
27. Qué controla `reads_per_time_value`.
28. Qué diferencia hay entre el último valor devuelto y el siguiente.
29. Qué demuestran las seis pruebas nuevas.
30. Qué no pueden demostrar las pruebas nativas.
31. Cómo selecciona PlatformIO solo `hal_time_delay.c`.
32. Por qué la suite no compila `hal_time_avr.c`.
33. Cómo aumenta la regresión de 171 a 177 tests.
34. Qué validó la prueba física sobre el Nano.
35. Por qué la SRAM permanece en 203 bytes.
36. Por qué la Flash disminuye 98 bytes.
37. Qué deuda documental repara `f6d2afe`.
38. Qué pequeño defecto editorial conserva ese commit.
39. Qué alternativas no bloqueantes quedan para el futuro.
40. Por qué el siguiente hito puede reemplazar el punto de entrada.

Comprobación:

- [ ] Puedo distinguir dependencia temporal, bloqueo del superloop y framework.

---

## 2. El primer commit vuelve a ser documental

`f6d2afe` es descendiente directo de `v0.14` y modifica tres documentos, no el
firmware ejecutable. Completa los valores históricos que faltaban en las notas
de EEPROM, corrige de 12.606 a 12.620 bytes la Flash del hito anterior a la HAL
de almacenamiento y repara dos bloques sin cerrar de las notas USART.

El efecto sobre el documento UART merece precisión. El commit permite que las
secciones posteriores vuelvan a renderizarse fuera de bloques de código, pero
deja `37. Link-time validation` y `39. Memory usage` como texto ordinario en vez
de encabezados `##`. Es un defecto editorial residual, no un fallo de firmware.

La lección empieza aquí porque reproduce la historia real de Git. La estrategia
temporal aparece en el commit siguiente, `90a01ba`.

Comprobación:

- [ ] Sé por qué un commit documental puede pertenecer al tramo histórico.

---

## 3. Punto de partida: dos fuentes de tiempo activas

En `v0.14` convivían dos rutas temporales:

| Uso | API | Fuente activa |
| --- | --- | --- |
| Debounce, indicadores y plazos | `hal_time_millis()` | Timer1 del proyecto |
| Protocolo HX711 | `hal_time_delay_us()` | Bucle AVR por ciclos |
| Esperas largas | `delay()` | Arduino y Timer0 |

Por tanto, disponer de una HAL temporal no significaba todavía que todos los
consumidores la utilizasen. `app.cpp` incluía `Arduino.h` únicamente por tres
llamadas a `delay()`.

Comprobación:

- [ ] Puedo identificar qué reloj servía a cada escala temporal en `v0.14`.

---

## 4. El problema exacto que resuelve `v0.15`

Las llamadas pendientes eran:

```cpp
delay(1000);
delay(1000);
delay(3000);
```

Las dos primeras estaban dentro de bucles fatales. La tercera implementaba la
cuenta atrás anterior a la tara automática. Ninguna exigía la API Arduino como
concepto de dominio: solo necesitaban esperar milisegundos.

La solución conserva las duraciones y el lugar de cada bloqueo, pero cambia las
llamadas por:

```cpp
hal_time_delay_ms(1000UL);
hal_time_delay_ms(1000UL);
hal_time_delay_ms(3000UL);
```

Comprobación:

- [ ] Entiendo por qué esto es una sustitución de infraestructura y no de lógica.

---

## 5. Arquitectura objetivo

La llamada pública no expone Timer1:

```mermaid
flowchart TD
    A["Aplicación"] --> B["hal_time.h"]
    B --> C["hal_time_delay.c"]
    C --> D["hal_time_millis()"]
    D --> E["Backend activo"]
```

En el Nano, el backend activo es `hal_time_avr.c`. En la suite nativa, el mismo
símbolo `hal_time_millis()` lo define `fake_hal_time.c`. La política de espera
es idéntica y la fuente física cambia mediante el enlazado.

Comprobación:

- [ ] Puedo separar contrato, algoritmo común y backend de reloj.

---

## 6. El nuevo contrato público

`hal_time.h` añade:

```c
void hal_time_delay_ms(
    uint32_t milliseconds
);
```

`void` indica que no entrega un valor. El argumento exacto de 32 bits permite
representar de 0 a 4.294.967.295 ms. El sufijo `UL` usado por los llamadores
expresa un literal `unsigned long`; en AVR ese tipo tiene 32 bits y coincide con
la intención del parámetro.

La cabecera conserva `extern "C"` cuando se incluye desde C++, por lo que
`app.cpp` puede enlazar una definición compilada desde `hal_time_delay.c` sin
que C++ cambie el nombre del símbolo.

Comprobación:

- [ ] Sé qué expresa cada parte de la declaración y por qué cruza C/C++.

---

## 7. Por qué la implementación es común

`hal_time_delay.c` no escribe registros ni conoce `F_CPU`. Su único requisito
es que exista una definición válida de:

```c
uint32_t hal_time_millis(void);
```

Colocar el algoritmo dentro de `hal_time_avr.c` habría funcionado en el Nano,
pero habría mezclado una política reutilizable con un periférico concreto. La
implementación común puede trabajar con el backend AVR, el backend Arduino de
referencia o un fake.

Solo debe enlazarse una definición de `hal_time_delay_ms()`. Los backends aportan
el reloj, no otra copia de la espera.

Comprobación:

- [ ] Puedo justificar por qué el archivo común no es otro backend físico.

---

## 8. El algoritmo completo

El núcleo efectivo es:

```c
if (milliseconds == 0UL)
{
    return;
}

const uint32_t start_time =
    hal_time_millis();

while (
    (uint32_t)(
        hal_time_millis() - start_time
    ) < milliseconds
)
{
}
```

Primero trata el caso cero. Después captura una referencia inicial y consulta el
reloj hasta que el tiempo transcurrido deja de ser menor que el solicitado.
No calcula una hora civil ni intenta modificar el contador.

Comprobación:

- [ ] Puedo narrar el algoritmo sin confundir tiempo actual y tiempo transcurrido.

---

## 9. El caso cero forma parte del contrato

Una espera de cero vuelve antes de llamar a `hal_time_millis()`. Esto evita una
lectura y, más importante, define un comportamiento observable y comprobable:

```text
duración solicitada = 0
lecturas del reloj  = 0
```

El algoritmo general también terminaría pronto con determinados relojes, pero
ya habría introducido una dependencia innecesaria del backend. La rama temprana
permite usar el caso cero incluso aunque el reloj todavía no pueda avanzar.

Comprobación:

- [ ] Sé por qué el test comprueba tanto el retorno como la ausencia de lecturas.

---

## 10. `start_time` es una fotografía local

```c
const uint32_t start_time = hal_time_millis();
```

`start_time` es automático: existe durante esa llamada y cada invocación obtiene
su propia copia. `const` impide que la función lo reasigne después de capturarlo.
No significa que el reloj se vuelva constante; las consultas posteriores siguen
leyendo valores nuevos.

En AVR el compilador puede mantener esta variable en registros o en la pila.
El lenguaje define su valor y duración; la optimización decide su ubicación
física concreta.

Comprobación:

- [ ] Puedo distinguir la marca inicial constante del contador que sigue avanzando.

---

## 11. Qué significa una espera ocupada

El cuerpo vacío no significa que la CPU esté inactiva. En cada iteración debe:

1. Llamar a `hal_time_millis()`.
2. Obtener una fotografía coherente de 32 bits.
3. Restar la marca inicial.
4. Comparar con la duración.
5. Saltar de nuevo si todavía falta tiempo.

La CPU consume ciclos y energía durante toda la espera. No ejecuta
`app_update()`, no muestrea botones y no avanza la máquina de estados de
calibración.

Comprobación:

- [ ] No interpreto un bloque `{}` vacío como suspensión o ahorro de energía.

---

## 12. Bloquear el superloop no bloquea necesariamente las interrupciones

Mientras el `while` retiene el flujo principal, las interrupciones globales
siguen habilitadas. Timer1 puede incrementar `elapsed_milliseconds` y USART0
puede introducir bytes en su ring buffer.

```mermaid
sequenceDiagram
    participant M as Superloop
    participant D as delay_ms
    participant T as ISR Timer1
    participant U as ISR USART
    M->>D: esperar 3000 ms
    loop espera ocupada
        T-->>D: contador +1
        U-->>U: guardar byte RX
        D->>D: consultar millis
    end
    D-->>M: retorno
```

Las ISR interrumpen temporalmente el `while`; no hacen que el superloop procese
la aplicación en paralelo.

Comprobación:

- [ ] Distingo concurrencia por interrupción de ejecución del superloop.

---

## 13. La espera depende de la ISR de Timer1

Timer1 está configurado en CTC para producir un compare match cada milisegundo.
`TIMER1_COMPA_vect` ejecuta:

```c
++elapsed_milliseconds;
```

Si esa ISR no puede ejecutarse, el contador deja de cambiar. Para una duración
distinta de cero, el `while` nunca observará progreso y no terminará. Por eso la
función no deshabilita interrupciones alrededor de toda la espera.

Comprobación:

- [ ] Puedo explicar el bloqueo infinito que aparecería con interrupciones paradas.

---

## 14. Cada lectura de 32 bits sigue siendo atómica

El ATmega328P es una CPU de 8 bits. Leer `elapsed_milliseconds` requiere varias
instrucciones; la ISR podría modificar una parte entre ellas. El backend
`hal_time_avr.c` evita una lectura desgarrada entrando brevemente en una región
crítica, copiando los 32 bits y restaurando el estado anterior.

Por tanto, el bucle realiza muchas regiones críticas muy cortas. Esto no equivale
a mantener las interrupciones deshabilitadas durante toda la espera. Entre una
lectura y la siguiente, la ISR puede ejecutarse y publicar el nuevo tick.

`volatile` obliga a observar el objeto compartido, pero no convierte por sí solo
una lectura de cuatro bytes en una operación indivisible.

Comprobación:

- [ ] Sé qué problema resuelve la región crítica y qué problema no resuelve `volatile`.

---

## 15. La resta unsigned representa tiempo transcurrido

La expresión decisiva es:

```c
(uint32_t)(current_time - start_time)
```

La aritmética de un entero unsigned de 32 bits es modular: los resultados se
interpretan módulo `2^32`. No se pregunta si el reloj actual es numéricamente
mayor que el inicial. Se calcula cuántos ticks separan ambas fotografías dentro
del contador circular.

Comparar directamente `current_time < start_time + milliseconds` sería más
frágil porque la suma del deadline también puede desbordar.

Comprobación:

- [ ] Puedo justificar la resta modular frente a comparar marcas absolutas.

---

## 16. Ejemplo de desbordamiento

Supongamos:

```text
start_time = UINT32_MAX - 1 = 4294967294
duración   = 3 ms
```

La secuencia observada puede ser:

| Tiempo actual | Resta modular | ¿Menor que 3? |
| ---: | ---: | --- |
| 4.294.967.294 | 0 | Sí |
| 4.294.967.295 | 1 | Sí |
| 0 | 2 | Sí |
| 1 | 3 | No: termina |

El rollover no es una excepción ni un error: forma parte del modelo del tipo.

Comprobación:

- [ ] Puedo reproducir la tabla sin usar enteros negativos.

---

## 17. Por qué la condición usa `<`

El bucle continúa mientras:

```text
elapsed < requested
```

Cuando `elapsed == requested`, ya han transcurrido los milisegundos pedidos y
la función debe terminar. Usar `<=` añadiría un tick más para un reloj que
avanza de uno en uno.

La prueba de cinco milisegundos observa como último valor 105 al empezar en 100;
esto demuestra la frontera exacta.

Comprobación:

- [ ] Sé detectar el error de una comparación `<=` en este algoritmo.

---

## 18. El reloj puede saltar más allá del deadline

El contrato no exige que cada lectura aumente exactamente una unidad. Si el fake
devuelve 100, 103 y 106 para una espera de 5 ms, la resta pasa de 3 a 6. La
función termina correctamente en 106 porque el requisito era esperar al menos
cinco ticks, no observar obligatoriamente el valor 105.

Este caso protege el algoritmo frente a lecturas espaciadas, pausas por otras
ISR o futuras fuentes temporales con una cadencia distinta.

Comprobación:

- [ ] Distingo alcanzar un deadline de observar cada valor intermedio.

---

## 19. Resolución y duración real

Timer1 incrementa el contador una vez por milisegundo. La llamada puede comenzar
en cualquier punto entre dos ticks. Por eso una espera solicitada de `N` ticks
no mide con resolución submilisegundo el tiempo de pared desde la instrucción de
entrada.

Para 1 s y 3 s esta incertidumbre inferior a un tick es irrelevante. No sería
adecuada para generar pulsos de pocos microsegundos, donde sigue utilizándose
`hal_time_delay_us()`.

La función garantiza su criterio sobre el contador, no una calibración absoluta
del cristal ni latencia cero de las ISR.

Comprobación:

- [ ] Puedo separar resolución del contador, exactitud del oscilador y latencia.

---

## 20. Rango del argumento

`uint32_t` admite hasta `UINT32_MAX` milisegundos, aproximadamente 49,71 días.
El contador completo vuelve a cero cada `2^32` ms. El bucle sondea continuamente,
por lo que puede reconocer una duración representable antes de completar un
segundo ciclo modular.

Una espera ocupada de días sería técnicamente representable y prácticamente
una mala arquitectura: impediría atender la aplicación y mantendría la CPU
activa. El rango del tipo no es una recomendación de uso.

Comprobación:

- [ ] No confundo “representable” con “razonable para el producto”.

---

## 21. Precondiciones y posibles bloqueos infinitos

Una espera no nula requiere que `hal_time_millis()` avance. No debe llamarse:

- antes de `hal_time_init()`;
- desde una ISR ordinaria;
- con interrupciones globales deshabilitadas durante toda la llamada;
- desde una región que impida la interrupción Compare Match A;
- con un backend defectuoso o un fake congelado.

En una ISR AVR normal, el bit global de interrupciones está deshabilitado hasta
`RETI`. Esperar allí a una ISR de Timer1 que no puede anidarse produciría un
deadlock temporal: el código espera un evento cuya ejecución él mismo impide.

Comprobación:

- [ ] Puedo formular la dependencia circular que causa el bloqueo.

---

## 22. Milisegundos frente a microsegundos

Las dos operaciones comparten cabecera, pero no mecanismo:

| Operación | Medida | Implementación activa | Interrupciones necesarias |
| --- | --- | --- | --- |
| `delay_ms()` | Ticks de 1 ms | `hal_time_millis()` | Sí, para Timer1 |
| `delay_us()` | Ciclos de CPU | `_delay_loop_2()` | No para contar |

`delay_us()` también es bloqueante, pero no espera a que una ISR incremente un
contador. Puede alargarse si una interrupción consume tiempo en medio del bucle
por ciclos.

Comprobación:

- [ ] Puedo escoger la operación según escala y mecanismo, no solo por el nombre.

---

## 23. Qué ocurre con Timer0

Después de la migración, `app.cpp` ya no depende de `delay()` ni del tiempo de
Arduino asociado a Timer0. Sin embargo, el proyecto todavía se compila con:

```ini
framework = arduino
```

El Core puede seguir configurando Timer0 durante su inicialización y su ISR puede
seguir incluida. `v0.15` no deshabilita el periférico, no cambia su prescaler y
no sustituye el startup del framework.

La afirmación correcta es “la aplicación deja de usar Timer0 para sus esperas”,
no “Timer0 desaparece necesariamente del binario y del hardware”.

Comprobación:

- [ ] Puedo expresar el límite sin afirmar que Timer0 fue eliminado.

---

## 24. Las tres migraciones de `app.cpp`

El diff funcional de aplicación es pequeño:

```diff
-#include <Arduino.h>

-delay(1000);
+hal_time_delay_ms(1000UL);

-delay(3000);
+hal_time_delay_ms(3000UL);
```

`hal_time.h` ya estaba incluido porque `app.cpp` inicializaba el servicio y
consultaba `hal_time_millis()`. No aparece un include nuevo. El archivo sigue
siendo C++ por otros motivos, pero deja de llamar a cualquier API directa de
Arduino.

Comprobación:

- [ ] Sé por qué retirar Arduino de un módulo no obliga a convertirlo en C.

---

## 25. Los bucles fatales conservan su política

Hay dos situaciones que llevan a un bucle infinito:

- el HX711 no se inicializa;
- el factor de calibración activo no es válido.

Dentro de cada bucle se espera un segundo. La migración no añade reintentos,
watchdog, comandos de recuperación ni retorno a un estado seguro. La pausa evita
un bucle principal extremadamente rápido, pero la CPU sigue realizando espera
ocupada y las interrupciones siguen activas.

Cambiar la política de fallo habría mezclado una decisión de producto con la
retirada de una dependencia.

Comprobación:

- [ ] Puedo distinguir conservar una política de corregirla o ampliarla.

---

## 26. La espera inicial de tres segundos

El orden de arranque continúa siendo:

```text
inicializar HAL y módulos
cargar calibración
imprimir información
esperar aproximadamente 3 s
realizar tara automática
mostrar controles
entrar en app_update()
```

La espera permite dejar la báscula descargada o con el recipiente vacío antes
de tarar. Sigue bloqueando el superloop; esta etapa no introduce un estado
`STARTUP_COUNTDOWN` ni un deadline no bloqueante.

Comprobación:

- [ ] Puedo ubicar exactamente la espera respecto a la tara automática.

---

## 27. Entrada serie y botones durante la espera

Durante los tres segundos:

- Timer1 sigue avanzando mediante interrupción.
- USART RX puede guardar bytes en su ring buffer.
- Los botones físicos no se muestrean porque `app_update()` aún no se ejecuta.
- La lógica de comandos tampoco consume el buffer.

`perform_tare()` termina descartando la entrada pendiente. Por ello, un comando
recibido durante la cuenta atrás o la tara no se ejecuta después. Se conserva la
política de operaciones ocupadas fijada en `v0.14`.

Comprobación:

- [ ] Sé por qué recibir un byte no significa ejecutar su comando.

---

## 28. Independencia alcanzada por `app.cpp`

Al final del hito, las necesidades externas de la aplicación cruzan interfaces
propias:

| Servicio | Interfaz usada por la aplicación |
| --- | --- |
| GPIO | `hal_gpio.h` a través de módulos |
| Tiempo | `hal_time.h` |
| Persistencia | `hal_storage.h` a través de calibración |
| Serie | `console.h` y `hal_serial.h` |
| HX711 | `scale.h` y driver propio |

`app.cpp` no incluye `Arduino.h` ni usa `Serial`, `millis()`, `delay()`,
`pinMode()` o `digitalWrite()`.

Comprobación:

- [ ] Puedo auditar independencia por includes y símbolos, no solo por intención.

---

## 29. Arduino todavía no ha desaparecido del firmware

`src/main.cpp` conserva:

```cpp
#include <Arduino.h>

void setup(void)
{
    app_init();
}

void loop(void)
{
    app_update();
}
```

El Core sigue aportando reset/startup, inicialización de framework y la llamada
a `setup()` seguida de `loop()`. Los backends Arduino de referencia también
permanecen en el árbol, aunque `build_src_filter` los excluye del build Nano.

Por tanto, `v0.15` hace portable la aplicación y prepara el siguiente hito;
`v0.16` reemplazará el punto de entrada.

Comprobación:

- [ ] Distingo un módulo libre de Arduino de un ejecutable bare-metal completo.

---

## 30. Frontera de test: sustituir el reloj

La unidad bajo prueba es la implementación real:

```text
src/hal_time_delay.c
```

El fake define el símbolo que esa unidad necesita:

```c
uint32_t hal_time_millis(void);
```

No se compila `hal_time_avr.c`, por lo que no existe una segunda definición ni
se necesitan registros. Este es un seam de enlazado: la cabecera permanece y la
implementación del colaborador cambia en el ejecutable de test.

Comprobación:

- [ ] Puedo señalar qué símbolo real se prueba y cuál se sustituye.

---

## 31. Estado interno del fake

Las variables `static` de `fake_hal_time.c` tienen enlace interno y viven durante
todo el ejecutable de test:

| Variable | Significado |
| --- | --- |
| `current_time` | Próximo valor que devolverá el reloj |
| `configured_time_step` | Incremento tras completar una cadencia |
| `configured_reads_per_time_value` | Veces que se repite cada valor |
| `reads_at_current_time` | Lecturas consumidas del valor actual |
| `read_call_count` | Número total de consultas |
| `last_returned_time` | Último valor observado por la unidad |

`setUp()` llama a `fake_hal_time_reset()` antes de cada test. Sin ese reinicio,
un caso podría heredar contadores del anterior.

Comprobación:

- [ ] Entiendo por qué `static` exige reinicio explícito para aislar tests.

---

## 32. Cómo avanza el fake

Cada llamada a `hal_time_millis()` realiza este orden:

1. Copia `current_time` a `last_returned_time`.
2. Incrementa los contadores de lecturas.
3. Comprueba si completó la cadencia.
4. Si la completó, prepara el siguiente valor sumando `time_step`.
5. Devuelve el valor capturado antes de la suma.

Con inicio 100, paso 1 y una lectura por valor, la primera llamada devuelve 100
y deja preparado 101. Por eso una espera de 1 ms realiza dos lecturas: una para
`start_time` y otra que devuelve 101 dentro de la condición.

Si `reads_per_time_value` se configura a cero, el fake lo normaliza a uno. En
cambio, un `time_step` cero congelaría el reloj y una espera no nula no
terminaría; la suite evita deliberadamente crear ese test bloqueante.

Comprobación:

- [ ] Puedo predecir valor devuelto, siguiente valor y número de lecturas.

---

## 33. Las seis pruebas nuevas

| Test | Configuración relevante | Propiedad observada |
| --- | --- | --- |
| Cero | 100, paso 1 | 0 lecturas |
| Un milisegundo | 100, paso 1 | Termina en 101 con 2 lecturas |
| Reloj repetido | 100, paso 1, repetir 3 | Espera hasta la cuarta lectura |
| Cinco milisegundos | 100, paso 1 | Termina exactamente en 105 |
| Salto de tres | 100, paso 3 | Acepta 106 para deadline 105 |
| Rollover | `UINT32_MAX - 1`, paso 1 | Termina en 1 tras 3 ms |

Los tests verifican resultados y, cuando define mejor el comportamiento,
también el número de llamadas al fake.

Comprobación:

- [ ] Puedo asociar cada caso con un riesgo concreto del algoritmo.

---

## 34. Leer paso a paso las expectativas

Para una espera ordinaria de 5 ms desde 100:

```text
lectura inicial: 100
condición:       101 -> elapsed 1
condición:       102 -> elapsed 2
condición:       103 -> elapsed 3
condición:       104 -> elapsed 4
condición:       105 -> elapsed 5, termina
```

Son seis lecturas, no cinco: una obtiene la referencia y cinco evalúan el
progreso. El test no exige una implementación interna arbitraria; aquí el número
de lecturas documenta además la rama temprana y la frontera exacta escogidas.

Comprobación:

- [ ] Recuerdo contar por separado la lectura inicial y las del `while`.

---

## 35. Qué prueban y qué no prueban los tests nativos

La suite demuestra que el algoritmo:

- trata cero sin consultar el reloj;
- espera mientras no se alcanza el intervalo;
- termina en o después del deadline;
- tolera valores repetidos;
- soporta el rollover de 32 bits.

No demuestra:

- que Timer1 produzca realmente un tick cada milisegundo;
- que la ISR esté correctamente conectada en el Nano;
- que el cristal sea exacto;
- que las interrupciones permanezcan habilitadas en todos los llamadores;
- que tres segundos medidos en hardware duren exactamente lo esperado;
- que el consumo energético sea aceptable.

Esas propiedades pertenecen al backend, a la integración o a la validación
física.

Comprobación:

- [ ] Puedo delimitar la confianza aportada por una prueba con fake.

---

## 36. El entorno `native_time_delay`

La configuración añade:

```ini
[env:native_time_delay]
platform = native
test_framework = unity

test_filter = test_time_delay
test_build_src = yes

build_src_filter =
    -<*>
    +<hal_time_delay.c>

build_flags =
    -Isrc
```

`test_build_src = yes` permite compilar código de `src/` junto al test. El filtro
excluye primero todo y vuelve a incluir solo la unidad real bajo prueba. Los
archivos del directorio `test/test_time_delay/` aportan Unity, `main()` y el fake.

No se compilan `app.cpp`, `main.cpp`, Arduino ni el backend AVR.

Comprobación:

- [ ] Puedo explicar la función independiente de cada opción de PlatformIO.

---

## 37. Evolución commit a commit

### `f6d2afe` — deuda documental

Completa valores históricos y evita que dos bloques abiertos absorban el resto
de las notas UART.

### `90a01ba` — estrategia

Define API, algoritmo, usos permitidos, tests, no objetivos y criterio de
terminado antes de modificar código.

### `bd26d8d` — implementación común

Declara `hal_time_delay_ms()` y crea `src/hal_time_delay.c`.

### `42904f6` — test nativo

Añade el entorno, el fake y seis casos reproducibles.

### `6bdd881` — migración

Retira `Arduino.h` de `app.cpp` y sustituye las tres llamadas.

### `407c156` — evidencia

Registra 177 tests, build Nano, validación física, memoria y arquitectura final.

### `a20ab4f` — merge

Integra la rama de feature en el primer padre `f6d2afe`. El merge no introduce
una implementación distinta; reúne el tramo ya validado.

Comprobación:

- [ ] Puedo reconstruir la intención y evidencia acumulada en cada commit.

---

## 38. Validación automatizada completa

El tag registra:

| Entorno | Tests |
| --- | ---: |
| `native_button` | 10 |
| `native_hx711` | 18 |
| `native_level_indicator` | 14 |
| `native_operation_indicator` | 14 |
| `native_scale` | 32 |
| `native_calibration_storage` | 40 |
| `native_console` | 43 |
| `native_time_delay` | 6 |
| **Total** | **177** |

Las siete suites anteriores conservan 171 casos. La octava añade seis sin
modificar la lógica probada por las demás. El firmware Nano también compiló con
la nueva fuente común incluida.

Comprobación:

- [ ] Puedo explicar por qué la regresión completa importa en un refactor pequeño.

---

## 39. Validación física

Las notas del tag registran en el Nano:

- carga y arranque correctos;
- espera inicial aproximada de tres segundos;
- tara automática posterior correcta;
- peso, LEDs y botones operativos;
- comandos y calibración operativos;
- persistencia EEPROM conservada;
- recepción USART activa durante las esperas;
- descarte de la entrada pendiente antes de volver al flujo normal;
- Timer1 funcional y ausencia de regresiones observadas.

La prueba física cubre la integración real entre busy wait, ISR temporal, ISR
USART y aplicación. No convierte el diseño bloqueante en no bloqueante; confirma
que el comportamiento decidido funciona en el hardware objetivo.

Comprobación:

- [ ] Distingo evidencia física de una propiedad arquitectónica no implementada.

---

## 40. Memoria y dependencias finales

| Hito | SRAM | Flash |
| --- | ---: | ---: |
| `v0.14-direct-avr-uart` | 203 bytes | 11.762 bytes |
| `v0.15-remove-arduino-delay` | 203 bytes | 11.664 bytes |
| Diferencia | 0 bytes | −98 bytes |

El nuevo algoritmo y los tests no añaden SRAM permanente al firmware de
producción. Sus variables son locales o pertenecen exclusivamente al ejecutable
nativo. La reducción de Flash muestra el resultado final del enlazado y la
optimización al dejar de usar `delay()`; no debe atribuirse a una única línea de
código sin inspeccionar el binario completo.

La dependencia directa restante de producción está concentrada en `main.cpp` y
en el startup del framework. Esa frontera limpia permite que la Lección 17
reemplace el punto de entrada sin reabrir `app.cpp`.

Comprobación:

- [ ] Sé interpretar el mapa de memoria sin sumar los fakes al firmware Nano.

---

## 41. Alternativas y deudas conscientes

Esta etapa podría haberse usado para crear una máquina de estados de arranque,
programar deadlines o dormir la CPU entre interrupciones. No se hizo porque el
objetivo era retirar una dependencia manteniendo el comportamiento.

Una evolución no bloqueante podría representar la cuenta atrás como estado:

```mermaid
stateDiagram-v2
    [*] --> Inicializando
    Inicializando --> EsperandoTara
    EsperandoTara --> Tarando: deadline alcanzado
    Tarando --> Operativa: tara correcta
```

Ese diseño permitiría muestrear botones y procesar otras tareas, pero también
cambiaría la política de entrada, el orden de mensajes y las pruebas. Separarlo
en otro hito reduce el riesgo y hace el historial más fácil de estudiar.

Comprobación:

- [ ] Puedo proponer una mejora sin afirmar que ya existe en `v0.15`.

---

## 42. Guía de lectura de la fuente anotada

Orden recomendado:

1. `hal_time.h`: contrato público y compatibilidad C/C++.
2. `hal_time_delay.c`: caso cero, marca inicial y resta modular.
3. `test/test_time_delay/fake_hal_time.h`: controles y spies.
4. `test/test_time_delay/fake_hal_time.c`: secuencia determinista.
5. `test/test_time_delay/test_main.c`: seis propiedades observables.
6. `platformio.ini`: frontera exacta del ejecutable nativo.
7. `hal_time_avr.c`: reloj real, ISR y lectura atómica.
8. `app.cpp`: tres usos migrados y comportamiento conservado.
9. `main.cpp`: dependencia Arduino que todavía queda.

Los demás archivos están incluidos para conservar el contexto íntegro del tag y
permitir seguir dependencias sin saltar a otra lección.

Comprobación:

- [ ] Puedo seguir la ruta desde el contrato hasta producción y hasta el fake.

---

## 43. Errores conceptuales frecuentes

### “El `while` vacío no hace nada”

Hace sondeo continuo y consume CPU.

### “Si el superloop está bloqueado, todas las interrupciones están bloqueadas”

No. Timer1 y USART pueden ejecutarse mientras el flujo principal espera.

### “`volatile` hace atómica la lectura de 32 bits”

No. La atomicidad procede de la región crítica dentro de `hal_time_millis()`.

### “Comparar tiempos absolutos evita el rollover”

La resta unsigned es precisamente la técnica que tolera el contador circular.

### “Quitar `delay()` elimina Arduino”

Solo elimina esa dependencia de `app.cpp`; `main.cpp` y el Core permanecen.

### “El fake prueba Timer1”

Prueba la política de espera sustituyendo Timer1 por valores controlados.

### “Una espera de 49 días es buena porque cabe en `uint32_t`”

El tipo la representa, pero el bloqueo prolongado sería un diseño inadecuado.

Comprobación:

- [ ] Puedo corregir cada frase indicando la capa exacta implicada.

---

## 44. Checklist de cierre

- [x] Se reconstruyeron los siete commits reales.
- [x] Se distinguió el ajuste documental de la estrategia temporal.
- [x] Se explicó el contrato `hal_time_delay_ms()`.
- [x] Se separó el algoritmo común del backend físico.
- [x] Se analizó el caso cero.
- [x] Se explicó la espera ocupada.
- [x] Se explicó la interacción con interrupciones.
- [x] Se justificó la lectura atómica de 32 bits.
- [x] Se demostró la resta modular con rollover.
- [x] Se analizaron deadline exacto y salto más allá.
- [x] Se delimitaron resolución, rango y precondiciones.
- [x] Se compararon milisegundos y microsegundos.
- [x] Se documentaron las tres migraciones de aplicación.
- [x] Se conservaron bucles fatales y espera inicial.
- [x] Se explicó la política de input durante el bloqueo.
- [x] Se delimitó la dependencia Arduino restante.
- [x] Se explicó el fake y sus seis variables internas.
- [x] Se recorrieron los seis tests.
- [x] Se delimitó la evidencia nativa y física.
- [x] Se registraron 177 tests y la memoria final.
- [x] Se incluyeron 64 fuentes/configuraciones anotadas.

---

## 45. Referencias técnicas

- [Datasheet oficial del ATmega328P](https://ww1.microchip.com/downloads/en/DeviceDoc/Atmel-7810-Automotive-Microcontrollers-ATmega328P_Datasheet.pdf)
- [Interrupciones en AVR libc](https://avrdudes.github.io/avr-libc/avr-libc-user-manual/group__avr__interrupts.html)
- [`test_build_src` en PlatformIO](https://docs.platformio.org/en/latest/projectconf/sections/env/options/test/test_build_src.html)
- [`build_src_filter` en PlatformIO](https://docs.platformio.org/en/latest/projectconf/sections/env/options/build/build_src_filter.html)
- [Unity en PlatformIO](https://docs.platformio.org/en/latest/advanced/unit-testing/frameworks/unity.html)

La fuente histórica principal de esta lección es el propio tag
`v0.15-remove-arduino-delay`, especialmente
`docs/remove-arduino-delay-notes.md`.

---

## 46. Siguiente lección

La Lección 17 estudiará la sustitución de `setup()`/`loop()` y del punto de
entrada Arduino por un `main()` AVR propio:

```text
v0.16-direct-avr-entrypoint
```

La separación conseguida aquí es la precondición: `app_init()` y `app_update()`
ya no necesitan ningún símbolo de Arduino.
