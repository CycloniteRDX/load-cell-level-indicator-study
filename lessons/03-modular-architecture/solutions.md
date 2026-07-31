# Soluciones — Lección 03

Estas respuestas son modelos razonados. Una formulación diferente también es
válida si respeta el código y distingue hechos históricos de propuestas.

---

## 1. Historia y propósito

### Solución 1.1

La lección comienza después de `v0.1-minimal-functional` y termina en
`v0.2-structured-bogde`.

### Solución 1.2

Ninguna función visible nueva. La intención de la etapa es una refactorización:
cambiar la estructura interna conservando medida, tara, botón, mensajes, niveles
e histéresis.

### Solución 1.3

El orden es:

```text
configuración
→ level_indicator
→ button
→ scale
→ app
```

Entre `button` y `scale` aparece el merge `0f2f5a6`.

### Solución 1.4

`d237143` fija documentalmente el punto de partida y las decisiones posteriores
a `v0.1`. `e2941cd` documenta el resultado y recibe el tag final. El historial de
un hito incluye contexto y validación, no solo bytes que cambian el binario.

### Solución 1.5

`structured` indica la separación explícita de responsabilidades. `bogde`
indica que la medición aún depende de la biblioteca externa de Bogde, aunque
esté encapsulada en `scale.cpp`.

### Solución 1.6

La longitud es solo un indicio. La justificación fuerte es que el archivo tenía
muchos motivos independientes para cambiar y mezclaba estado, hardware,
algoritmos y coordinación. Un archivo de 417 líneas con una única responsabilidad
cohesiva podría ser aceptable; uno mucho menor también podría estar mal dividido.

---

## 2. Responsabilidades, cohesión y acoplamiento

### Solución 2.1

- Responsabilidad: parte coherente del problema que un módulo debe resolver.
- Cohesión: relación entre los elementos internos; cuanto más describen el mismo
  propósito, mayor cohesión.
- Acoplamiento: conocimiento o dependencia entre módulos.

### Solución 2.2

1. Interpretar la pulsación como tara: `app`.
2. Filtrar rebotes: `button`.
3. Conocer `HX711::get_units()`: `scale`.
4. Recordar el nivel anterior: `level_indicator`.
5. Definir DOUT: `config`.
6. Decidir el mensaje de fallo: `app`.

### Solución 2.3

Una variable `extern` seguiría permitiendo que otros módulos leyesen o
modificasen directamente el estado. Habríamos cambiado la ubicación física, pero
no creado un contrato que proteja las invariantes de la máquina de estados.

### Solución 2.4

No necesariamente. `utils` mezclaría responsabilidades no relacionadas bajo un
nombre genérico. Podría tener baja cohesión y convertirse en un nuevo monolito.
La agrupación debe seguir el dominio, no limitarse a reducir `main.cpp`.

### Solución 2.5

La máquina de estados, la histéresis, el nombre del estado y el control de sus
LED forman una responsabilidad común: representar el nivel. Mantenerlos juntos
permite ver todas las transiciones y proteger `current_level`.

---

## 3. Cabeceras, declaraciones y definiciones

### Solución 3.1

```cpp
void app_update(void);
```

es una declaración.

La versión con cuerpo es una definición y también declara la función.

```cpp
static bool measurement_available = false;
```

es la definición de una variable y también introduce su declaración.

### Solución 3.2

Aprende que existe una función llamada `scale_read_weight`, que recibe un
puntero a `float` y devuelve `bool`. Puede comprobar número y tipos de argumentos
y el uso del retorno, aunque todavía no conozca el cuerpo.

### Solución 3.3

Permite comprobar que las firmas públicas definidas coinciden con su interfaz.
También hace explícita la relación entre implementación y cabecera. Si se cambia
una firma en un lado y no en el otro, el compilador puede detectarlo.

### Solución 3.4

Porque el contrato propio no expone ningún tipo ni método de Bogde. Evitar
`HX711.h` en la interfaz reduce dependencias transitivas y permite que los
consumidores conozcan solo funciones del dominio de la báscula.

### Solución 3.5

Una cabecera autocontenida declara directamente sus requisitos. Así puede
incluirse en cualquier orden. `button.h` usa `bool`, `uint8_t` y `uint32_t`, por
lo que incluye las cabeceras que los hacen visibles.

### Solución 3.6

La llamada puede compilar porque la declaración existe. El error aparece
normalmente al enlazar: no se encuentra la definición prometida, produciendo una
referencia indefinida.

### Solución 3.7

En `app.cpp` el compilador no conoce el nombre antes de usarlo. Se espera un
error de compilación del tipo «was not declared in this scope».

---

## 4. Preprocesado, unidades de traducción y enlazado

### Solución 4.1

De forma simplificada, el preprocesador localiza `button.h` y sustituye la
directiva por su contenido, respetando sus condiciones y guardas.

### Solución 4.2

Es el resultado de procesar un archivo fuente junto con el contenido incorporado
por sus inclusiones y otras operaciones del preprocesador. Se compila de forma
independiente.

### Solución 4.3

```text
main.cpp
app.cpp
button.cpp
scale.cpp
level_indicator.cpp
```

### Solución 4.4

El preprocesador expande directivas e inclusiones. El compilador traduce la
unidad resultante y genera un archivo objeto. El enlazador combina los objetos,
el core Arduino y las bibliotecas y resuelve referencias para producir el
firmware.

### Solución 4.5

PlatformIO ya compila `scale.cpp`. Incluir su texto en otra unidad puede definir
las mismas funciones más de una vez y romper la separación entre interfaz e
implementación.

### Solución 4.6

«Not declared» significa que el compilador no conoce el nombre o su declaración
al procesar esa unidad. «Undefined reference» significa que la llamada pudo
compilarse, pero el enlazador no encontró una definición compatible.

### Solución 4.7

La cabecera forma parte del texto preprocesado de cada consumidor. Si cambia,
puede cambiar el resultado de varias unidades y el sistema de build debe
recompilarlas antes de enlazar.

---

## 5. Guardas de inclusión y búsqueda de cabeceras

### Solución 5.1

`#ifndef SCALE_H` pregunta si la macro no existe. `#define SCALE_H` la define en
la primera inclusión. El contenido queda dentro de la condición. `#endif` la
cierra. En inclusiones posteriores de la misma unidad, se omite el cuerpo.

### Solución 5.2

No. Es una macro del preprocesador. No es una variable normal disponible durante
la ejecución ni ocupa por sí misma un objeto en SRAM.

### Solución 5.3

Después de incluir la primera, la macro ya estaría definida. El preprocesador
podría omitir erróneamente el contenido de la segunda cabecera.

### Solución 5.4

Los ángulos expresan una dependencia externa o del entorno. Las comillas
expresan una cabecera del proyecto y suelen priorizar la búsqueda local. El
detalle exacto depende de las rutas configuradas.

### Solución 5.5

No. `config.h` contiene definiciones de constantes con linkage interno y no
necesita funciones o variables externas definidas en `config.cpp`.

---

## 6. `static`, visibilidad y duración

### Solución 6.1

A nivel de archivo, el nombre `hx711` obtiene linkage interno. Solo la unidad
`scale.cpp` puede referirse directamente a él por ese nombre.

### Solución 6.2

Es un objeto con duración de almacenamiento estática: existe durante toda la
ejecución, no se crea de nuevo en cada llamada.

### Solución 6.3

No por su nombre: es `static` en `level_indicator.cpp`. `app` puede pedir una
actualización, reiniciar el indicador o consultar el nombre mediante las
funciones públicas.

### Solución 6.4

Es un detalle de coordinación que solo debe ejecutarse dentro de las políticas
de `app`. Mantenerlo privado reduce la superficie pública y evita dependencias
externas sobre un paso interno.

### Solución 6.5

La duración indica cuánto existe el objeto: toda la ejecución. El linkage indica
desde qué unidades puede usarse su nombre: solo la unidad actual cuando es
interno.

### Solución 6.6

Cada unidad que incluye la cabecera obtiene conceptualmente su propia entidad
con linkage interno. Para constantes simples, el optimizador puede sustituir el
valor inmediatamente y no reservar múltiples objetos reales en SRAM. No debe
deducirse el consumo final solo desde el modelo fuente; se comprueba el binario.

### Solución 6.7

No. El almacenamiento estático ordinario es volátil frente a la pérdida de
alimentación. EEPROM requiere lectura y escritura explícitas.

---

## 7. Configuración

### Solución 7.1

- Conexiones: DOUT y SCK.
- Entrada: pin de tara.
- Salidas: tres pines LED.
- Muestreo: muestras de tara y peso.
- Tiempo: debounce e impresión.
- Metrología: factor.
- Clasificación: dos umbrales e histéresis.

### Solución 7.2

- `U`: entero sin signo.
- `UL`: `unsigned long`.
- `F`: `float`.

### Solución 7.3

Es una constante compilada. Cambiarla exige nuevo binario y no se conserva como
un dato modificable en EEPROM.

### Solución 7.4

`app.cpp`, `scale.cpp` y `level_indicator.cpp`. `main.cpp` y `button.cpp` no la
incluyen en el árbol final.

### Solución 7.5

Ventaja: ubicación única y fácil de descubrir para valores compartidos.
Inconveniente: muchos módulos dependen de la misma cabecera y se recompilan al
cambiarla; si crece puede mezclar dominios no relacionados.

---

## 8. Módulo `level_indicator`

### Solución 8.1

```text
level_indicator_init
level_indicator_reset
level_indicator_update
level_indicator_get_state_name
```

### Solución 8.2

`level_state_t`, `current_level` y `set_level_leds()` son privados. Se definen en
el `.cpp`, no se declaran en la cabecera pública y los dos últimos nombres usan
`static` donde corresponde.

### Solución 8.3

Después de arranque o tara todavía no existe una medida válida. Cero en una
variable inicial no equivale a una lectura de cero gramos. El estado UNKNOWN
mantiene los LED apagados hasta recibir dato.

### Solución 8.4

Desde MEDIUM se comprueba si la masa es al menos
`1000 + 20 = 1020 g`. `1030 g` cumple, por lo que el estado pasa a HIGH. Después
se apagan los tres LED y se enciende únicamente el de nivel alto.

### Solución 8.5

Ventaja: la implementación puede ocultar su enumeración y ofrecer solo lo que la
consola necesita. Limitación: otro consumidor que quisiera tomar decisiones por
estado tendría que comparar texto o pedir una nueva API más adecuada.

### Solución 8.6

Es un mecanismo interno para reflejar el estado. Exponerlo permitiría que otros
módulos encendiesen LED sin actualizar `current_level`, rompiendo la coherencia.

---

## 9. `button_t` y punteros

### Solución 9.1

Agrupa el pin, la última lectura bruta, el estado estable, el instante del último
cambio y el periodo de debounce.

### Solución 9.2

`tare_button` es la instancia. `&` obtiene su dirección. La función recibe esa
dirección junto con el pin y el tiempo configurados y rellena los campos del
objeto original.

### Solución 9.3

`button_t *button` declara un parámetro puntero a `button_t`.
`button->stable_state` accede al campo `stable_state` del objeto apuntado.

### Solución 9.4

```cpp
(*button).pin
```

Los paréntesis son necesarios por la precedencia de operadores.

### Solución 9.5

Por valor se copiaría la estructura. El algoritmo modificaría la copia local y
el llamador no conservaría el nuevo estado entre iteraciones. Un puntero permite
trabajar sobre la instancia original.

### Solución 9.6

Detecta que no se ha proporcionado ningún objeto (`nullptr`). No prueba que
cualquier dirección no nula apunte a un `button_t` válido y vivo.

### Solución 9.7

Para iniciar el estado de software de acuerdo con el nivel físico real. Así no
se inventa una transición si el botón está pulsado durante la inicialización o
el pin no presenta el estado supuesto.

### Solución 9.8

Por ejemplo, en la aplicación:

```cpp
static button_t mode_button;

// Durante la inicialización:
button_init(&mode_button, 8U, 60UL);

// Durante la actualización:
if (button_was_pressed(&mode_button))
{
    // Acción de modo decidida por app.
}
```

Sería preferible colocar pin y tiempo en configuración si son valores estables
del producto.

### Solución 9.9

Una variable automática nueva se inicializaría en cada llamada y desaparecería
al retornar. El algoritmo necesita recordar cambios brutos y tiempo entre
iteraciones, por lo que la instancia debe sobrevivir a ellas.

---

## 10. Merge y topología Git

### Solución 10.1

Dos padres: `e1f23d0` y `e1dd6d2`.

### Solución 10.2

Conserva que una línea de trabajo fue integrada en otra y mantiene la topología,
autores, mensajes y relación de commits, aunque el contenido final coincida.

### Solución 10.3

No. Git determina qué árbol se construye. El microcontrolador no conoce si el
snapshot procede de un commit normal o de merge.

### Solución 10.4

La rama usa `responsabilities` en vez de `responsibilities`. Reescribir un commit
antiguo cambiaría identificadores y trazabilidad. Se documenta la errata y se
evita repetirla.

---

## 11. Módulo `scale`

### Solución 11.1

`src/scale.cpp`.

### Solución 11.2

Significa ocultar el objeto y las llamadas concretas de Bogde detrás de una API
propia. No significa eliminar la biblioteca: sigue siendo una dependencia de
compilación e implementación.

### Solución 11.3

```text
scale_init
scale_tare
scale_read_weight
scale_get_offset
scale_get_calibration_factor
```

### Solución 11.4

El `bool` indica si se produjo una medida nueva. Si devuelve `true`, escribe la
masa mediante el puntero. Esto separa estado de la operación y valor numérico.

### Solución 11.5

Desreferencia `weight_grams` y asigna al objeto `float` situado en la dirección
recibida.

### Solución 11.6

| Situación | Retorno | ¿Se escribe salida? |
| --- | --- | --- |
| Puntero nulo | `false` | No |
| HX711 no listo | `false` | No |
| HX711 listo | `true` | Sí |

### Solución 11.7

Cero gramos es una medida válida. Usarlo como centinela mezclaría «no hay dato»
con «la medida es cero».

### Solución 11.8

La aplicación solo conoce el contrato `scale_*`. Un driver nuevo puede
implementarlo internamente. Si se conservan firmas y semántica, los cambios se
concentran en `scale` y la aplicación no necesita adoptar la nueva API concreta.

### Solución 11.9

No de forma directa. Existe un único `static HX711 hx711` y las funciones no
reciben una instancia. Para dos sensores haría falta ampliar el módulo o usar un
contexto por báscula.

### Solución 11.10

`wait_ready_timeout(2000)` puede esperar durante inicialización. `scale_tare()`
obtiene veinte muestras de forma síncrona. La aplicación añade `delay(3000)`
antes de tara y un bucle infinito de error. La lectura normal evita esperar si
`is_ready()` es falso, aunque la lectura del dato listo sigue siendo síncrona.

---

## 12. Aplicación y flujo completo

### Solución 12.1

Adapta `setup()` y `loop()` de Arduino a `app_init()` y `app_update()`. No
implementa detalles del producto.

### Solución 12.2

De forma resumida:

```text
iniciar Serial
→ iniciar botón
→ iniciar indicador
→ imprimir cabecera
→ iniciar scale y tratar fallo
→ imprimir factor e instrucciones
→ esperar tres segundos
→ hacer tara
→ imprimir controles y niveles
```

### Solución 12.3

```text
procesar serie
→ detectar botón
→ intentar medida
→ imprimir periódicamente
```

### Solución 12.4

```text
loop
→ app_update
→ update_weight_measurement
→ scale_read_weight
→ HX711::is_ready / HX711::get_units
→ retorno por float*
→ level_indicator_update
→ set_level_leds
→ digitalWrite
```

Se atraviesan `main`, `app`, `scale`, Bogde y `level_indicator`, además de la API
Arduino para las salidas.

### Solución 12.5

Una masa válida puede ser cero o negativa por ruido. La bandera representa si
existe una adquisición válida bajo el offset actual; el valor representa el
resultado de esa adquisición. Son dimensiones distintas.

### Solución 12.6

`button` filtra la señal y devuelve un evento. `app` interpreta ese evento y
llama a `perform_tare()`.

### Solución 12.7

Podría adquirir y actualizar momentáneamente una medida basada en el offset
anterior antes de hacer tara. El orden histórico procesa la tara primero,
invalida el dato y después intenta una medida bajo el nuevo estado.

### Solución 12.8

Política de aplicación:

- Detener el producto si falla.
- Imprimir `ERROR`.
- Asociar `T` con tara.

Mecanismo especializado:

- Debounce en `button`.
- Histéresis en `level_indicator`.
- Lectura Bogde en `scale`.

---

## 13. Equivalencia y validación

### Solución 13.1

Compilar comprueba sintaxis, tipos, disponibilidad de símbolos y construcción,
pero un algoritmo incorrecto puede compilar perfectamente.

### Solución 13.2

Ejemplos:

- Pines.
- Velocidad serie.
- Factor.
- Número de muestras.
- Tres segundos antes de tara.
- Comandos `t` y `T`.
- Acción del botón.
- Periodo de impresión.
- Umbrales.
- Histéresis.
- LED de cada estado.
- Mensajes esenciales.

### Solución 13.3

Partir en LOW, subir lentamente y comprobar que no entra en MEDIUM hasta 520 g.
Continuar y comprobar HIGH a 1020 g. Después bajar: HIGH debe mantenerse hasta
980 g y MEDIUM hasta 480 g. Repetir con ambas versiones y registrar masa real,
lectura y LED.

### Solución 13.4

Ayuda a verificar que la extracción no reordenó comandos, botón, medida e
impresión. El orden puede cambiar qué evento se procesa primero en una iteración.

### Solución 13.5

No. No hay prueba formal ni tests automáticos en el hito. Hay intención,
comparación, compilación y validación manual. Son evidencias útiles, pero no una
demostración exhaustiva de todos los estados.

### Solución 13.6

No. Las fronteras y decisiones de optimización pueden cambiar el tamaño sin
cambiar el comportamiento observable. También un tamaño igual podría ocultar un
bug. El dato de memoria es una evidencia diferente.

### Solución 13.7

La respuesta depende del montaje. Un registro correcto debería indicar versión,
commit, alimentación, cableado, carga, pasos, salida esperada, salida observada
y cualquier desviación.

---

## 14. Diagnóstico

### Solución 14.1

Revisar primero que el archivo incluya `button.h`, que el nombre sea exacto y
que la cabecera no haya quedado omitida por una guarda incorrecta.

### Solución 14.2

Posibles causas:

- `app.cpp` no está entrando en el build.
- La definición se eliminó.
- La firma de la definición no coincide con la declaración/llamada.
- El archivo fue filtrado por configuración.

### Solución 14.3

Una función con linkage externo definida en una cabecera se inserta en varias
unidades, creando varias definiciones. Habría que mantener solo una definición
en `.cpp` o usar correctamente mecanismos como `inline` cuando corresponda.

### Solución 14.4

Podría estarse creando o reinicializando un `button_t` local en cada iteración.
El estado estable y los tiempos no sobrevivirían entre llamadas.

### Solución 14.5

Revisaría si se pasa un puntero válido, si `hx711.is_ready()` devuelve siempre
falso y si `scale_read_weight()` retorna `true`. En `app`, confirmaría que la
ruta exitosa copia el valor y marca `measurement_available`.

### Solución 14.6

Limpiar y reconstruir para descartar objetos obsoletos, revisar qué `.cpp`
incluyen realmente la cabecera, comprobar que no hay otra constante local con el
mismo propósito y examinar la salida del preprocesador o dependencias del build.

---

## 15. Crítica y evolución

### Solución 15.1

Entre otras:

- Factor fijo.
- Offset no persistente.
- Tara automática insegura si hay carga.
- Dependencia de Bogde.
- Dependencia directa de Arduino.
- `Serial` acoplado a app.
- Operaciones bloqueantes.
- Literales que consumen SRAM.
- Ausencia de tests automáticos.

### Solución 15.2

La masa y el factor están concentrados en `scale`; la política interactiva está
en `app`; el botón ya entrega eventos y el indicador controla señales. Se pueden
añadir almacenamiento y estado de calibración sin devolver todos los detalles a
`main.cpp`.

### Solución 15.3

`button` admite varias instancias porque su estado está en un `button_t` que se
pasa a las funciones. `scale` representa una única instancia mediante un objeto
`static` privado y su API no recibe contexto.

### Solución 15.4

Una opción sería devolver una estructura:

```cpp
typedef struct
{
    bool available;
    float grams;
} scale_result_t;
```

Ventaja: resultado agrupado y sin puntero de salida. Costes: copia/ABI y un tipo
público adicional, aunque una estructura pequeña puede optimizarse bien. Otra
opción C++ sería `std::optional<float>`, pero en AVR introduce una dependencia y
requiere valorar soporte y coste. La interfaz histórica es simple y compatible
con el estilo procedural elegido.

### Solución 15.5

A favor: reduciría otra dependencia directa de Arduino y facilitaría tests de
`app`. En contra: ampliaría el alcance de una etapa cuyo objetivo inmediato era
organizar el monolito y podría introducir demasiadas abstracciones simultáneas.
La historia eligió una evolución incremental; la consola se abstrae más tarde.

---

## 16. Autoevaluación final

Una respuesta completa debería incluir:

1. Separación de responsabilidades sin nueva función visible.
2. Una cabecera aporta texto/declaraciones; una unidad de traducción es el
   resultado preprocesado de un fuente y sus inclusiones.
3. El compilador valida la llamada con la declaración y el enlazador la conecta
   con la definición compilada.
4. Evita procesar repetidamente el cuerpo de una cabecera en la misma unidad.
5. Duración durante toda la ejecución y linkage interno del nombre.
6. Para modificar y conservar la instancia original sin copiarla.
7. Dirección de una instancia, declaración de un puntero y acceso a un campo a
   través del puntero.
8. `false` comunica ausencia; `true` más el `float` escrito comunica dato,
   incluido cero.
9. Solo conoce la interfaz propia `scale_*`; no la clase ni los métodos de
   Bogde.
10. Comparación de código y constantes, compilación, memoria, matriz de regresión
    física, mensajes, botón, tara, niveles e histéresis.

Si se puede explicar cada respuesta siguiendo el código, la lección ha cumplido
su propósito. Memorizar los nombres sin comprender las fronteras no es
suficiente.
