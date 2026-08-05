# Soluciones — Lección 18

## 1. Historia, alcance y commits

### Solución 1.1

Parte de `v0.16-direct-avr-entrypoint`, comienza en `f9b998b` y termina en
`v1.0-functional-prototype`, cuyo commit es `58ccfea`.

### Solución 1.2

`f9b998b`: README; `ce2e2ed`: runner de regresión; `162e346`: notas de
release; `7828fed`: homogeneización en inglés; `58ccfea`: merge de release.

### Solución 1.3

Se añaden `README.md`, `docs/v1.0-release-notes.md` y
`scripts/run-native-tests.ps1`; se modifica `docs/project-seed.md`.

### Solución 1.4

`git diff --name-status v0.16-direct-avr-entrypoint..v1.0-functional-prototype`
no muestra `src/`, `include/`, `test/` ni `platformio.ini`. Un diff limitado a
esas rutas está vacío, por lo que sus bytes de entrada permanecen iguales.

### Solución 1.5

`scripts/run-native-tests.ps1`. Se ejecuta mediante PowerShell en el ordenador
host y orquesta PlatformIO; no se compila para el ATmega328P.

### Solución 1.6

`7828fed — docs: standardize project history in English`.

### Solución 1.7

La ruta es un documento Markdown. El diff sustituye principalmente texto
castellano por inglés: 308 líneas añadidas y 304 eliminadas. El tamaño textual
no implica ejecución, compilación ni cambio de firmware.

### Solución 1.8

Una tabla válida relaciona README con revisión operativa; runner con ejecución
de ocho suites y códigos de salida; notas con aceptación; traducción con diff
documental; merge con topología Git y tag final.

---

## 2. Release, prototipo y versión

### Solución 2.1

Es un estado identificable cuyos bytes, herramientas, procedimientos,
resultados esperados, límites y evidencias permiten recuperar y evaluar el
mismo prototipo sin depender del conocimiento tácito de su autor.

### Solución 2.2

Puede hacer utilizable y auditable lo ya construido: documentar hardware y
operación, automatizar la regresión, declarar límites, registrar memoria y
crear un identificador estable.

### Solución 2.3

`Functional prototype` limita la madurez al prototipo que cumple su recorrido
acordado. `v1.0` cierra la primera fase y congela la primera baseline completa.

### Solución 2.4

Faltan etapa de 24 V, PCB, caja, EMC, validación ambiental, recuperación
completa, watchdog y certificación. El propio descriptor “functional
prototype” y las limitaciones niegan la conclusión industrial.

### Solución 2.5

Tiene dos componentes numéricos y un descriptor de hito, no la forma normal
`X.Y.Z`; además no se había definido una API pública de paquete sobre la que
aplicar las reglas estrictas de compatibilidad.

### Solución 2.6

El número comunica una promesa explícita. Su significado se define mediante
criterios de aceptación y un estado inmutable recuperable, no como decoración.

### Solución 2.7

`v0.16` completa la migración técnica del entry point. `v1.0` integra ese
firmware con documentación, regresión completa, aceptación, límites y tag de
producto.

### Solución 2.8

Ejemplo: “Es el primer prototipo funcional reproducible sobre Nano. Cumple el
recorrido validado y pasa 177 tests. No es un producto industrial ni incluye
potencia de 24 V, PCB o certificación”.

---

## 3. README, notas y reproducibilidad

### Solución 3.1

Qué hace, qué hardware usa, cómo se conecta, cómo se controla, cómo se calibra,
cómo se compila, cómo se carga, cómo se prueba, cuánto ocupa y qué límites tiene
son respuestas válidas.

### Solución 3.2

`config.h` contiene valores para el compilador; el pinout los traduce a pines
de la placa, funciones, polaridad y conexión. Permite montar y revisar sin
inferir el significado eléctrico desde código.

### Solución 3.3

El README guía uso, montaje y navegación cotidiana. Las notas de release
justifican el hito: alcance congelado, evidencia, criterios de aceptación,
limitaciones y trabajo diferido.

### Solución 3.4

Un dibujo puede expresar intención desactualizada. Debe verificarse que rutas,
filtros y linker incorporan realmente los módulos y backends representados.

### Solución 3.5

El monitor serie debe cerrarse antes de cargar, porque monitor y uploader no
pueden poseer simultáneamente el mismo puerto COM.

### Solución 3.6

El README se escribió al preparar la rama, cuando `v1.0` era candidata y
`v0.16` el último hito técnico. Después se añadieron criterios, se integró la
rama y se creó el tag. El texto editorial no se actualizó, pero las notas y el
tag fijan el cierre final.

### Solución 3.7

Producción busca documentación técnica homogénea para el proyecto entregable.
Estudio tiene otro público y objetivo: explicar pedagógicamente en castellano.
Separar repositorios permite políticas de lenguaje distintas.

### Solución 3.8

Debe fijar tag, requisitos, placa, conexión, entorno de producción, comando de
build, cierre del monitor, comando de upload, reapertura del monitor, secuencia
funcional y resultados esperados.

---

## 4. PowerShell, modo estricto y errores

### Solución 4.1

En PowerShell sobre el PC. Orquesta compiladores y ejecutables host; no está en
las fuentes filtradas para AVR, por lo que no llega al ELF ni consume memoria
del microcontrolador.

### Solución 4.2

Convierten el archivo en script avanzado con una cabecera explícita. La lista de
parámetros está vacía, pero queda preparada para ampliar su contrato.

### Solución 4.3

Usos como variables no inicializadas o determinados accesos inválidos que de
otro modo podrían producir comportamiento permisivo o `$null`.

### Solución 4.4

Solo modifica reglas de evaluación del propio lenguaje. La presencia de un
programa externo y el resultado lógico de los tests son estados externos que
requieren búsqueda, ejecución y códigos de salida.

### Solución 4.5

Solicita que los errores no terminantes sujetos a la preferencia se conviertan
en terminantes y detengan el script, evitando continuar tras un fallo de cmdlet.

### Solución 4.6

`pio` es una aplicación nativa. Sus códigos no cero no equivalen necesariamente
a una excepción terminante en todas las versiones de PowerShell. Capturar
`$LASTEXITCODE` hace explícito el contrato.

### Solución 4.7

El `throw` es fallo de infraestructura anterior a los tests. El exit code 1 de
Unity/PlatformIO es fallo de ejecución de un entorno de regresión.

### Solución 4.8

Pseudocódigo: localizar herramienta; si no existe, lanzar error de
infraestructura; por cada suite, ejecutar; si exit code no es cero, informar
suite y propagarlo; si todas pasan, salir con cero.

---

## 5. Localización de PlatformIO

### Solución 5.1

Una aplicación llamada `pio` resoluble mediante `Get-Command`, normalmente a
través de `PATH`.

### Solución 5.2

Evita aceptar alias, función, cmdlet u otro tipo de comando llamado `pio`; el
runner necesita una aplicación ejecutable.

### Solución 5.3

Porque la ausencia en `PATH` es todavía una condición recuperable: se probará
la ubicación típica de la extensión. El fallo final sí se comunica con `throw`.

### Solución 5.4

`C:\Users\Marcos\.platformio\penv\Scripts\pio.exe`.

### Solución 5.5

`Join-Path` construye una ruta a partir de padre e hijo. `Test-Path` consulta si
la ruta resultante existe.

### Solución 5.6

Demuestra existencia en ese momento. No garantiza que sea el PlatformIO
esperado, que tenga permisos, que sus dependencias funcionen o que el proyecto
compile.

### Solución 5.7

La subruta `Scripts\pio.exe` es propia del layout típico de Windows. Un entorno
Unix suele usar otra subruta y nombre; si `pio` no está en `PATH`, el fallback
no lo encontrará.

### Solución 5.8

Añadir un parámetro opcional `$PlatformIOPath`. Si se proporciona, validarlo y
devolverlo; si no, ejecutar exactamente la búsqueda histórica. Así el caso sin
parámetro permanece igual.

---

## 6. Array, bucle e invocación

### Solución 6.1

`native_button`, `native_hx711`, `native_level_indicator`,
`native_operation_indicator`, `native_scale`, `native_calibration_storage`,
`native_console` y `native_time_delay`.

### Solución 6.2

Ventaja: conjunto y orden explícitos, revisables y deterministas. Coste: una
suite nueva puede quedar fuera si no se actualiza también el array.

### Solución 6.3

De `$testEnvironments.Count`, no de un literal ocho independiente.

### Solución 6.4

`[4/8] Running native_operation_indicator`.

### Solución 6.5

El call operator ejecuta el comando o ruta almacenado en una expresión, aquí la
ruta guardada en `$platformIO`.

### Solución 6.6

```powershell
& $platformIO test -e $environment
```

### Solución 6.7

Evita mezclar output y posibles recursos compartidos, y ofrece fallo localizado.
El coste es no aprovechar paralelismo: el tiempo total aproxima la suma de las
ocho ejecuciones.

### Solución 6.8

Inicio: completed 0. Iteración button: environment button, exit 0, completed 1.
Iteración HX711: environment HX711, exit 0, completed 2. En cada inicio la
etiqueta usa completed+1.

---

## 7. Exit codes y política fail-fast

### Solución 7.1

Inmediatamente después de que termine `& $platformIO test -e $environment`.

### Solución 7.2

Porque `$LASTEXITCODE` describe el último programa nativo. Otra aplicación
podría sobrescribirlo y perder el resultado que se pretendía evaluar.

### Solución 7.3

Solo después de comprobar que el exit code de la suite es cero.

### Solución 7.4

Las cuatro primeras suites habrán pasado. El runner informa fallo en
`native_scale` con código 2, sale con 2 y no ejecuta almacenamiento, consola ni
tiempo.

### Solución 7.5

Preserva información del proceso fallido y permite que un invocador distinga
códigos si PlatformIO los usa con significado. Reemplazar todo por 1 perdería
esa señal.

### Solución 7.6

Fail-fast reduce tiempo hasta el primer diagnóstico y simplifica estado, pero
oculta fallos posteriores en esa ronda. Acumular ejecuta todo y entrega una
visión completa, a costa de más tiempo y lógica para conservar resultados.

### Solución 7.7

Que se localizó PlatformIO y los ocho comandos terminaron con exit code cero.
No prueba que el runner haya contado 177 casos ni que el hardware físico funcione.

### Solución 7.8

Guardar objetos `{entorno, codigo}` para cada código no cero, continuar el
bucle, imprimir un resumen y salir al final con un código global no cero. Los
códigos individuales permanecerían en el resumen.

---

## 8. Inventario de tests y cobertura

### Solución 8.1

`10 + 18 + 14 + 14 + 32 + 40 + 43 + 6 = 177`.

### Solución 8.2

Acumulativamente. `v1.0` no añade casos Unity; añade una forma única de ejecutar
las suites creadas en hitos anteriores.

### Solución 8.3

La cadena “177 tests” es constante y no se deriva del output. Si los ocho
entornos restantes salen con cero, la ruta de éxito imprime esa cadena aunque
el número real haya descendido.

### Solución 8.4

Analizar una salida estructurada o reporte de PlatformIO/Unity y sumar los casos,
o añadir una verificación mantenida automáticamente que compare el recuento con
177 y falle ante diferencia.

### Solución 8.5

`native_console`, con 43.

### Solución 8.6

Los entornos nativos seleccionan fuentes concretas y enlazan fakes. Los backends
AVR pueden quedar excluidos porque dependen de registros, ISR y hardware que el
host no posee.

### Solución 8.7

Un caso es una función/assertion de comportamiento. Una suite agrupa casos en
una carpeta o ejecutable. Un entorno PlatformIO define plataforma, filtros,
flags y suite que se construirá y ejecutará.

### Solución 8.8

Ejemplo `native_app`: añadir fuentes/fakes/tests, declarar el entorno en
`platformio.ini`, incluirlo en el array del runner y actualizar inventario y
documentación de aceptación.

---

## 9. Matriz de validación

### Solución 9.1

Tests nativos, build AVR, uso de memoria, inspección ELF, validación física y
documentación reproducible.

### Solución 9.2

Que las fuentes activas del target, cabeceras AVR, toolchain y linker pueden
producir el artefacto para ATmega328P. Un test host puede excluir esas piezas.

### Solución 9.3

Que periféricos, cableado, bootloader, HX711, botones, EEPROM y señales reales
se integran en el prototipo. El ELF solo describe artefacto software.

### Solución 9.4

Compilar verifica sintaxis, tipos y enlace, no que el reloj físico, registros,
fusibles, interrupciones o conexión respondan. Timer1 necesita ejecución y
observación en el target.

### Solución 9.5

Firmware AVR directo → firmware de referencia Arduino → firmware AVR directo.

### Solución 9.6

La prueba física recorre ejemplos finitos y puede ser lenta o variable. Los
tests nativos ejercitan límites, errores, rollover y combinaciones deterministas
rápidamente y de forma repetible.

### Solución 9.7

Evidencia es el resultado observado; criterio es la condición que debe
cumplirse para aceptar; resultado esperado es el valor concreto con el que se
compara una observación.

### Solución 9.8

Ejemplo: consola → 43 tests de formato + build USART + prueba física de TX/RX →
no cubre toda perturbación eléctrica. EEPROM → 40 tests + build backend + ciclo
de alimentación → no cubre desgaste de toda la vida útil.

---

## 10. Build, memoria y equivalencia

### Solución 10.1

194 bytes de SRAM estática y 11.356 bytes de Flash.

### Solución 10.2

203 bytes de SRAM estática y 11.664 bytes de Flash.

### Solución 10.3

Directo menos referencia: `194 − 203 = −9` bytes de SRAM y
`11.356 − 11.664 = −308` bytes de Flash.

### Solución 10.4

Es una diferencia marginal entre dos configuraciones concretas que comparten
muchos módulos y backends. No mide todos los componentes posibles del Core de
forma aislada ni su tamaño universal.

### Solución 10.5

No están seleccionados por el sistema de compilación como fuentes AVR.
`platformio.ini`, `src/` e `include/` no cambian; Markdown y PowerShell quedan
fuera del ELF.

### Solución 10.6

Versiones de compilador, AVR-LibC, PlatformIO, flags, linker, LTO y bibliotecas
pueden alterar optimización y tamaño aun con el mismo código fuente.

### Solución 10.7

Que, al retirar comentarios educativos y formato, los 65 archivos heredados y
el runner conservan exactamente tokens/valores efectivos del tag. No demuestra
por sí sola compilación o comportamiento.

### Solución 10.8

Usar mismo commit, placa, toolchain, flags y backends; variar solo el entorno
que selecciona entry point/Core; limpiar y construir ambos; registrar SRAM,
Flash, ELF y comportamiento con el mismo procedimiento.

---

## 11. Rama, merge y tag

### Solución 11.1

Primer padre `65be292` y segundo padre `7828fed`.

### Solución 11.2

Conserva la frontera de la rama de release, su secuencia de cuatro commits y el
momento de aceptación en `main`. Un árbol final solo muestra contenido, no esa
historia de integración.

### Solución 11.3

Objeto tag: `d657304e3ad27e092c719997d3badca0603b56b1`. Commit apuntado:
`58ccfea8c208eca95d0023c450fba84a2333d325`.

### Solución 11.4

El objeto tag contiene metadatos y una referencia al commit. No tiene árbol ni
padres de desarrollo como un commit; al resolverlo se recupera el merge al que
apunta.

### Solución 11.5

Permite que otras máquinas y colaboradores recuperen el identificador exacto.
Un tag únicamente local no forma parte de la referencia compartida.

### Solución 11.6

Elimina la posibilidad de que build o validación dependan de cambios no
guardados en el commit/tag publicado.

### Solución 11.7

No. Solo demuestra ausencia de diferencias locales registradas. Corrección
requiere tests, builds y validación física; un repositorio limpio puede contener
software incorrecto.

### Solución 11.8

Por ejemplo: `git show --no-patch v1.0-functional-prototype`, `git rev-parse
v1.0-functional-prototype^{tag}`, `git rev-parse
v1.0-functional-prototype^{}`, `git show -s --format='%P' 58ccfea` y `git diff
--name-status v0.16-direct-avr-entrypoint..v1.0-functional-prototype`.

---

## 12. Limitaciones, seguridad y trabajo diferido

### Solución 12.1

Son válidas: operaciones bloqueantes, sin watchdog, diagnóstico HX711
incompleto, sin detector estable, constantes de compilación, un registro EEPROM,
solo Nano/HX711, sin LoRa, PCB, 24 V, caja, EMC o certificación.

### Solución 12.2

Hace visible la frontera de uso, evita promesas falsas y permite aceptar la
release conscientemente. El comportamiento permanece hasta que otro cambio lo
modifique.

### Solución 12.3

Los pines trabajan a baja tensión y corriente y no toleran 24 V ni las cargas
de una torre. Se necesitan transistores/MOSFET o drivers, regulación, protección
y diseño de retorno/aislamiento adecuados.

### Solución 12.4

Firmware validado significa que el software cumple comportamientos sobre el
prototipo. Seguridad eléctrica incluye tensiones, corrientes, transitorios,
aislamiento, protección, montaje, EMC y fallos del hardware completo.

### Solución 12.5

El mecanismo calcula correctamente un offset a partir de la carga presente. La
política lo ejecuta automáticamente al arrancar; si hay producto, lo considera
cero. El mecanismo funciona en un momento inadecuado.

### Solución 12.6

`v1.1-safe-startup-tare`.

### Solución 12.7

La lección debe reproducir el estado histórico. Añadir persistencia de offset o
un estado TARE_REQUIRED cambiaría el firmware y atribuiría a `v1.0` funciones
que llegaron después.

### Solución 12.8

Ejemplo: “Arranca `v1.0` con la plataforma descargada o solo con el recipiente
que deba formar parte del cero. El firmware realiza una tara automática después
de la espera inicial; una carga presente será absorbida por ese cero”.

---

## 13. Síntesis y modificación controlada

### Solución 13.1

`v1.0` congela el primer firmware bare-metal funcional con 177 tests y
validación física, documentando que sigue siendo un prototipo sin hardware
industrial ni recuperación completa.

### Solución 13.2

README → runner → notas de release → traducción → merge → tag anotado.

### Solución 13.3

El runner depende del directorio actual y no usa `$PSScriptRoot` ni
`--project-dir`. Debe ejecutarse desde la raíz del repositorio o ampliarse en un
hito posterior para fijar explícitamente el proyecto.

### Solución 13.4

Primero `scripts/run-native-tests.ps1`, único código nuevo; después
`platformio.ini`, que define los ocho entornos que el array invoca.

### Solución 13.5

Obtener un reporte estructurado de cada entorno, sumar casos ejecutados y hacer
fallar la regresión si el total no es 177 o si el desglose por suite no coincide
con el baseline.

### Solución 13.6

Declarar `[string]$ProjectDir` opcional; si está vacío, mantener el directorio
actual; si se proporciona, validarlo y pasar `--project-dir $ProjectDir` o
cambiar ubicación con restauración posterior. El caso sin argumento conserva
la semántica histórica.

### Solución 13.7

Debe incluir identificador, target, capacidades, rutas activas, comandos,
inventario de tests, cifras de memoria, validación física, limitaciones,
seguridad, trabajo diferido, criterios Git y definición exacta de terminado.

### Solución 13.8

Se rechaza si “principalmente” implica irrelevancia técnica: además de tres
documentos hay tooling ejecutable, automatización de regresión, criterios de
aceptación, topología de integración y tag. Se acepta solo como descripción del
volumen del diff, dejando claro que el valor es release engineering sobre un
firmware funcional idéntico.
