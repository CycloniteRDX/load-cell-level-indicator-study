# Lección 12 — HAL de almacenamiento y formato persistente explícito

## Referencia histórica

Esta lección estudia la evolución real comprendida entre:

```text
v0.10-native-scale-tests
```

y:

```text
v0.11-calibration-storage-hal
```

La referencia anterior exacta es:

```text
fdc26ce742dd694af09dc766077a66881b859dfb
```

La primera modificación de la etapa es:

```text
269c4d7b88e0c45187a4f0417cda9124a7df0d4d
```

La referencia final exacta es:

```text
6d2e3d3f8b0e16ee0b7686ecf5d871669cde87ef
```

El tag anotado `v0.11-calibration-storage-hal` tiene como objeto:

```text
e00b97da8ded1976eef960306b648d6ec50d019a
```

y apunta al commit final indicado arriba.

La etapa se construye en ocho commits:

| Orden | Commit | Papel en la etapa |
| ---: | --- | --- |
| 1 | `269c4d7` | Define la estrategia de separación |
| 2 | `4b5a000` | Añade la HAL y el backend EEPROM de Arduino |
| 3 | `cc493d5` | Crea el codec explícito del registro |
| 4 | `5a1737b` | Prueba codificación y validación |
| 5 | `6abe939` | Migra la política de almacenamiento a la HAL |
| 6 | `c339126` | Añade el fake y prueba `load`, `save` y `clear` |
| 7 | `e796dfc` | Registra la validación funcional y física |
| 8 | `6d2e3d3` | Registra el uso final de memoria |

El cambio no añade una característica visible para el usuario. La calibración
se carga, guarda y borra con la misma interfaz. El hito cambia la estructura
interna para que:

```text
formato de datos != política de persistencia != dispositivo físico
```

Esta separación permite probar en un PC la lógica real, conservar un formato
binario estable y sustituir en la siguiente etapa la librería EEPROM de Arduino
por acceso directo al hardware AVR.

## Archivos de la lección

- `README.md`: explicación histórica, binaria y arquitectónica.
- `annotated-source/`: firmware, configuración y seis suites de `v0.11`.
- `exercises.md`: 104 ejercicios graduados.
- `solutions.md`: 104 soluciones razonadas.

La fuente anotada contiene 51 archivos de código o configuración. Conserva las
directivas, declaraciones, sentencias y valores efectivos del tag. Los
comentarios educativos pertenecen únicamente al repositorio de estudio.

---

## 1. Objetivos de aprendizaje

Al terminar esta lección deberíamos poder explicar:

1. Por qué `calibration_storage.cpp` tenía demasiadas responsabilidades.
2. Qué diferencia hay entre un registro lógico y una EEPROM física.
3. Por qué una HAL de almacenamiento trabaja con bytes.
4. Qué responsabilidades pertenecen al codec del registro.
5. Qué responsabilidades pertenecen a la política `load/save/clear`.
6. Qué responsabilidades pertenecen al backend.
7. Por qué la API pública de la aplicación no cambia.
8. Para qué se usa `size_t` en direcciones, longitudes y capacidades.
9. Cómo se valida un rango sin desbordar `address + length`.
10. Por qué una longitud cero puede aceptar un puntero nulo.
11. Qué hace `EEPROM.update()` y por qué reduce desgaste.
12. Cómo se define un registro de 12 bytes independiente de un `struct`.
13. Qué significa little-endian.
14. Cómo se escriben y leen enteros de 16 y 32 bits byte a byte.
15. Por qué el factor se copia mediante `memcpy()`.
16. Qué exige el formato IEEE-754 binary32.
17. Qué comprueban `static_assert`, `FLT_RADIX` y `FLT_MANT_DIG`.
18. Cómo funciona CRC-16/CCITT en esta etapa.
19. Qué bytes cubre el CRC y cuáles no.
20. Por qué magic, versión, factor y checksum son controles distintos.
21. Cómo el codec conserva la salida si la decodificación falla.
22. Por qué el factor negativo continúa siendo válido.
23. Cómo `load()` publica el resultado de forma transaccional.
24. Por qué `save()` vuelve a leer lo escrito.
25. Por qué una igualdad exacta es razonable en esa verificación.
26. Por qué `clear()` solo invalida cuatro bytes.
27. Qué diferencia hay entre borrar persistencia y cambiar la SRAM.
28. Cómo el enlazador sustituye el backend Arduino por el fake.
29. Qué convierte el fake en stub, spy y simulador de averías.
30. Cómo se simula una escritura perdida o una lectura corrupta.
31. Qué demuestran los 40 tests nuevos.
32. Por qué el vector de `45.5F` evita un test circular.
33. Cómo se conservó compatibilidad con registros ya escritos.
34. Qué significan los valores finales de SRAM y flash.
35. Qué queda deliberadamente para `v0.12`.

---

## 2. El problema antes de `v0.11`

En `v0.10`, un único archivo poseía simultáneamente:

- validación del factor;
- estructura persistente;
- magic y versión;
- cálculo de CRC;
- comprobación de capacidad;
- llamadas a `EEPROM.get()` y `EEPROM.put()`;
- verificación de escritura;
- invalidación del registro.

La dependencia era directa:

```text
app.cpp
   |
   v
calibration_storage.cpp
   |
   v
EEPROM.h y Arduino EEPROM
   |
   v
EEPROM interna del ATmega328P
```

La implementación funcionaba, pero mezclaba tres preguntas:

1. ¿Qué bytes representan una calibración válida?
2. ¿En qué orden deben cargarse, guardarse o invalidarse?
3. ¿Cómo se leen y escriben bytes en esta plataforma?

Mientras las tres respuestas vivan juntas, probar una obliga a arrastrar las
otras. Un test nativo de CRC no debería necesitar emular toda la API EEPROM de
Arduino, y un futuro backend AVR no debería volver a implementar el CRC.

---

## 3. Tres capas, tres vocabularios

La arquitectura final es:

```text
aplicación
    |
    v
calibration_storage.cpp       política
    |                 |
    |                 +------> calibration_record.cpp
    |                              formato
    v
hal_storage.h                 contrato de bytes
    |
    +------> hal_storage_arduino.cpp
    |            backend de producción
    |
    +------> fake_hal_storage.cpp
                 backend de pruebas
```

| Capa | Conoce | No debe conocer |
| --- | --- | --- |
| Registro | magic, versión, factor, CRC | EEPROM, direcciones físicas |
| Política | `load`, `save`, `clear`, dirección 0 | registros AVR o Arduino |
| HAL/backend | bytes, capacidad y rangos | calibración, float o CRC |

La separación no consiste solo en repartir funciones. Consiste en controlar
qué conocimiento puede atravesar cada frontera.

---

## 4. La API pública permanece estable

La aplicación continúa utilizando:

```cpp
bool calibration_storage_load(float *calibration_factor);
bool calibration_storage_save(float calibration_factor);
bool calibration_storage_clear(void);
```

`app.cpp` no necesita saber que ahora existe un codec ni una HAL. Esta es una
propiedad valiosa de la refactorización: cambia la organización interna sin
obligar a migrar consumidores que ya dependían de un contrato adecuado.

También se mantienen:

```text
dirección inicial: 0
magic:             0x4C43414C
versión:           1
CRC:               CRC-16/CCITT
factor:            float de 32 bits
```

---

## 5. Contrato de la HAL de almacenamiento

La nueva cabecera `include/hal_storage.h` expone:

```c
size_t hal_storage_capacity(void);

bool hal_storage_read(
    size_t address,
    uint8_t *destination,
    size_t length
);

bool hal_storage_write(
    size_t address,
    const uint8_t *source,
    size_t length
);
```

Una HAL genérica no necesita `save_calibration()`: eso trasladaría conocimiento
de la aplicación hacia abajo. Recibe solo rangos de bytes, de modo que podrá
guardar otros formatos futuros.

La HAL no recibe un `struct`. Por eso no depende de padding, alineamiento, ABI,
endianness nativo ni representación interna del compilador.

La cabecera usa `extern "C"` cuando se incluye desde C++. Así un backend escrito
en C puede satisfacer símbolos llamados desde unidades C++ sin name mangling.

---

## 6. `size_t` y validación segura de rangos

`size_t` representa:

```text
capacidad
dirección
longitud
índice de transferencia
```

Todos son valores no negativos, pero el tipo sin signo todavía puede desbordar.
Una comprobación ingenua sería:

```cpp
return address + length <= capacity;
```

Si la suma supera el máximo de `size_t`, vuelve a empezar módulo $2^N$. El
código utiliza:

```cpp
if (address > capacity)
{
    return false;
}

if (length > (capacity - address))
{
    return false;
}
```

La resta solo se evalúa después de demostrar `address <= capacity`, por lo que
no hay underflow. También acepta correctamente el rango vacío situado al final:

```text
address == capacity
length  == 0
```

---

## 7. Punteros nulos y longitud cero

La HAL rechaza:

```text
puntero == nullptr y length > 0
```

pero permite:

```text
puntero == nullptr y length == 0
```

No existe desreferenciación cuando el bucle ejecuta cero iteraciones. La
validez depende conjuntamente del puntero y de la cantidad de bytes solicitada.

---

## 8. Backend EEPROM de Arduino

`src/hal_storage_arduino.cpp` traduce el contrato a:

| HAL | Arduino EEPROM |
| --- | --- |
| `capacity()` | `EEPROM.length()` |
| `read()` | bucle de `EEPROM.read()` |
| `write()` | bucle de `EEPROM.update()` |

`EEPROM.update()` solo programa una celda si el nuevo byte difiere del
existente. Reduce escrituras innecesarias, pero no implementa wear levelling:
el registro sigue usando las mismas direcciones.

`v0.11` todavía no es completamente bare-metal:

```text
calibration_storage.cpp  -> ya no depende de Arduino
hal_storage_arduino.cpp  -> todavía depende de EEPROM.h
```

La abstracción mueve la dependencia a un extremo reemplazable. Eliminarla es el
objetivo de `v0.12`.

---

## 9. El problema de persistir un `struct`

La versión anterior guardaba conceptualmente:

```cpp
typedef struct
{
    uint32_t magic;
    uint16_t version;
    float calibration_factor;
    uint16_t checksum;
} calibration_record_t;
```

Su representación puede depender de:

- tamaño y formato de `float`;
- endianness;
- reglas de alineamiento;
- ABI del objetivo;
- padding entre miembros o al final.

En AVR ocupaba los 12 bytes esperados, pero un PC podría organizar el mismo
`struct` de otra forma. Un test nativo no debe confundir el layout del host con
el formato histórico de la EEPROM.

---

## 10. Registro explícito de 12 bytes

El formato se define por offsets:

| Offset | Tamaño | Campo |
| ---: | ---: | --- |
| 0 | 4 | magic |
| 4 | 2 | versión |
| 6 | 4 | bits del factor |
| 10 | 2 | CRC |

```text
+0  magic[0]
+1  magic[1]
+2  magic[2]
+3  magic[3]
+4  version[0]
+5  version[1]
+6  factor[0]
+7  factor[1]
+8  factor[2]
+9  factor[3]
+10 crc[0]
+11 crc[1]
```

La constante `CALIBRATION_RECORD_SIZE` vale 12. El tamaño deja de ser el
resultado accidental de `sizeof(struct)` y pasa a formar parte del contrato.

---

## 11. Little-endian explícito

Little-endian coloca primero el byte menos significativo. Para:

```text
magic = 0x4C43414C
```

los bytes son:

```text
4C 41 43 4C
```

La versión 1 es `01 00`. El encoder extrae cada byte con máscara y
desplazamiento. El decoder reconstruye el entero con OR. Los casts previos al
desplazamiento aseguran una anchura suficiente para la operación.

---

## 12. Representación del `float`

El registro conserva bits IEEE-754 binary32. La compilación verifica:

```cpp
sizeof(float) == sizeof(uint32_t)
FLT_RADIX == 2
FLT_MANT_DIG == 24
FLT_MAX_EXP == 128
```

Una plataforma incompatible falla durante la compilación en vez de generar
silenciosamente un registro distinto.

La conversión usa:

```cpp
uint32_t bits = 0UL;
memcpy(&bits, &factor, sizeof(bits));
```

No desreferencia un `uint32_t *` apuntando a un `float`, lo que podría violar
strict aliasing. `memcpy()` copia la representación de bytes de forma definida.

---

## 13. CRC-16/CCITT

Se mantienen los parámetros históricos:

```text
polinomio:      0x1021
valor inicial:  0xFFFF
bytes cubiertos: 0..9
```

El checksum ocupa los bytes 10 y 11 y no se incluye en su propio cálculo. Un
CRC detecta muchas corrupciones accidentales, pero no proporciona cifrado ni
autenticidad frente a modificaciones intencionadas.

---

## 14. Cuatro validaciones independientes

| Control | Pregunta respondida |
| --- | --- |
| Magic | ¿Parece pertenecer a esta aplicación? |
| Versión | ¿Conocemos esta disposición? |
| CRC | ¿Los bytes permanecen coherentes? |
| Dominio | ¿El factor puede usarse matemáticamente? |

Ninguno sustituye a los demás. Puede existir un registro con magic y CRC
correctos pero versión desconocida, o con CRC recalculado sobre un NaN. El
decoder debe superar todos los controles.

---

## 15. Dominio válido del factor

Se aceptan valores finitos con signo cuya magnitud cumple:

$$
|factor| \ge 0{,}000001
$$

Se rechazan `+0.0F`, `-0.0F`, NaN, ambos infinitos y magnitudes inferiores. Los
límites exactos positivos y negativos se aceptan porque el código usa `<`.

El signo depende de la orientación de la célula y del cableado. Obligar a que
sea positivo rompería configuraciones válidas.

---

## 16. Codificación transaccional

`calibration_record_encode()` comprueba puntero, tamaño y factor antes de
escribir. Ante esos fallos, el buffer permanece intacto.

La secuencia es:

```text
factor -> bits -> magic -> versión -> factor -> CRC
```

El CRC se calcula cuando los primeros diez bytes ya contienen su valor final.
Si el buffer es mayor de 12 bytes, las posiciones posteriores no se modifican.

---

## 17. Decodificación transaccional

El decoder valida:

1. puntero de entrada;
2. puntero de salida;
3. tamaño mínimo;
4. magic;
5. versión;
6. CRC;
7. dominio del factor.

Reconstruye primero una variable temporal y publica al final:

```cpp
*calibration_factor = decoded_factor;
```

Éxito publica el resultado completo; fallo conserva el valor anterior del
llamador. Es una transacción local sobre el parámetro de salida, no una garantía
contra cortes de alimentación.

---

## 18. Capacidad y dirección

El registro empieza en dirección cero. Una capacidad de 11 bytes es
insuficiente; 12 es exactamente suficiente. La política usa la misma
comprobación por resta que el backend y no inicia E/S si el rango no cabe.

Aunque hoy la dirección sea cero, la fórmula general evita introducir un bug si
el registro se desplaza en el futuro.

---

## 19. Operación de carga

```text
validar salida
    |
comprobar capacidad
    |
leer 12 bytes mediante HAL
    |
decodificar y validar
    |
publicar factor
```

El buffer de 12 bytes y `decoded_factor` son temporales automáticos. La salida
se conserva ante capacidad insuficiente, fallo HAL, EEPROM borrada, magic o
versión incorrectos, CRC corrupto o factor inválido.

---

## 20. Operación de guardado

```text
comprobar capacidad
    |
codificar 12 bytes
    |
escribir mediante HAL
    |
volver a leer 12 bytes
    |
decodificar
    |
comparar factor verificado
```

La lectura posterior detecta una escritura perdida, datos alterados, CRC
inválido o un registro válido con otro factor.

El código compara exactamente `verified_factor` con el solicitado. No son dos
cálculos aproximados: el encoder copia los bits del mismo `float` y el decoder
debe reconstruirlos. NaN, infinitos y ceros se rechazaron previamente.

---

## 21. Borrado lógico

`clear()` invalida solo los cuatro bytes del magic y los verifica:

```text
antes:
4C 41 43 4C 01 00 00 00 36 42 90 F3

después:
00 00 00 00 01 00 00 00 36 42 90 F3
```

Los otros ocho bytes pueden seguir físicamente presentes, pero el registro ya
no es válido. Tocar cuatro bytes reduce trabajo y posibles ciclos de escritura.

---

## 22. Persistencia y SRAM son estados diferentes

| Estado | Medio | Efecto de `clear()` |
| --- | --- | --- |
| Factor activo | SRAM | permanece |
| Factor guardado | EEPROM | queda invalidado |

Tras reiniciar, la aplicación intenta cargar, rechaza el magic y usa el factor
predeterminado. Esa decisión pertenece al flujo de arranque, no a `clear()`.

---

## 23. Entorno nativo y enlazado

El ejecutable `native_calibration_storage` incluye:

```text
test_main.cpp
calibration_record.cpp real
calibration_storage.cpp real
fake_hal_storage.cpp
Unity
```

Excluye `hal_storage_arduino.cpp`, `EEPROM.h`, módulos AVR y la aplicación
completa. El fake define los mismos símbolos HAL; el enlazador satisface con
ellos las referencias de la política sin modificar el código de producción.

---

## 24. El fake como modelo de almacenamiento

El fake posee un array estático de 64 bytes y una capacidad lógica configurable.
`reset()` llena la memoria con `0xFF`, restaura capacidad, borra contadores y
desactiva fallos. `0xFF` modela el estado típico de EEPROM borrada.

El mismo doble actúa como:

- stub, porque devuelve datos y fallos programados;
- spy, porque registra llamadas, direcciones y longitudes;
- fake, porque modela memoria con operaciones funcionales;
- simulador de averías, porque pierde escrituras o sustituye lecturas.

Los objetos grandes del fake solo existen en el ejecutable del PC. No consumen
SRAM del Nano.

---

## 25. Averías reproducibles

El fake puede fallar una llamada concreta usando numeración desde uno. También
puede declarar una escritura correcta sin cambiar la memoria, o devolver bytes
alternativos en una lectura seleccionada.

Esto distingue:

```text
fallo de write()
éxito declarado pero escritura perdida
fallo de la lectura de verificación
lectura válida pero con otro factor
lectura con CRC corrupto
```

Todas son observaciones distintas para la política de guardado.

---

## 26. Vector conocido de `45.5F`

La suite fija el registro:

```text
4C 41 43 4C 01 00 00 00 36 42 90 F3
```

| Bytes | Significado |
| --- | --- |
| `4C 41 43 4C` | magic |
| `01 00` | versión 1 |
| `00 00 36 42` | bits little-endian de `45.5F` |
| `90 F3` | CRC little-endian |

Un simple `encode -> decode` podría pasar si ambos compartiesen el mismo error.
El vector conocido fija la representación externa y evita esa prueba circular.

---

## 27. Cobertura de los 40 tests

Los primeros 20 cubren dominio y codec:

- signo, límites, cero, NaN e infinito;
- punteros nulos y buffers cortos;
- bytes exactos y zona posterior intacta;
- round trip positivo y negativo;
- magic, versión, payload y CRC corruptos;
- factor inválido con CRC recalculado;
- preservación de salida.

Los otros 20 cubren la política:

- cargas correctas y fallidas;
- guardado positivo y negativo;
- dirección y longitud exactas;
- fallos de escritura y verificación;
- registro leído corrupto o diferente;
- borrado de solo cuatro bytes;
- carga rechazada después de borrar.

El total acumulado es:

| Suite | Tests |
| --- | ---: |
| Botón | 10 |
| Driver HX711 | 18 |
| Nivel | 14 |
| Indicadores de operación | 14 |
| `scale` | 32 |
| Registro y almacenamiento | 40 |
| **Total** | **128** |

---

## 28. Probar también lo que no ocurre

La suite comprueba ausencia de efectos:

- puntero nulo: cero lecturas;
- poca capacidad: cero E/S;
- factor inválido: cero E/S;
- fallo de escritura: no se verifica;
- decode fallido: salida centinela intacta;
- encode fallido: buffer intacto;
- clear: los ocho bytes restantes no cambian.

Así se detecta código que devuelve el booleano esperado pero realiza trabajo
peligroso o publica datos parciales.

---

## 29. Uso de memoria en producción

La compilación documentada de `v0.11` usa:

```text
SRAM:  748 bytes de 2048, aproximadamente 36,5 %
Flash: 12606 bytes de 30720, aproximadamente 41,0 %
```

Quedan 1300 bytes de SRAM para el resto de datos dinámicos y la pila, y 18114
bytes de flash. La cifra estática de SRAM no mide el máximo crecimiento de la
pila durante la ejecución.

---

## 30. Validación física y compatibilidad

La etapa confirmó sobre el Nano:

- arranque normal;
- lectura de una calibración escrita por la implementación anterior;
- factor sin cambios;
- nueva calibración guardada y persistente tras reinicio;
- borrado y rechazo del registro después de reiniciar;
- uso del factor predeterminado tras borrar;
- funcionamiento de HX711, tara, botones, LED y Serial.

La lectura de datos antiguos demuestra que los 12 bytes explícitos coinciden
con el layout que AVR había escrito mediante el `struct` anterior. Los tests
nativos aportan cobertura reproducible; la prueba física aporta evidencia de
EEPROM real, toolchain AVR e integración. Son complementarias.

---

## 31. Límites conscientes

`v0.11` no añade backend AVR directo, wear levelling, múltiples slots, doble
copia, recuperación atómica ante corte de alimentación, perfiles, cifrado ni
una nueva versión del formato.

Un corte durante los 12 bytes puede dejar un registro parcial. El CRC hará que
muchos estados parciales sean rechazados, pero no garantiza conservar el
registro anterior. Esa limitación está fuera del alcance del hito.

---

## 32. Errores frecuentes

- Exponer `EEPROM.get()` en la HAL vuelve a depender de objetos y layout.
- Calcular CRC sobre un `struct` reintroduce padding y endianness implícitos.
- Confiar solo en round trip permite errores simétricos.
- Publicar antes de validar CRC contamina la salida tras un fallo.
- Usar `address + length` sin analizar overflow puede aceptar rangos inválidos.
- Escribir doce ceros para borrar toca más celdas de las necesarias.
- Confundir `EEPROM.update()` con wear levelling exagera su garantía.
- Decir que ya no hay Arduino ignora el backend provisional activo.

---

## 33. Diagnóstico por fronteras

Si una calibración no carga:

1. comprobar capacidad mínima de 12 bytes;
2. observar lectura en dirección 0 y longitud 12;
3. verificar magic `4C 41 43 4C`;
4. verificar versión `01 00`;
5. recalcular CRC sobre los primeros diez bytes;
6. reconstruir y validar el `float`;
7. comprobar publicación tardía de la salida;
8. comprobar que la aplicación aplica el factor.

Si no guarda:

1. validar el factor;
2. comprobar capacidad;
3. observar escritura de 12 bytes;
4. observar lectura de verificación;
5. comparar el registro leído;
6. reiniciar y repetir una carga real.

---

## 34. Recorrido commit a commit

### `269c4d7` — Diseño

Define responsabilidades, formato, fake, tests, no objetivos y terminado.

### `4b5a000` — Frontera física

Publica la HAL y el backend Arduino sin migrar todavía la política.

### `cc493d5` — Frontera binaria

Añade el codec de 12 bytes, endianness, float y CRC explícitos.

### `5a1737b` — Evidencia del codec

Crea el entorno nativo y fija los primeros 20 tests y el vector conocido.

### `6abe939` — Migración

Retira `EEPROM.h` de `calibration_storage.cpp` y delega en codec y HAL.

### `c339126` — Evidencia de operaciones

Añade el fake y los otros 20 tests para `load`, `save` y `clear`.

### `e796dfc` — Validación integral

Registra 128 tests, build Nano, compatibilidad y pruebas físicas.

### `6d2e3d3` — Coste medido

Cierra el hito con 748 bytes de SRAM y 12606 bytes de flash.

---

## 35. Relación con la siguiente lección

La siguiente etapa comienza en:

```text
aab2260 — docs: define direct AVR EEPROM strategy
```

y termina en:

```text
v0.12-direct-avr-eeprom
```

Deberá sustituir:

```text
hal_storage_arduino.cpp -> hal_storage_avr.c
```

sin modificar el codec, la política ni la aplicación. Esa sustitución limpia
será la prueba arquitectónica de que la HAL quedó en la frontera correcta.

---

## 36. Resumen mental

```text
antes
calibration_storage = formato + política + Arduino EEPROM

después
calibration_record  = formato estable de 12 bytes
calibration_storage = política load/save/clear
hal_storage         = contrato de rangos de bytes
backend Arduino     = acceso físico provisional
fake                = almacenamiento controlable en el PC
```

Garantías principales:

```text
misma API pública
mismos 12 bytes históricos
endianness explícito
float comprobado
CRC preservado
salidas transaccionales
verificación tras escritura
40 tests nuevos
128 tests totales
compatibilidad física validada
```

La idea esencial no es usar “HAL” como etiqueta. Es permitir que el formato, la
política y el mecanismo físico puedan cambiar o probarse independientemente sin
duplicar conocimiento.
