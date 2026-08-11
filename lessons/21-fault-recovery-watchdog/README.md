# Lección 21 — Recuperación de fallos y watchdog

## 1. Objetivo

Esta lección estudia la evolución completa desde:

```text
v1.2-non-blocking-application
```

hasta:

```text
v1.3-fault-recovery-and-watchdog
```

El cambio no consiste simplemente en «reiniciar el HX711 cuando algo sale
mal». `v1.3` construye un modelo explícito que responde, por separado, a estas
preguntas:

1. ¿Qué condición se ha detectado?
2. ¿Qué código estable la identifica?
3. ¿Es recuperable o terminal?
4. ¿Qué salidas son seguras mientras dura el fallo?
5. ¿Qué estado persistente debe conservarse?
6. ¿Cuántos intentos se permiten y cuánto dura cada uno?
7. ¿Qué entradas deben descartarse para que no se ejecuten después?
8. ¿Qué ocurre si no falla el sensor, sino que el programa deja de avanzar?

Al terminar deberías poder distinguir con precisión:

- supervisión de un dispositivo y watchdog del microcontrolador;
- ausencia temporal de datos y error de lectura;
- fallo recuperable y fallo terminal;
- estado activo en RAM y último estado comprometido en EEPROM;
- CRC, doble slot transaccional y wear leveling;
- evidencia obtenida por tests nativos, compilación y pruebas físicas.

La parte de wear leveling es un ejercicio educativo. No se incorporó al tag de
producción y no debe confundirse con una funcionalidad existente.

---

## 2. Referencias históricas

La base técnica es el tag `v1.2-non-blocking-application`. Después de ese tag se
añadió una corrección documental que no cambió el firmware:

```text
1b91d9f — docs: correct v1.2 validation record
```

El tramo principal de `v1.3` es:

```text
232cd75 — docs: define fault recovery and watchdog design
94c5539 — refactor: expose scale read and recovery status
868d493 — feat: add explicit application fault policy
028f18f — feat: add cooperative HX711 recovery states
e644bde — feat: supervise runtime HX711 readiness
0f75c3a — feat: add recovery and terminal fault indicators
96d0260 — feat: distinguish persistent configuration load status
7edfb24 — feat: add AVR watchdog and reset-cause HAL
278f6f5 — test: add watchdog hardware validation build
44a5e2c — docs: finalize v1.3 release documentation
1c7f66b — merge: integrate fault recovery and watchdog
```

El tag final apunta al merge:

```text
v1.3-fault-recovery-and-watchdog -> 1c7f66b
```

Los commits pequeños son parte del diseño. Permiten revisar primero el
contrato de `scale`, luego la política pura, después la máquina de recuperación
y finalmente el watchdog. Mezclarlo todo en un único diff habría hecho más
difícil demostrar qué garantía introduce cada paso.

---

## 3. Qué problema permanecía después de `v1.2`

`v1.2` consiguió que el arranque, la tara y la calibración fueran cooperativos.
Una llamada a `app_update()` ya no esperaba durante segundos a reunir varias
conversiones. Sin embargo, ante un fallo solo existía una condición genérica:

```text
APP_STATE_FAULT
```

Ese estado era seguro y no bloqueante, pero perdía información importante:

- no conservaba una causa estable para diagnóstico;
- no distinguía un HX711 temporalmente ausente de un error interno;
- no definía reintentos automáticos;
- no supervisaba que siguieran llegando conversiones durante operación normal;
- no podía recuperar el HX711 mediante un ciclo real de potencia;
- no reiniciaba el ATmega328P si el propio flujo principal quedaba detenido.

`v1.3` mantiene el modelo cooperativo y añade dos capas distintas:

| Capa | Pregunta |
| --- | --- |
| Supervisión de dominio | ¿Sigue funcionando el camino de medida HX711? |
| Watchdog de hardware | ¿Sigue completando iteraciones el programa? |

Una capa no sustituye a la otra.

---

## 4. Detección, clasificación, recuperación y fallo terminal

Estas cuatro palabras describen fases diferentes.

### Detección

Un módulo observa un hecho que puede establecer directamente. Por ejemplo,
`scale_try_read_weight()` informa de que no hay una conversión lista o de que
el driver falló al leerla.

### Clasificación

La aplicación convierte el hecho en un código estable y consulta su política.
El código no es todavía una acción.

### Recuperación

La aplicación intenta restaurar el camino del sensor mediante una secuencia
acotada, sin redefinir tara ni calibración.

### Fallo terminal

La medición normal permanece deshabilitada, el LED HIGH parpadea y se requiere
un reset después de corregir la causa externa.

Un watchdog reset tampoco es sinónimo de ninguno de esos conceptos: ocurre
cuando el programa deja de completar el flujo supervisado, incluso aunque no
exista un diagnóstico de dominio.

---

## 5. Códigos de fallo estables

`app_fault.h` asigna valores explícitos:

```c
typedef enum
{
    APP_FAULT_NONE = 0,
    APP_FAULT_HX711_INITIALIZATION = 1,
    APP_FAULT_HX711_STARTUP_TIMEOUT = 2,
    APP_FAULT_HX711_RUNTIME_TIMEOUT = 3,
    APP_FAULT_HX711_READ = 4,
    APP_FAULT_SAMPLE_COLLECTION_TIMEOUT = 5,
    APP_FAULT_SAMPLE_COLLECTION_STATE = 6,
    APP_FAULT_INVALID_ACTIVE_CALIBRATION = 7,
    APP_FAULT_INTERNAL_STATE = 8,
    APP_FAULT_PERSISTENT_STORAGE_ACCESS = 9
} app_fault_code_t;
```

Asignar `= 1`, `= 2`, etc. es deliberado. El número aparece por UART y forma
parte del contrato de diagnóstico. Insertar mañana un nuevo elemento en medio
del enum no debe cambiar el significado histórico de `FAULT 03`.

La política se expresa con otro tipo:

```c
typedef enum
{
    APP_FAULT_POLICY_NONE,
    APP_FAULT_POLICY_RECOVER_SENSOR,
    APP_FAULT_POLICY_TERMINAL
} app_fault_policy_t;
```

Separar código y política permite cambiar una acción futura sin renumerar el
diagnóstico. También evita llenar `app.cpp` de condiciones dispersas.

---

## 6. Normalizar valores fuera del contrato

En C es posible recibir un valor numérico que no corresponda a ninguno de los
enumeradores previstos. `app_fault_normalize_code()` lo transforma en:

```text
APP_FAULT_INTERNAL_STATE (08)
```

Esto aplica un principio de diseño seguro:

```text
desconocido -> causa interna conocida -> política terminal
```

No se intenta continuar con una política inventada. La función pura
`app_fault_get_policy()` es fácil de probar porque no toca hardware ni estado
global de la aplicación.

---

## 7. Inventario de políticas

| Código | Condición | Política |
| ---: | --- | --- |
| 01 | Inicialización HX711 fallida | Terminal |
| 02 | Timeout esperando la primera conversión | Recuperar sensor |
| 03 | Timeout de conversiones en operación normal | Recuperar sensor |
| 04 | Fallo inmediato de lectura HX711 | Recuperar sensor |
| 05 | Timeout recogiendo varias muestras | Recuperar sensor |
| 06 | Estado imposible del recolector | Terminal |
| 07 | Factor activo inválido | Terminal |
| 08 | Estado interno imposible | Terminal |
| 09 | Acceso real a almacenamiento fallido | Terminal |

Que una tara no pueda guardarse no equivale automáticamente a `FAULT 09`. La
operación de usuario puede fallar de forma transaccional y conservar el valor
anterior. `FAULT 09` está reservado al fallo de acceso detectado mientras se
carga la configuración necesaria para arrancar con seguridad.

---

## 8. De once a trece estados de aplicación

`v1.2` tenía un único estado `FAULT`. `v1.3` lo sustituye por tres estados:

```c
APP_STATE_FAULT_RECOVERY_BACKOFF,
APP_STATE_FAULT_RECOVERY_WAIT_FOR_SCALE,
APP_STATE_TERMINAL_FAULT
```

La máquina completa conserva los diez estados restantes de startup, idle,
tara, calibración y resultado. El flujo recuperable es:

```text
detectar
  -> BACKOFF
  -> ejecutar power cycle una vez
  -> WAIT_FOR_SCALE
       -> ready: frontera segura
       -> timeout: siguiente BACKOFF
       -> tercer timeout: TERMINAL_FAULT
```

El backoff y la espera no son retardos bloqueantes. Cada llamada comprueba el
tiempo, realiza como máximo una transición y retorna.

---

## 9. Entrada única al estado seguro

Cuando se detecta un fallo, la aplicación centraliza estas acciones:

1. normaliza y guarda la causa;
2. marca `measurement_available = false`;
3. cancela cualquier colección parcial;
4. resetea el indicador normal de nivel;
5. suprime ambos botones hasta una liberación estable;
6. descarta los bytes UART ya almacenados;
7. conserva tara y calibración comprometidas;
8. imprime el diagnóstico una sola vez;
9. selecciona recuperación o fallo terminal.

Centralizar evita que `FAULT 03` y `FAULT 05` dejen el sistema en estados
ligeramente diferentes. La invariancia importante es:

```text
durante cualquier fallo, los LED de nivel y el peso anterior dejan de ser una
representación válida de la situación actual.
```

---

## 10. Tres resultados al leer `scale`

La antigua interfaz booleana no podía conservar toda la información. `false`
podía significar «todavía no hay dato» o «se intentó leer y ocurrió un error».

`v1.3` utiliza:

```c
typedef enum
{
    SCALE_READ_NO_DATA,
    SCALE_READ_VALUE,
    SCALE_READ_ERROR
} scale_read_status_t;
```

| Resultado | Significado | Acción de `app` |
| --- | --- | --- |
| `NO_DATA` | DOUT sigue HIGH en este sondeo | Esperar dentro del deadline |
| `VALUE` | Se obtuvo y convirtió una lectura | Publicar y renovar deadline |
| `ERROR` | Puntero inválido o fallo del driver | `FAULT 04` inmediato |

El argumento de salida solo se modifica para `SCALE_READ_VALUE`. Es una
propiedad importante: el llamador no debe recibir un número nuevo cuando el
estado dice que no existe valor válido.

---

## 11. Recuperación acotada en `scale`

`scale_recover()` realiza una operación de duración limitada:

```text
cancelar recolector
-> hx711_power_down()
-> hx711_power_up()
-> retornar
```

No espera a la conversión posterior. Esa espera pertenece a la máquina
cooperativa de `app`.

La función preserva:

- `tare_offset`;
- `current_calibration_factor`.

El apagado del HX711 no debe convertirse en una tara ni una recalibración. El
sensor se reinicia; la definición física de la escala permanece.

---

## 12. Supervisión de readiness durante operación normal

Al entrar en `APP_STATE_NORMAL_OPERATION` comienza una nueva ventana de salud.
Cada `SCALE_READ_VALUE` válido la renueva. `SCALE_READ_NO_DATA` es normal hasta
que transcurren:

```text
SCALE_RUNTIME_READY_TIMEOUT_MS = 2000 ms
```

A 10 SPS se espera una conversión aproximadamente cada 100 ms. El margen de
2000 ms evita tratar una separación ordinaria como fallo, pero sigue poniendo
un límite finito a un `DOUT` permanentemente HIGH.

La comprobación solo está activa en operación normal. El tiempo que el usuario
pasa esperando para confirmar una calibración no debe parecer un sensor
atascado.

---

## 13. Prioridad en la frontera exacta

En el instante exacto del deadline, un valor válido gana al timeout. El orden
es:

```text
intentar leer
-> si hay VALUE, aceptar y renovar
-> si hay NO_DATA, comprobar tiempo agotado
```

Invertir el orden descartaría una conversión que ya estaba disponible justo en
la frontera.

El tiempo transcurrido se calcula mediante resta sin signo:

```c
if ((uint32_t)(now_ms - started_ms) >= timeout_ms)
```

La aritmética modular hace que la comparación siga siendo válida cuando el
contador de 32 bits pasa de `0xFFFFFFFF` a `0x00000000`, siempre que el intervalo
sea menor que la mitad del rango.

---

## 14. Política temporal de recuperación

Las constantes de `config.h` son:

```text
backoff antes de cada intento:       500 ms
espera de conversión tras power cycle: 2000 ms
máximo de intentos:                    3
periodo del patrón LOW/HIGH:          250 ms
```

Un intento no significa una llamada completa a la recuperación desde principio
a fin. Está repartido entre muchas iteraciones:

```text
t0          entrar en BACKOFF
t0+500 ms   hacer power cycle y entrar en WAIT_FOR_SCALE
después     sondear readiness una vez por app_update()
ready       terminar con éxito
2000 ms     consumir intento y programar el siguiente
```

La aplicación sigue viva durante esos 2,5 s aproximados y por eso el watchdog
se alimenta normalmente.

---

## 15. Contar intentos exactamente una vez

Un error habitual consiste en incrementar el contador tanto al iniciar el
power cycle como al vencer su espera. `v1.3` asocia cada incremento a un solo
intento y prueba las fronteras exactas.

Después del tercer fracaso:

- se conserva el código original;
- se imprime `Recovery attempts exhausted.`;
- se cambia el patrón alternante por HIGH parpadeante;
- se entra en `APP_STATE_TERMINAL_FAULT`;
- reconectar `DOUT` no reanuda automáticamente la medida.

Exigir reset obliga a corregir y reconocer una avería persistente en lugar de
ocultarla con reintentos infinitos.

---

## 16. Destino seguro después de recuperar

La recuperación nunca retorna al estado exacto que fue interrumpido.

| Contexto anterior | Destino tras éxito |
| --- | --- |
| Startup, antes de cargar configuración | Cargar configuración |
| Operación con tara válida | Operación normal |
| Sistema sin tara válida | `TARE_REQUIRED` |
| Tara o calibración incompleta | Idle seguro según la tara comprometida |

No se reanuda una colección por la mitad. Las muestras parciales pertenecían a
una transacción que dejó de ser válida cuando el sensor falló.

---

## 17. Garantías transaccionales de tara y calibración

Las fronteras de `v1.2` se conservan:

```text
tara:
  reunir candidato -> guardar y verificar -> aplicar a RAM

cero de calibración:
  reunir cero -> guardar y verificar tara -> aplicar -> esperar masa

factor:
  calcular candidato -> validar -> guardar y verificar -> mantener activo
```

Consecuencias:

- si falla una tara a medias, siguen activos el offset anterior en RAM y EEPROM;
- si falla el cero antes del commit, se conserva la tara anterior;
- si el cero ya terminó y luego falla la masa, la nueva tara sí permanece;
- el factor incompleto nunca sustituye al factor anterior.

«Transaccional» aquí no significa que la EEPROM AVR ofrezca una transacción
multibyte de hardware. Significa que el orden de la aplicación no publica un
candidato hasta que la persistencia completa ha sido escrita y verificada.

---

## 18. Entradas durante recuperación

Los botones siguen actualizando su debounce. Dejarlos sin muestrear haría que
su estado interno quedase desfasado respecto al nivel eléctrico real.

Sin embargo, los eventos se suprimen hasta una liberación estable. Por UART:

1. se puede contestar `Recovery in progress.` al carácter observado;
2. el resto del buffer se vacía;
3. ningún comando se conserva para el estado posterior.

Esto impide acciones retardadas como:

```text
usuario envía t durante recuperación
-> sensor recupera
-> una tara comienza inesperadamente después
```

La iteración que completa la recuperación queda reservada. El trabajo normal
empieza en la llamada siguiente a `app_update()`.

---

## 19. Propiedad de los LED

Los tres LED son un recurso compartido. Durante recuperación y fallo terminal,
el indicador de operación posee las salidas:

| Condición | Patrón |
| --- | --- |
| Recuperación | LOW y HIGH alternan cada 250 ms |
| Fallo terminal | HIGH parpadea cada 500 ms |
| Muy poco peso | Solo LOW parpadea |
| Tara requerida | Los tres parpadean lentamente |
| Tara en curso | Los tres permanecen encendidos |
| Espera de cero | LOW parpadea lentamente |
| Espera de masa | MEDIUM parpadea |

La recuperación empieza con LOW encendido y usa resta sin signo para alternar
correctamente incluso alrededor del rollover de `millis()`.

---

## 20. Cargar EEPROM con un resultado rico

Un `bool` tampoco bastaba al cargar registros persistentes. `v1.3` introduce:

```c
typedef enum
{
    STORAGE_LOAD_VALID,
    STORAGE_LOAD_ABSENT,
    STORAGE_LOAD_INVALID,
    STORAGE_LOAD_ACCESS_ERROR
} storage_load_status_t;
```

| Estado | Significado |
| --- | --- |
| `VALID` | Identificador, versión, CRC y valor son válidos |
| `ABSENT` | EEPROM borrada o registro eliminado deliberadamente |
| `INVALID` | Se leyeron bytes, pero el registro está corrupto/malformado |
| `ACCESS_ERROR` | No se pudo realizar el acceso con seguridad |

El argumento de salida solo cambia para `VALID`.

Los identificadores mágicos completamente borrados (`0xFF`) o limpiados por la
API (`0x00`) son ausencia. Un identificador parcial no debe fingir que es un
primer arranque: se clasifica como inválido.

---

## 21. Política de startup para cada estado persistente

| Registro | Ausente | Inválido | Error de acceso |
| --- | --- | --- | --- |
| Calibración | Usar factor por defecto | Usar factor por defecto y avisar | `FAULT 09` |
| Tara | Exigir tara | Exigir tara y avisar | `FAULT 09` |

Ausencia y corrupción pueden compartir una salida segura, pero no comparten el
mismo diagnóstico. Saber que existían bytes corruptos es valioso al depurar.

---

## 22. Qué detecta el watchdog

El watchdog de `v1.3` responde a una única pregunta:

```text
¿Ha dejado el programa de completar iteraciones de aplicación?
```

No demuestra que:

- el HX711 siga conectado;
- el valor de peso sea coherente;
- la máquina de estados haya tomado la decisión correcta;
- el CRC EEPROM sea válido;
- no exista un fallo que retorna rápidamente en bucle.

Es la última red frente a un programa detenido, no un gestor universal de
fallos.

---

## 23. Punto correcto de alimentación

Los dos entry points aplican la misma frontera:

```c
app_init();
hal_watchdog_enable();

for (;;)
{
    app_update();
    hal_watchdog_kick();
}
```

En Arduino, `loop()` ejecuta el equivalente.

Alimentarlo antes de `app_update()` permitiría consumir casi todo el periodo
dentro de una iteración y aun así comenzar otra. Alimentarlo después prueba que
la iteración anterior realmente terminó.

No se alimenta desde una ISR. Las interrupciones pueden seguir ejecutándose
mientras el flujo principal está atascado; hacerlo desde Timer1 ocultaría justo
el fallo que se desea detectar.

---

## 24. Por qué un fallo terminal sigue alimentando el watchdog

`APP_STATE_TERMINAL_FAULT` es una decisión cooperativa, no un cuelgue. Sigue:

- actualizando el patrón visual;
- descartando entradas;
- imprimiendo información acotada;
- retornando de `app_update()`.

Por tanto, el watchdog se alimenta. Dejar de alimentarlo convertiría cualquier
fallo de dominio en un reset automático y podría crear un ciclo de reinicios
sin conservar la indicación terminal diseñada.

---

## 25. El problema del watchdog heredado tras reset

Después de un reset causado por watchdog, este periférico puede continuar
habilitado con un periodo corto. Esperar hasta `main()` para desactivarlo puede
provocar otro reset durante la inicialización.

`hal_watchdog_avr.c` usa una función en la sección `.init3`, ejecutada antes de
la inicialización C/C++ ordinaria:

```text
capturar MCUSR
-> borrar flags
-> desactivar watchdog heredado
-> continuar con startup normal
```

La función lleva atributos `naked`, `section(".init3")` y `used`. `naked`
impide prólogo y epílogo automáticos; no debe escribirse como una función
normal que espere ejecutar `return`.

---

## 26. `.noinit` y causa de reset

La variable:

```c
static uint8_t captured_reset_flags
    __attribute__((section(".noinit")));
```

se coloca en una sección que el runtime no inicializa a cero antes de `main()`.
Eso permite que el valor copiado durante `.init3` sobreviva a la preparación
ordinaria de RAM.

Los bits públicos son independientes:

```text
POWER_ON | EXTERNAL | BROWN_OUT | WATCHDOG
```

Se usa una máscara porque el AVR puede exponer más de un flag simultáneamente.
Un valor cero significa «ninguna causa soportada llegó hasta la aplicación».

---

## 27. `MCUSR`, `WDRF` y desactivación

`MCUSR` contiene banderas de causa de reset. `WDRF` indica watchdog. En el AVR,
mantener `WDRF` activo fuerza la habilitación del watchdog; por eso el backend:

1. copia los bits;
2. escribe `MCUSR = 0`;
3. llama a `wdt_disable()`.

El HAL traduce los registros AVR a bits independientes del backend. La
aplicación no incluye `<avr/io.h>` ni conoce `MCUSR`.

---

## 28. Limitación real del bootloader Nano

En las pruebas físicas, un bloqueo deliberado produjo resets tras unos
`2.255-2.260 s`, pero el firmware imprimió:

```text
Reset cause visible to application: unknown.
```

El watchdog funcionó. Lo que no sobrevivió fue la evidencia en `MCUSR` hasta
el hook de la aplicación, probablemente porque el bootloader la inspecciona o
modifica antes.

La conclusión correcta es limitada:

- reset físico por watchdog: demostrado;
- restauración segura: demostrada;
- identificación fiable de la causa en este boot path: no disponible.

No se debe convertir `unknown` en `watchdog` por inferencia dentro del firmware.

---

## 29. Builds de validación del watchdog

Se añadieron dos entornos exclusivos:

```text
nanoatmega328new_watchdog_validation
nanoatmega328new_arduino_watchdog_validation
```

Definen `WATCHDOG_HARDWARE_VALIDATION`. El módulo de trigger queda excluido de
los builds de producción.

La secuencia exige observar D4 y D8 liberados antes de permitir la pulsación
simultánea. Así, mantener ambos botones durante el reset no vuelve a entrar
automáticamente en el bloqueo y no crea un reset loop.

El bloqueo intencional se coloca entre:

```text
app_update()
-> trigger / bucle infinito
-> hal_watchdog_kick()
```

---

## 30. Por qué `DOUT` flotante no era una prueba válida

Desconectar `DOUT` dejando D2 flotante produjo valores como:

```text
4763.94 g
-986.15 g
-6736.27 g
7639.00 g
```

Una entrada flotante puede cruzar el umbral digital por ruido. El driver
interpreta un LOW falso como conversión lista y desplaza 24 bits sin sentido.
Por eso una recuperación aparente solo demostraría que D2 fue visto LOW, no
que el HX711 estaba conectado.

---

## 31. Pull-up externo y fallo determinista

La prueba válida añadió `10 kΩ` desde D2 al rail lógico de 5 V, manteniendo la
resistencia en el lado del Nano:

```text
Nano +5 V ---- 10 kΩ ----+
                          +---- Nano D2
HX711 DOUT ---------------+
```

Conectado, el HX711 puede llevar D2 a LOW y circulan aproximadamente:

```text
I = 5 V / 10 kΩ = 0.5 mA
```

Desconectado, D2 permanece HIGH, que en el protocolo significa «no preparado».
El timeout pasa a ser reproducible.

El pull-up detecta una desconexión digital. No detecta todos los fallos posibles
del puente de galgas ni garantiza que una lectura recuperada sea físicamente
coherente.

---

## 32. Evidencia eléctrica de `PD_SCK`

La captura real obtuvo:

| Magnitud | Resultado |
| --- | ---: |
| Pulso HIGH automático | `82.49783 us` |
| Requisito HX711 | `> 60 us` |
| HIGH estable | `4.91458 V` |
| LOW estable | `-2.083 mV` |

![Pulso de apagado PD_SCK](evidence/hx711-pd-sck-power-down-pulse.png)

![Niveles de PD_SCK](evidence/hx711-pd-sck-level-cursors.png)

Los tests nativos demostraban orden de llamadas. Solo el osciloscopio podía
demostrar duración y niveles eléctricos reales.

---

## 33. Matriz física de recuperación

La validación cubrió al menos 16 power cycles automáticos:

| Escenario | Intentos |
| --- | ---: |
| Reconexión y agotamiento | 5 |
| Tara interrumpida | 1 |
| Cero de calibración interrumpido | 1 |
| Masa de calibración interrumpida | 2 |
| Dos recuperaciones con botones retenidos | 5 |
| UART descartada durante recuperación | 2 |
| **Total mínimo** | **16** |

También se verificó:

- éxito tras reconexión;
- fallo terminal exacto tras tres intentos;
- ausencia de acciones retardadas D4, D8 y UART;
- conservación de tara y factor;
- regresión final de tara, inicio/cancelación de calibración y reset.

---

## 34. Qué prueba cada nivel

| Nivel | Puede demostrar | No puede demostrar por sí solo |
| --- | --- | --- |
| Test nativo | Estados, llamadas, fronteras, invariantes | Registros y niveles eléctricos reales |
| Build AVR | Compatibilidad, warnings, memoria estática | Funcionamiento físico |
| Osciloscopio | Tensión y tiempo de `PD_SCK` | Política completa de aplicación |
| Monitor serie + hardware | Flujo integrado y persistencia observada | Cobertura exhaustiva de casos internos |

La confianza procede de combinar capas, no de presentar una de ellas como
prueba universal.

---

## 35. Inventario final de tests

`v1.3` terminó con:

```text
13 suites
307 tests
0 fallos
```

Las suites nuevas o ampliadas fijan:

- política de códigos;
- resultados ricos de `scale`;
- exactitud de deadlines y rollover;
- recuperación, supresión de entradas y destino seguro;
- clasificación de EEPROM;
- indicador LOW/HIGH;
- trigger de validación del watchdog.

El test del trigger no demuestra que el periférico watchdog resetee el Nano.
Esa propiedad se midió físicamente.

---

## 36. Memoria final

| Entorno | SRAM estática | Flash |
| --- | ---: | ---: |
| AVR directo | `230 B` (`11.2%`) | `17738 B` (`57.7%`) |
| Arduino referencia | `239 B` (`11.7%`) | `18032 B` (`58.7%`) |
| AVR validación watchdog | `231 B` (`11.3%`) | `18076 B` (`58.8%`) |
| Arduino validación watchdog | `240 B` (`11.7%`) | `18370 B` (`59.8%`) |

Respecto a `v1.2`, producción directa creció 13 bytes de SRAM y 840 bytes de
flash. No se añadió asignación dinámica.

---

## 37. Estado real de la EEPROM en `v1.3`

Cada registro de tara o calibración utiliza un único slot con:

- magic;
- versión;
- valor;
- CRC.

El backend compara bytes antes de escribirlos. En AVR-LibC, la familia
`eeprom_update_*()` aplica la misma idea: leer primero y omitir la programación
cuando el nuevo byte es idéntico.

Eso reduce escrituras innecesarias, pero no es wear leveling. Si un byte cambia
cada vez, sigue desgastándose siempre la misma celda física.

---

## 38. Resistencia y estimación de vida útil

El datasheet del ATmega328P especifica al menos `100000` ciclos de
escritura/borrado por celda EEPROM. Una aproximación conservadora para la celda
más caliente es:

| Escrituras diarias | Tiempo hasta 100000 |
| ---: | ---: |
| 1 | unos 274 años |
| 10 | unos 27.4 años |
| 100 | unos 2.74 años |
| 1000 | unos 100 días |

No se divide `100000` entre el número de bytes del registro. Cada posición
tiene su propia resistencia; interesa la celda que más veces cambia.

En el proyecto actual solo se escribe tras una tara, calibración o borrado
deliberado. No existe guardado periódico. Por eso el desgaste no justificaba
añadir complejidad a producción.

---

## 39. CRC no significa recuperación transaccional

El CRC permite detectar que el conjunto de bytes no es válido. Si se corta la
alimentación mientras se sobrescribe el único slot:

```text
registro anterior parcialmente destruido
-> registro nuevo incompleto
-> CRC inválido al arrancar
```

La corrupción se detecta, pero el valor anterior puede haberse perdido. La
detección evita aceptar basura; no recupera automáticamente el último commit.

---

## 40. Doble slot A/B

Una mejora orientada primero a cortes de alimentación usa dos slots:

```text
slot A: secuencia + datos + CRC + marca
slot B: secuencia + datos + CRC + marca
```

Para guardar:

1. identificar el slot válido más reciente;
2. escribir los datos en el otro slot;
3. escribir/validar su CRC;
4. publicar la marca final en último lugar;
5. conservar intacto el slot anterior hasta terminar.

Al arrancar se validan ambos y se elige la secuencia más reciente. Si el corte
ocurre antes de publicar B, A sigue disponible.

A/B duplica aproximadamente la resistencia efectiva para las celdas variables,
pero su beneficio principal aquí es conservar el último commit.

---

## 41. Wear leveling circular

Con `N` slots se escribe el siguiente slot del anillo:

```text
0 -> 1 -> 2 -> ... -> N-1 -> 0
```

Cada celda recibe aproximadamente una de cada `N` actualizaciones. En un modelo
ideal, 16 slots multiplican por unas 16 veces el número de commits antes de que
la celda más caliente alcance su presupuesto.

No toda la EEPROM puede usarse sin pensar:

- tara y calibración necesitan regiones separadas o un formato común;
- los slots deben caber íntegramente;
- el contador de secuencia también se desgasta, por lo que debe viajar dentro
  de cada slot;
- el escaneo de startup debe tratar slots corruptos e interrupciones;
- hay que definir cómo comparar secuencias cuando el contador desborda.

---

## 42. Comparar secuencias con rollover

Si la secuencia es `uint32_t`, después de `0xFFFFFFFF` aparece `0`. Una
comparación ordinaria `a > b` falla alrededor del rollover.

Una técnica modular es considerar `a` posterior a `b` cuando:

```c
(int32_t)(a - b) > 0
```

Esto funciona si la distancia real entre candidatos válidos es menor que la
mitad del rango. El mismo principio conceptual aparece en los deadlines de
`millis()`, aunque allí se compara tiempo transcurrido con un intervalo.

---

## 43. Orden de commit frente a corte de alimentación

Un formato educativo posible es:

```c
struct slot
{
    uint32_t magic;
    uint8_t version;
    uint32_t sequence;
    payload_t payload;
    uint16_t crc;
    uint8_t committed;
};
```

La marca debe escribirse al final. Antes de reutilizar un slot puede marcarse
inválido, escribir cuerpo y CRC, releer/verificar y publicar.

Pero «un byte final» no es mágicamente atómico frente a cualquier fenómeno.
El diseño debe apoyarse en las garantías reales de escritura del dispositivo,
usar brown-out detection cuando proceda y comprobar el resultado al arrancar.

El laboratorio de esta lección simula cortes después de cada byte para razonar
sobre el algoritmo. No modela analógicamente una caída lenta de tensión.

---

## 44. Laboratorio educativo de persistencia

[`wear-leveling-lab/README.md`](wear-leveling-lab/README.md) contiene:

- un modelo de EEPROM en RAM;
- una solución A/B;
- una solución circular de ocho slots;
- inyección de corte después de cualquier escritura;
- pruebas de selección del último registro válido;
- prueba de rollover de secuencia;
- contador de escrituras por celda.

El laboratorio está separado de `annotated-source/` porque no existe en
`v1.3`. Su objetivo es comparar diseños, no proponer un cambio encubierto al
firmware validado.

---

## 45. Por qué no se implementó wear leveling en producción

La decisión se basa en el patrón real:

- escrituras iniciadas por el usuario;
- ningún guardado periódico;
- comparación previa que evita bytes idénticos;
- más riesgo de introducir un bug de migración que beneficio inmediato de
  desgaste;
- `v1.5` añadirá más configuración y será un mejor momento para rediseñar el
  mapa completo.

La recomendación futura es estudiar primero A/B transaccional. Wear leveling
circular completo se justifica si aparecen taras automáticas frecuentes,
contadores persistentes, telemetría, logs o configuración escrita de forma
continua.

---

## 46. Invariantes principales de `v1.3`

1. Un código de fallo existente nunca cambia de número.
2. Un fallo desconocido recibe política terminal.
3. Durante recuperación no existe medición ni nivel normal válido.
4. Cada `app_update()` de recuperación retorna con rapidez.
5. Solo hay tres intentos y cada uno se cuenta una vez.
6. Una conversión lista en el deadline gana al timeout.
7. Recuperar el HX711 no modifica tara ni calibración.
8. Una colección interrumpida nunca se reanuda a medias.
9. Entradas recibidas durante recuperación no se reproducen después.
10. Un fallo terminal cooperativo continúa alimentando el watchdog.
11. El watchdog solo se alimenta después de completar `app_update()`.
12. Solo un load `VALID` modifica su argumento de salida.
13. El CRC detecta corrupción, pero un slot único no garantiza rollback.
14. El laboratorio de wear leveling no forma parte del tag de producción.

---

## 47. Qué no demuestra `v1.3`

La release no añade ni demuestra:

- filtro de mediana, media móvil o media recortada;
- detector de peso estable;
- rechazo general de outliers;
- detección completa de cable roto en el puente de galgas;
- plausibilidad de una lectura tras recovery;
- wear leveling EEPROM;
- recuperación A/B ante corte de alimentación;
- causa de reset preservada por el bootloader Nano;
- diagnóstico de cualquier ADC distinto del HX711.

Estas exclusiones evitan convertir el modelo de fallos en una colección de
heurísticas no validadas.

---

## 48. Método recomendado para leer el código

1. Lee `app_fault.h` y `app_fault.c`.
2. Compara `scale_read_status_t` con el antiguo resultado booleano.
3. Sigue `scale_recover()` hasta `hx711_power_down/up`.
4. Lee el `enum app_state_t` de `app.cpp`.
5. Sigue una detección hasta `enter_fault_state()`.
6. Recorre BACKOFF y WAIT_FOR_SCALE.
7. Estudia primero el caso de éxito y después el agotamiento.
8. Repite la traza desde una tara interrumpida.
9. Lee la clasificación de storage y el startup.
10. Termina con `.init3`, los entry points y el trigger de validación.
11. Contrasta cada transición con sus tests.
12. Solo después realiza el laboratorio EEPROM.

No conviene empezar por las más de dos mil líneas de `app.cpp` de principio a
fin. Primero hay que construir el mapa de estados y contratos.

---

## 49. Checklist de cierre

- [ ] Puedo explicar por qué `NO_DATA` no es todavía un error.
- [ ] Sé por qué `FAULT 03` y watchdog resuelven problemas distintos.
- [ ] Puedo trazar un intento con backoff y ready timeout.
- [ ] Sé qué ocurre exactamente al fallar el tercer intento.
- [ ] Entiendo por qué una tara interrumpida conserva el offset previo.
- [ ] Puedo justificar el descarte de UART y la supresión de botones.
- [ ] Sé por qué el watchdog se alimenta después de `app_update()`.
- [ ] Entiendo `.init3`, `.noinit`, `MCUSR` y la limitación del bootloader.
- [ ] Distingo ausencia, corrupción y error de acceso EEPROM.
- [ ] Distingo `update`, CRC, A/B y wear leveling.
- [ ] Puedo diseñar el orden de escritura de un slot frente a un corte.
- [ ] Sé qué parte es código de producción y qué parte es laboratorio.
- [ ] Puedo explicar qué demuestra cada nivel de validación.

---

## 50. Referencias

Del repositorio de producción:

- tag `v1.3-fault-recovery-and-watchdog`;
- `docs/fault-recovery-watchdog-notes.md`;
- `docs/v1.3-fault-recovery-and-watchdog-validation.md`;
- `docs/v1.3-release-notes.md`.

Documentación oficial externa:

- [Datasheet ATmega48A/PA/88A/PA/168A/PA/328/P](https://ww1.microchip.com/downloads/en/DeviceDoc/ATmega48A-PA-88A-PA-168A-PA-328-P-DS-DS40002061B.pdf);
- [AVR-LibC: EEPROM handling](https://avrdudes.github.io/avr-libc/avr-libc-user-manual/group__avr__eeprom.html).

---

## 51. Siguiente etapa

El siguiente hito de producción previsto es:

```text
v1.4-measurement-robustness
```

Debe comenzar capturando datos brutos reales antes de elegir filtros, rechazo
de outliers o detección de estabilidad. La Lección 21 no adelanta esas
decisiones.

---

## Recursos de la lección

- [`annotated-source/`](annotated-source/README.md): copia completa del firmware
  y tests de `v1.3`, conservando anotaciones anteriores donde el código no
  cambió.
- [`exercises.md`](exercises.md): ejercicios conceptuales y prácticos.
- [`solutions.md`](solutions.md): soluciones razonadas.
- [`wear-leveling-lab/`](wear-leveling-lab/README.md): modelo educativo A/B y
  circular con inyección de cortes.
- [`evidence/`](evidence/): capturas reales de `PD_SCK` usadas en la validación.
