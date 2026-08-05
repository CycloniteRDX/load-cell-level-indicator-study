# Lección 18 — Integración del prototipo funcional

## Referencia histórica

Esta lección estudia la evolución real comprendida entre:

```text
v0.16-direct-avr-entrypoint
```

y:

```text
v1.0-functional-prototype
```

La referencia anterior exacta es:

```text
65be292f74585d4c3d552c6cff8d4ae3364a8bc9
```

La primera modificación de la etapa es:

```text
f9b998baa71806caeea1c94e18e88f5211908009
```

La referencia final exacta es:

```text
58ccfea8c208eca95d0023c450fba84a2333d325
```

El tag anotado `v1.0-functional-prototype` tiene como objeto:

```text
d657304e3ad27e092c719997d3badca0603b56b1
```

y apunta al commit final indicado arriba.

La etapa contiene cinco commits:

| Orden | Commit | Tipo | Papel en la etapa |
| ---: | --- | --- | --- |
| 1 | `f9b998b` | Documentación | Añade el README operativo del proyecto |
| 2 | `ce2e2ed` | Test/Tooling | Añade el ejecutor completo de regresión nativa |
| 3 | `162e346` | Documentación | Define el contenido y los criterios de `v1.0` |
| 4 | `7828fed` | Documentación | Homogeneiza el historial en inglés |
| 5 | `58ccfea` | Merge | Integra `release/v1.0-functional-prototype` |

La idea central de la etapa es:

```mermaid
flowchart TD
    B["Firmware v0.16"] --> R["Baseline reproducible"]
    T["177 tests"] --> R
    H["Validación física"] --> R
    D["Documentación y límites"] --> R
    R --> V["v1.0-functional-prototype"]
```

`v1.0` no añade una gran función a la aplicación. Convierte el estado funcional
de `v0.16` en un hito identificable, documentado, repetible y conscientemente
limitado.

## Archivos de la lección

- `README.md`: integración, release, validación, memoria y límites.
- `annotated-source/`: firmware, configuración, ocho suites y runner de `v1.0`.
- `exercises.md`: 104 ejercicios graduados.
- `solutions.md`: 104 soluciones razonadas.

La fuente anotada contiene 66 archivos de código, configuración o tooling. Los
65 archivos heredados conservan el firmware y los tests de `v0.16`; el archivo
nuevo es `scripts/run-native-tests.ps1`. Al retirar comentarios educativos y
formato, las 66 copias conservan 161.262 caracteres efectivos idénticos al tag.

---

## 1. Objetivos de aprendizaje

Al terminar esta lección deberíamos poder explicar:

1. Por qué una release puede ser importante sin cambiar el firmware.
2. Qué diferencia existe entre función, integración y cierre de release.
3. Qué significa `v1.0-functional-prototype` dentro de este proyecto.
4. Por qué `1.0` no convierte el dispositivo en producto industrial.
5. Por qué el nombre del tag no aplica estrictamente SemVer.
6. Qué información debe aportar el README raíz.
7. Cómo la documentación forma parte de la reproducibilidad.
8. Qué capacidades exactas se aceptan como baseline.
9. Qué limitaciones se declaran deliberadamente.
10. Qué función cumple una nota de release.
11. Por qué se homogeneiza en inglés el repositorio de producción.
12. Qué cambia realmente entre `v0.16` y `v1.0`.
13. Por qué los archivos de firmware permanecen idénticos.
14. Qué es una regresión completa.
15. Cómo se distribuyen los 177 tests entre ocho entornos.
16. Qué automatiza el script PowerShell.
17. Por qué el script no se compila para AVR.
18. Qué aportan `[CmdletBinding()]` y `param()`.
19. Qué comprueba `Set-StrictMode`.
20. Qué efecto tiene `$ErrorActionPreference = "Stop"`.
21. Cómo se localiza `pio` mediante `Get-Command`.
22. Por qué existe un fallback de instalación.
23. Qué hacen `Join-Path` y `Test-Path -LiteralPath`.
24. Cómo comunica `throw` un fallo de infraestructura.
25. Por qué los entornos se guardan en un array ordenado.
26. Cómo funciona el `foreach` secuencial.
27. Qué hace el operador de llamada `&`.
28. Por qué se captura inmediatamente `$LASTEXITCODE`.
29. Qué significa una política *fail-fast*.
30. Cómo se propaga un fallo al proceso invocador.
31. Qué demuestra y qué no demuestra el mensaje de 177 tests.
32. Qué precondición de directorio de trabajo conserva el script.
33. Cómo se relacionan unit tests, build y prueba física.
34. Qué diferencia hay entre evidencia y criterio de aceptación.
35. Por qué se conservan dos builds de entrada.
36. Cómo se interpreta la memoria de producción.
37. Por qué la reducción de memoria no era el objetivo principal.
38. Qué demuestra el diff del tag.
39. Cómo se mantiene trazabilidad entre commits y documentos.
40. Qué significa crear un tag anotado sobre un merge.
41. Por qué el árbol limpio y el tag remoto son criterios de release.
42. Qué desfase editorial conserva el README histórico.
43. Por qué documentar limitaciones aumenta la calidad.
44. Qué trabajo se difiere de forma consciente.
45. Por qué la tara segura no pertenece todavía a `v1.0`.
46. Cómo leer la fuente anotada de una etapa sin cambio funcional.
47. Qué riesgos evita congelar una baseline recuperable.
48. Qué comprobaciones permiten afirmar que la release es reproducible.

Comprobación:

- [ ] Puedo defender `v1.0` usando evidencias y límites, no solo el número del tag.

---

## 2. El problema exacto que resuelve `v1.0`

`v0.16` ya era el firmware funcional completo de la primera fase. Tenía punto
de entrada propio, backends AVR directos, calibración persistente y 177 pruebas.
Sin embargo, un commit funcional no responde por sí solo preguntas de uso:

- ¿Qué hardware espera el programa?
- ¿Qué pines y controles utiliza?
- ¿Cómo se compila, carga y prueba?
- ¿Qué funciones forman el alcance aceptado?
- ¿Qué riesgos y limitaciones permanecen?
- ¿Qué evidencia permite recuperar el mismo estado meses después?

La release resuelve esa carencia de integración. No sustituye una API del
firmware: establece una baseline con instrucciones, inventario de pruebas,
medidas, criterios de aceptación y un identificador Git estable.

Comprobación:

- [ ] Sé explicar por qué `v0.16` era funcional y `v1.0` añade cierre.

---

## 3. Una release no tiene que añadir una función

Un commit de función cambia el comportamiento del producto. Un commit de
release puede cambiar la capacidad de entregar, reproducir y evaluar ese
producto.

En este tramo:

| Dimensión | `v0.16` | `v1.0` |
| --- | --- | --- |
| Firmware AVR | Funcional | Idéntico |
| Tests existentes | 177 | Los mismos 177 |
| Ejecución completa | Manual, ocho órdenes | Un script secuencial |
| Guía de usuario | Notas dispersas | README raíz |
| Criterios de cierre | Implícitos | Explícitos |
| Identificador final | Hito técnico | Release funcional |

El valor está en convertir múltiples evidencias dispersas en una definición de
terminado verificable.

Comprobación:

- [ ] Distingo valor de producto de cambio de comportamiento.

---

## 4. Qué cambia realmente en el árbol

El diff exacto desde `v0.16` contiene cuatro rutas:

```text
A  README.md
M  docs/project-seed.md
A  docs/v1.0-release-notes.md
A  scripts/run-native-tests.ps1
```

No cambia ninguna ruta bajo:

```text
include/
src/
test/
platformio.ini
```

Por ello, el binario producido por los mismos entornos conserva el código de
`v0.16`. Los documentos y el script no forman parte de `build_src_filter` ni se
compilan para AVR.

Comprobación:

- [ ] Puedo demostrar el alcance con `git diff --name-status`.

---

## 5. Qué significa `v1.0-functional-prototype`

El nombre define dos cosas:

- **Functional prototype:** el sistema cumple el recorrido funcional acordado
  sobre el hardware del prototipo.
- **v1.0:** termina la primera fase de desarrollo y se congela una referencia
  completa y recuperable.

No afirma que el dispositivo esté certificado, fabricable en serie, protegido
frente a todos los fallos o preparado para una instalación industrial.

Una versión puede ser `1.0` respecto a su propia definición de terminado y
seguir siendo un prototipo respecto al ciclo de vida de un producto físico.

Comprobación:

- [ ] Puedo usar las dos partes del nombre sin omitir ninguna.

---

## 6. Relación con Semantic Versioning

Semantic Versioning define `1.0.0` alrededor de una API pública estable. Este
proyecto usa una convención histórica propia:

```text
v1.0-functional-prototype
```

El identificador tiene dos componentes numéricos y un descriptor de hito; no es
una aplicación estricta de la gramática SemVer 2.0. Tampoco se había declarado
una API pública consumida por otros paquetes.

La idea útil que sí comparte con SemVer es comunicar significado y no tratar el
número como decoración. Aquí el significado está escrito en los criterios de
aceptación de la release.

Comprobación:

- [ ] No deduzco reglas SemVer que el repositorio no declaró.

---

## 7. Funcional no significa industrial

El prototipo usa hardware de desarrollo, módulos comerciales y LED de baja
tensión. No incluye:

- Etapa de potencia de 24 V.
- PCB propia.
- Caja o conectores industriales.
- Estudio EMC o ambiental.
- Watchdog y recuperación completa de fallos.
- Certificación comercial o de seguridad.

La documentación evita que el número `1.0` oculte estas ausencias. En sistemas
embebidos, el firmware es solo una parte del producto físico.

Comprobación:

- [ ] Puedo separar madurez del firmware y madurez del producto.

---

## 8. El README como interfaz operativa

El nuevo `README.md` responde al recorrido de una persona que llega al
repositorio sin conocer las conversaciones previas:

1. Qué hace el sistema.
2. Qué hardware necesita.
3. Cómo se conecta.
4. Cómo se comportan LED y botones.
5. Cómo se usa la consola.
6. Cómo se calibra.
7. Cómo está organizada la arquitectura.
8. Cómo se compila, carga, monitoriza y prueba.
9. Qué memoria ocupa.
10. Qué limitaciones y precauciones existen.

Esto convierte conocimiento tácito en una interfaz de operación legible.

Comprobación:

- [ ] Puedo localizar en el README cada necesidad de un usuario nuevo.

---

## 9. Hardware y pinout documentados

La release fija el objetivo soportado:

```text
Arduino Nano
ATmega328P
16 MHz
new Nano bootloader configuration
```

También relaciona D0–D8 con USART, HX711, botones y LED. El pinout no modifica
`config.h`: documenta sus valores para poder montar y revisar el prototipo sin
inferirlos de las constantes.

La tabla añade significado eléctrico, por ejemplo botones activos a nivel bajo
mediante pull-up interna y LED activos a nivel alto.

Comprobación:

- [ ] Distingo documentar una configuración de cambiarla.

---

## 10. Procedimientos de uso reproducibles

La documentación transforma acciones informales en secuencias:

- Arranque con plataforma o recipiente vacío.
- Tara manual mediante D4 o `t`.
- Calibración física mediante pulsación larga y confirmaciones.
- Calibración serie mediante `c` y cancelación mediante `q`.
- Guardado con `s` e invalidación con `x`.
- Cierre del monitor serie antes de una nueva carga.

Un procedimiento reproducible reduce diferencias entre “el código funciona” y
“otra persona sabe hacerlo funcionar”.

Comprobación:

- [ ] Puedo seguir la calibración sin consultar `app.cpp`.

---

## 11. Arquitectura como mapa del producto

El README muestra la cadena de arranque y las dependencias:

```text
bootloader → startup AVR-LibC → main_avr.cpp → app.cpp
```

y desde la aplicación hacia módulos, driver y HAL. El diagrama no añade capas;
resume la arquitectura ya construida en lecciones anteriores.

Esta distinción es importante: un documento arquitectónico debe describir el
sistema real. No basta con dibujar la arquitectura deseada si el build enlaza
otra cosa.

Comprobación:

- [ ] Puedo contrastar cada bloque del mapa con una ruta real.

---

## 12. Requisitos y órdenes de build

La release conserva dos entornos:

```powershell
pio run -e nanoatmega328new
pio run -e nanoatmega328new_arduino
```

El primero es producción directa. El segundo conserva el entry point Arduino
como comparación controlada. El README separa build, upload y monitor porque
producen artefactos o interacciones diferentes.

El puerto serie es además un recurso exclusivo: mantener abierto el monitor
puede impedir que la herramienta de carga abra el mismo puerto.

Comprobación:

- [ ] Sé qué comando corresponde a producción y cuál a referencia.

---

## 13. Reproducibilidad frente a “funciona en mi equipo”

La reproducibilidad no exige que dos equipos sean idénticos. Exige declarar las
precondiciones suficientes para repetir el resultado:

- Repositorio y tag exactos.
- Toolchain y entorno de PlatformIO.
- Placa y configuración de bootloader.
- Órdenes de build y test.
- Hardware y conexiones.
- Procedimientos de operación.
- Resultados esperados.

El tag fija los bytes; la documentación explica cómo convertirlos en evidencia.

Comprobación:

- [ ] Puedo enumerar información que Git no deduce del código.

---

## 14. Inventario completo de regresión

La release registra ocho entornos:

| Entorno | Casos |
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

El total no es una nueva cobertura creada en `v1.0`; agrupa las suites
acumuladas desde `v0.7` hasta `v0.15`.

Comprobación:

- [ ] Puedo reconstruir 177 sumando las ocho filas.

---

## 15. Por qué añadir un runner

Antes se necesitaban ocho órdenes separadas. Esa repetición abre varios fallos:

- Olvidar una suite.
- Ejecutarlas en un orden distinto al documentado.
- No observar un exit code fallido.
- Dar por completa una regresión parcial.

El runner no mejora cada test individual. Mejora la operación que los agrupa y
ofrece un resultado global apto para una persona o futura automatización.

Comprobación:

- [ ] Distingo suite, entorno y regresión completa.

---

## 16. PowerShell vive en el host

`run-native-tests.ps1` se ejecuta en el ordenador de desarrollo:

```text
PowerShell → PlatformIO → compilador host → ejecutables Unity
```

No se transforma en instrucciones AVR, no ocupa Flash ni SRAM y no se carga en
el Nano. El adjetivo *native* significa aquí que los tests corren de forma
nativa en el host, no que sean código nativo del ATmega328P.

Comprobación:

- [ ] Puedo identificar CPU y proceso de cada etapa del runner.

---

## 17. Cabecera del script

El archivo comienza con:

```powershell
[CmdletBinding()]
param()
```

`CmdletBinding` habilita comportamiento de script avanzado. `param()` declara
explícitamente una lista vacía de parámetros. No son necesarios para ejecutar
la regresión actual, pero dejan una cabecera clara para futuras opciones.

No debe confundirse `param()` con llamar a una función de C. Es una construcción
del lenguaje PowerShell evaluada al cargar el script.

Comprobación:

- [ ] Sé por qué `param()` está vacío y sigue siendo válido.

---

## 18. `Set-StrictMode`

```powershell
Set-StrictMode -Version Latest
```

El modo estricto hace visibles usos dudosos, especialmente variables no
inicializadas o accesos inválidos que podrían convertirse silenciosamente en
`$null` según la versión y el contexto.

No verifica que cada test pase ni que PlatformIO exista. Es una defensa sobre
la propia semántica del script.

Comprobación:

- [ ] No atribuyo a StrictMode funciones del runner de tests.

---

## 19. `$ErrorActionPreference = "Stop"`

PowerShell distingue errores terminantes y no terminantes. Esta preferencia
solicita que los errores de cmdlets sujetos a la política detengan la ejecución.

Sin embargo, `pio` es un programa nativo. Un exit code distinto de cero no se
trata de la misma forma en todas las versiones de PowerShell; por eso el script
comprueba además `$LASTEXITCODE`.

Las dos defensas cubren categorías distintas:

| Mecanismo | Fallo principal observado |
| --- | --- |
| `ErrorActionPreference` | Cmdlet o error PowerShell |
| `$LASTEXITCODE` | Programa nativo ejecutado |

Comprobación:

- [ ] Puedo justificar por qué aparecen ambos.

---

## 20. La función `Find-PlatformIO`

La función encapsula una única responsabilidad: devolver una ruta ejecutable o
fallar con una explicación.

Primero intenta:

```powershell
Get-Command -Name "pio" -CommandType Application
```

Si no encuentra la aplicación en `PATH`, prueba la ubicación típica creada por
la extensión de PlatformIO para Windows. La lógica de tests no necesita conocer
cuál de las dos vías tuvo éxito.

Comprobación:

- [ ] Puedo expresar el contrato de la función como éxito o excepción.

---

## 21. `Get-Command` y `-CommandType Application`

`Get-Command` aplica la resolución de comandos de PowerShell. Limitar el tipo a
`Application` evita aceptar una función, alias u otro elemento con el nombre
`pio` cuando se busca el ejecutable real.

`-ErrorAction SilentlyContinue` solo se usa durante esta prueba opcional. La
ausencia no se imprime todavía porque existe una segunda ruta posible.

Comprobación:

- [ ] Sé por qué ocultar este error concreto no oculta el fallo final.

---

## 22. Fallback de instalación

La ruta alternativa se construye con:

```powershell
Join-Path $HOME ".platformio\penv\Scripts\pio.exe"
```

`$HOME` es una variable automática del usuario, no una cadena escrita en el
repositorio. `Join-Path` expresa la relación padre/hijo sin concatenar a mano.

El fallback está orientado a la instalación típica de Windows descrita por el
README. No intenta descubrir todos los layouts posibles de PowerShell, Linux o
macOS.

Comprobación:

- [ ] Puedo señalar el alcance deliberado de la detección.

---

## 23. `Test-Path -LiteralPath`

La comprobación:

```powershell
Test-Path -LiteralPath $defaultPath
```

devuelve verdadero si existe la ruta. `LiteralPath` evita interpretar
caracteres como patrones. En caso afirmativo, `return` envía la cadena de ruta
como salida de la función.

Comprobar existencia no garantiza por sí solo que el ejecutable sea válido. Si
la ejecución posterior falla, el exit code o el error terminante cerrarán el
script.

Comprobación:

- [ ] Distingo existencia de ejecución correcta.

---

## 24. Fallo explícito mediante `throw`

Si no existe ninguna ruta, el script lanza un here-string con diagnóstico:

```text
PlatformIO Core was not found.
```

El mensaje incluye una acción y la ruta que se esperaba. Es mejor que permitir
un error posterior ambiguo al intentar invocar `$null` o un nombre inexistente.

Este fallo ocurre antes de ejecutar suites: es un fallo de infraestructura, no
un test rojo.

Comprobación:

- [ ] Puedo clasificar el error antes de mirar Unity.

---

## 25. Array de entornos

`$testEnvironments = @(...)` fija explícitamente los ocho entornos. El orden es
determinista y coincide con la documentación de inventario.

El runner no descubre automáticamente todos los entornos `native_*` de
`platformio.ini`. Esa decisión tiene una ventaja y un coste:

- Ventaja: el conjunto aceptado es explícito y revisable.
- Coste: una suite nueva exige actualizar también el script.

Comprobación:

- [ ] Sé qué archivo debe cambiar al añadir una novena suite.

---

## 26. Contadores de progreso

```powershell
$completedSuites = 0
$totalSuites = $testEnvironments.Count
```

El total deriva del array para no repetir el número ocho. El contador completado
solo aumenta después de observar exit code cero.

La etiqueta `[n/8]` informa progreso humano; no cambia la orden de PlatformIO ni
la lógica de aceptación.

Comprobación:

- [ ] Puedo predecir el contador mostrado en la tercera suite.

---

## 27. Iteración secuencial

El `foreach` ejecuta una suite y espera su terminación antes de iniciar la
siguiente. No existe paralelismo.

La secuencia simplifica la salida y evita que varios builds escriban
simultáneamente en directorios que PlatformIO pueda compartir. El coste es una
duración total aproximadamente igual a la suma de las ocho ejecuciones.

Comprobación:

- [ ] Puedo explicar por qué secuencial es una política, no una limitación del lenguaje.

---

## 28. Operador `&` y argumentos

PowerShell necesita el operador de llamada para ejecutar una ruta guardada en
una variable:

```powershell
& $platformIO test -e $environment
```

Los backticks del archivo histórico solo continúan visualmente la orden. Los
argumentos efectivos son `test`, `-e` y el nombre actual.

No se construye una línea de shell y no se evalúa mediante una segunda capa de
texto. La ruta y cada argumento permanecen como elementos separados.

Comprobación:

- [ ] Puedo reescribir la invocación en una sola línea sin cambiarla.

---

## 29. Captura de `$LASTEXITCODE`

Después de `pio`, el script copia inmediatamente:

```powershell
$testExitCode = $LASTEXITCODE
```

La variable automática pertenece al último programa nativo ejecutado. Guardarla
evita que una orden posterior reemplace el valor antes de decidir.

El contrato habitual es:

```text
0     → éxito
no 0  → fallo
```

Comprobación:

- [ ] Sé por qué no basta con mirar texto verde o rojo.

---

## 30. Política *fail-fast*

Ante el primer código distinto de cero, el runner:

1. Escribe el entorno y código en stderr.
2. Ejecuta `exit $testExitCode`.
3. No inicia los entornos restantes.

Esto entrega feedback rápido y preserva el error original. No ofrece en una sola
ronda la lista de todos los posibles fallos posteriores; después de corregir el
primero debe repetirse la regresión.

Comprobación:

- [ ] Puedo comparar *fail-fast* con recopilar todos los fallos.

---

## 31. Éxito global y límite del inventario

Llegar a:

```powershell
exit 0
```

demuestra que los ocho procesos devolvieron cero. El texto:

```text
Expected project test inventory: 177 tests
```

no cuenta dinámicamente los casos. Si alguien eliminase accidentalmente un test
pero la suite siguiese pasando, el runner aún mostraría el inventario esperado.
La revisión debe contrastar la salida de PlatformIO o añadir en el futuro una
comprobación estructurada.

Comprobación:

- [ ] No confundo una constante informativa con una aserción ejecutable.

---

## 32. Precondición de directorio de trabajo

El script no ejecuta `Set-Location` ni pasa `--project-dir`. Por tanto, espera
que la terminal esté situada en la raíz del repositorio al invocarlo:

```powershell
.\scripts\run-native-tests.ps1
```

La ruta del propio script puede localizarse con `$PSScriptRoot`, pero el commit
histórico no usa esa mejora. No se corrige dentro de una copia equivalente.

Comprobación:

- [ ] Puedo diagnosticar una ejecución iniciada desde otro directorio.

---

## 33. Alternativas de diseño del runner

Otras opciones posibles habrían sido:

- Ejecutar todos los entornos en una sola orden de PlatformIO.
- Usar un script Bash.
- Añadir un target de Make o task de VS Code.
- Implementar una matriz en CI.
- Descubrir automáticamente entornos por nombre.

PowerShell encajaba con el equipo Windows usado en el proyecto y resolvía el
problema inmediato con una dependencia ya disponible. Elegirlo no convierte el
firmware en dependiente de PowerShell.

Comprobación:

- [ ] Evalúo la herramienta según el host y la necesidad real.

---

## 34. Matriz de validación

Ninguna comprobación única demuestra todo el sistema:

| Evidencia | Qué demuestra | Qué no demuestra sola |
| --- | --- | --- |
| Tests nativos | Lógica determinista en host | Registros y hardware real |
| Build AVR | Compilación y enlace del target | Comportamiento físico |
| Memoria | Tamaño estático del artefacto | Corrección funcional |
| Inspección ELF | Símbolos y composición | Señales eléctricas |
| Prueba física | Integración en el prototipo | Todas las entradas posibles |
| Documentación | Repetibilidad y límites | Que las órdenes se ejecutaron |

La confianza procede de combinar evidencias con alcances complementarios.

Comprobación:

- [ ] Puedo señalar una carencia de cada fila.

---

## 35. Papel de los 177 tests

Los tests protegen módulos donde inputs y outputs pueden controlarse mediante
fakes: botones, protocolo HX711, niveles, patrones, escala, registros de
calibración, consola y espera.

No prueban directamente el backend físico AVR porque durante los entornos
nativos esos símbolos se sustituyen o se excluyen. Su gran valor en esta release
es confirmar que integrar documentación y tooling no alteró la lógica conocida.

Comprobación:

- [ ] Sé por qué pasar 177 tests no prueba un cable DOUT.

---

## 36. Build de producción y build de referencia

Los dos builds permiten una comparación controlada:

| Entorno | Entry point | Arduino Core |
| --- | --- | --- |
| `nanoatmega328new` | `main_avr.cpp` | No |
| `nanoatmega328new_arduino` | `main_arduino.cpp` | Sí |

Los backends de periféricos siguen siendo directos en ambos. Así, la diferencia
de memoria se atribuye principalmente al modelo de entrada/Core, no a cambiar a
la vez GPIO, tiempo, EEPROM y USART.

Comprobación:

- [ ] Puedo explicar qué variable mantiene controlada la comparación.

---

## 37. Validación física integrada

Las notas de release registran, entre otros resultados:

- Carga por el bootloader existente.
- Arranque y banner serie.
- Timer1 y USART0 en transmisión y recepción.
- Botones, tara, calibración y cancelación.
- Persistencia EEPROM.
- Niveles, parpadeo y patrones temporales.
- Comunicación HX711 y salida de peso.
- Reset, ciclo completo de alimentación y cargas repetidas.

También se probó la secuencia directa → Arduino → directa para comprobar que
conservar el entorno de referencia no dañaba la capacidad de volver a producción.

Comprobación:

- [ ] Sé qué parte de la evidencia depende necesariamente del Nano.

---

## 38. Memoria congelada como baseline

La release registra:

| Build | SRAM estática | Flash |
| --- | ---: | ---: |
| AVR directo | 194 bytes | 11.356 bytes |
| Referencia Arduino | 203 bytes | 11.664 bytes |
| Diferencia | −9 bytes | −308 bytes |

Son medidas de esos builds concretos, no tamaños universales del Arduino Core.
Tampoco incluyen stack dinámico máximo ni todos los estados posibles de runtime.

El objetivo de la migración era poseer y comprender la plataforma; el ahorro es
una consecuencia medida, no el criterio que justificó la arquitectura.

Comprobación:

- [ ] Interpreto SRAM estática sin confundirla con margen total garantizado.

---

## 39. Por qué la memoria no cambia en `v1.0`

Los cuatro cambios de release quedan fuera de los inputs del compilador AVR. El
firmware, la configuración de build y las suites conservan sus bytes.

Por tanto, `v1.0` adopta como baseline las medidas verificadas en `v0.16`. Si un
build posterior con otra versión de toolchain produjese cifras distintas, no
invalidaría la historia: habría que registrar la nueva toolchain y comparar en
condiciones controladas.

Comprobación:

- [ ] Sé cuándo una variación de tamaño requiere investigar el entorno.

---

## 40. `project-seed.md` en inglés

El commit `7828fed` cambia 308 líneas añadidas y 304 eliminadas dentro del
historial largo. Su objetivo es homogeneizar en inglés la documentación del
repositorio de producción.

No se debe leer el tamaño del diff como 612 líneas de firmware. El archivo es
Markdown y el cambio es principalmente traducción editorial de la parte
histórica que aún estaba en castellano.

El repositorio de estudio continúa en castellano porque tiene un público y un
propósito pedagógico diferentes.

Comprobación:

- [ ] Clasifico un diff por ruta y semántica antes de valorar su tamaño.

---

## 41. Función de las notas de release

`docs/v1.0-release-notes.md` fija una fotografía más estricta que el README:

- Identificador y estado.
- Target de producción.
- Capacidades aceptadas.
- Arquitectura de arranque y fuentes.
- Regresión y memoria.
- Validación física.
- Alcance de hardware.
- Limitaciones y trabajo diferido.
- Criterios de aceptación.
- Historial de tags.

El README ayuda a usar el proyecto. Las notas justifican por qué ese estado
merece el tag.

Comprobación:

- [ ] Distingo guía operativa de acta de release.

---

## 42. Criterios de aceptación

La release se declara completa cuando se cumplen catorce condiciones:

1. Firmware validado funcionalmente.
2. Entorno de producción bare-metal.
3. Arduino Core ausente de la ejecución de producción.
4. Bootloader Nano todavía funcional.
5. Los 177 tests pasan.
6. SRAM y Flash están registradas.
7. Existe un README completo.
8. Existe un runner de regresión de una orden.
9. Las limitaciones están documentadas.
10. El trabajo diferido está documentado.
11. La rama de release está integrada.
12. Existe el tag anotado.
13. El tag existe en remoto.
14. El árbol final está limpio.

La lista transforma “parece terminado” en condiciones observables.

Comprobación:

- [ ] Puedo asociar una evidencia concreta con cada condición.

---

## 43. Evolución commit a commit

### `f9b998b` — README

Hace operable el repositorio para una persona nueva.

### `ce2e2ed` — runner

Convierte ocho ejecuciones en una regresión global fail-fast.

### `162e346` — release notes

Define alcance, evidencia, límites y criterios de aceptación.

### `7828fed` — idioma

Homogeneiza la documentación histórica de producción en inglés.

### `58ccfea` — integración

Une la rama de release a `main` mediante un merge explícito.

Comprobación:

- [ ] Puedo explicar por qué el orden construye una release progresivamente.

---

## 44. Topología del merge

El commit `58ccfea` tiene dos padres:

```text
primer padre:  65be292  v0.16 en main
segundo padre: 7828fed  punta de release/v1.0-functional-prototype
```

El merge conserva la frontera de integración. Los cuatro commits de contenido
permanecen visibles en el segundo padre; no se aplastan en una única modificación.

La topología cuenta cómo se preparó y aceptó la release, además de conservar el
estado final de archivos.

Comprobación:

- [ ] Puedo explicar ambos padres sin tratarlos como versiones alternativas.

---

## 45. Tag anotado y commit

Un tag anotado es un objeto Git con nombre, autoría, fecha y mensaje que apunta
a otro objeto, normalmente un commit. En este caso:

```text
d657304...  tag object
    ↓
58ccfea...  merge commit
```

Hacer checkout del tag recupera el árbol del merge. El objeto de tag no es un
commit adicional de firmware.

El mensaje resume el hito: prototipo funcional bare-metal completo.

Comprobación:

- [ ] Distingo hash de tag y hash de commit apuntado.

---

## 46. Remoto y árbol limpio

Un tag solo local no garantiza que otra máquina pueda recuperarlo. Por eso los
criterios incluyen su publicación remota.

Un árbol limpio garantiza que la evidencia no dependía de modificaciones sin
commit. No demuestra por sí solo que el firmware funcione, pero elimina una
ambigüedad importante: los bytes probados deben corresponder al identificador
publicado.

Comprobación:

- [ ] Puedo explicar qué riesgo cubre cada criterio Git.

---

## 47. Desfase editorial histórico del README

El README añadido en `f9b998b` dice todavía:

```text
functional prototype / v1.0 release candidate
Latest completed milestone: v0.16-direct-avr-entrypoint
```

Eso era correcto al escribirlo: la rama estaba preparando `v1.0`. El archivo no
se actualizó después para sustituir *release candidate* por release publicada.

El tag y sus notas de release sí establecen el cierre final. La lección conserva
el desfase como hecho histórico; no lo modifica silenciosamente dentro de la
copia equivalente.

Comprobación:

- [ ] Sé resolver la aparente contradicción usando cronología y fuentes.

---

## 48. Limitaciones conocidas

La release declara, entre otras:

- Operaciones de arranque, tara y calibración bloqueantes.
- Ausencia de FSM de fallos completa y watchdog.
- Diagnóstico HX711 incompleto.
- Sin detección de peso estable ni rechazo avanzado de outliers.
- Umbrales y masa de referencia en compilación.
- Un único registro EEPROM sin wear levelling.
- Solo HX711 y ATmega328P Nano.
- Sin LoRa, PCB, potencia de 24 V, caja, EMC o certificación.

Una limitación documentada no deja de existir, pero deja de ser una sorpresa.

Comprobación:

- [ ] Puedo separar limitación aceptada de defecto desconocido.

---

## 49. Seguridad eléctrica fuera del firmware

El README advierte que una torre de 24 V no se conecta a un pin del Nano. Harían
falta drivers adecuados, regulación, masas o aislamiento definidos para el
sistema, protección frente a transitorios y validación con alimentación limitada.

Esta advertencia pertenece a `v1.0` aunque no exista hardware de potencia en el
repositorio: delimita explícitamente qué uso no está soportado.

Comprobación:

- [ ] No deduzco seguridad de instalación a partir de tests de firmware.

---

## 50. La deuda de tara segura

`v1.0` espera unos tres segundos y realiza tara automática. El procedimiento
pide arrancar con la plataforma vacía o solo con el recipiente que deba formar
parte del cero.

Si se pierde alimentación con contenido sobre la célula, una tara automática
puede convertir esa carga en el nuevo cero. El mecanismo de tara funciona; la
política de cuándo usarlo es insegura para ese escenario.

La release no anticipa la solución. Persistir el offset, restaurarlo y exigir
una tara deliberada cuando falte pertenecerán a `v1.1-safe-startup-tare`.

Comprobación:

- [ ] Puedo formular el fallo sin culpar al protocolo HX711.

---

## 51. Guía de lectura de la fuente anotada

La lectura recomendada es:

1. `scripts/run-native-tests.ps1` para estudiar el único código nuevo.
2. `platformio.ini` para relacionar sus ocho nombres con entornos reales.
3. Una suite pequeña, como `test_time_delay`, para seguir runner → entorno → test.
4. `main_avr.cpp` y `app.cpp` para reconstruir el camino de producción.
5. Los módulos, fakes y backends heredados según la duda concreta.

No es necesario releer linealmente los 65 archivos que no cambiaron. Su
presencia completa permite consultar cualquier relación y demostrar equivalencia.

Comprobación:

- [ ] Empiezo por el delta sin perder la visión del árbol final.

---

## 52. Errores conceptuales frecuentes

### “Si no cambia `src/`, la release no aporta nada”

Aporta reproducibilidad, uso, límites, aceptación y trazabilidad.

### “177 tests significan que el hardware está completamente probado”

Son pruebas nativas; la integración física necesita evidencia separada.

### “El script verifica por sí mismo que existen exactamente 177 casos”

No. Verifica ocho exit codes y muestra el total esperado como texto.

### “`ErrorActionPreference` captura todos los exit codes nativos”

El script conserva una comprobación explícita de `$LASTEXITCODE`.

### “`1.0` significa producto industrial”

Aquí significa primer prototipo funcional completo según criterios declarados.

### “El tag y el commit tienen el mismo hash”

El tag anotado es un objeto separado que apunta al merge.

### “Documentar una limitación la corrige”

La hace visible y aceptada; el cambio funcional requiere otro hito.

### “La tara segura ya forma parte de `v1.0`”

No. Es la mejora posterior de `v1.1`.

Comprobación:

- [ ] Puedo corregir cada frase aportando una evidencia del tag.

---

## 53. Checklist de cierre

- [x] Se reconstruyeron los cinco commits reales.
- [x] Se demostró la ausencia de cambios en firmware, tests y configuración.
- [x] Se explicó la diferencia entre hito técnico y release.
- [x] Se delimitó el significado de `v1.0-functional-prototype`.
- [x] Se evitó atribuirle madurez industrial o SemVer estricto.
- [x] Se estudió el README como interfaz operativa.
- [x] Se estudió la función de las notas de release.
- [x] Se analizó la traducción de `project-seed.md`.
- [x] Se anotó completamente el runner PowerShell.
- [x] Se explicó la detección de PlatformIO.
- [x] Se explicó StrictMode y la política de errores.
- [x] Se explicó el array y la iteración secuencial.
- [x] Se explicó el call operator y `$LASTEXITCODE`.
- [x] Se delimitó la política fail-fast.
- [x] Se documentó que 177 es un inventario esperado, no recontado.
- [x] Se estudió la precondición del directorio de trabajo.
- [x] Se reconstruyó la matriz de validación.
- [x] Se conservaron 177/177 pruebas.
- [x] Se registraron 194/203 bytes de SRAM y 11.356/11.664 de Flash.
- [x] Se explicaron los catorce criterios de aceptación.
- [x] Se reconstruyó la topología del merge.
- [x] Se distinguió el objeto tag del commit apuntado.
- [x] Se documentó el desfase editorial del README.
- [x] Se conservaron limitaciones y seguridad eléctrica.
- [x] Se dejó la tara segura fuera del alcance de `v1.0`.
- [x] Se incluyeron 66 fuentes/configuraciones/tooling anotados.

---

## 54. Referencias técnicas

- [PowerShell: `Set-StrictMode`](https://learn.microsoft.com/en-us/powershell/module/microsoft.powershell.core/set-strictmode)
- [PowerShell: variables de preferencia](https://learn.microsoft.com/en-us/powershell/module/microsoft.powershell.core/about/about_preference_variables)
- [PowerShell: variables automáticas](https://learn.microsoft.com/en-us/powershell/module/microsoft.powershell.core/about/about_automatic_variables)
- [PowerShell: operadores, incluido `&`](https://learn.microsoft.com/en-us/powershell/module/microsoft.powershell.core/about/about_operators)
- [PowerShell: sentencia `foreach`](https://learn.microsoft.com/en-us/powershell/module/microsoft.powershell.core/about/about_foreach)
- [PowerShell: `Get-Command`](https://learn.microsoft.com/en-us/powershell/module/microsoft.powershell.core/get-command)
- [PowerShell: `Test-Path`](https://learn.microsoft.com/en-us/powershell/module/microsoft.powershell.management/test-path)
- [PlatformIO: `pio test`](https://docs.platformio.org/en/latest/core/userguide/cmd_test.html)
- [Git: tags anotados](https://git-scm.com/book/en/v2/Git-Basics-Tagging)
- [Semantic Versioning 2.0.0](https://semver.org/)

Las fuentes históricas principales son el propio tag, su `README.md`,
`docs/v1.0-release-notes.md`, `docs/project-seed.md` y
`scripts/run-native-tests.ps1`.

---

## 55. Siguiente lección

La Lección 19 estudiará el primer problema de campo posterior a la baseline: una
pérdida de alimentación con carga puede provocar una tara automática incorrecta.

La secuencia histórica comienza con el roadmap posterior a `v1.0`:

```text
5028d3f — docs: add post-v1 continuation roadmap
```

y continuará con la estrategia de tara segura:

```text
4b8deee — docs: define safe startup tare behavior
```

hasta:

```text
v1.1-safe-startup-tare
```
