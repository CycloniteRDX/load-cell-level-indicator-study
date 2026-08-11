# Lección 00 — Visión global del proyecto

## Objetivos de la lección

Al terminar esta lección deberíamos ser capaces de:

- Explicar qué problema pretende resolver el proyecto `load-cell-level-indicator`.
- Identificar la magnitud física que mide realmente una célula de carga.
- Entender que la célula de carga no entrega directamente una medida expresada en gramos.
- Describir, de forma general, cómo se transforma una fuerza mecánica en un valor digital.
- Reconocer la función principal de la célula de carga, el HX711, el Arduino Nano, el pulsador de tara y los indicadores LED.
- Diferenciar una lectura bruta del ADC, una lectura después de aplicar la tara y una medida calibrada expresada en gramos.
- Entender por qué necesitamos tara, calibración, filtrado e histéresis.
- Identificar las responsabilidades principales del firmware.
- Comprender cómo fue evolucionando el proyecto desde un programa mínimo hasta una aplicación modular y posteriormente bare-metal.
- Diferenciar el repositorio de producción del repositorio de estudio.
- Entender qué son, de forma general, un commit, una rama y un tag, y cómo los utilizaremos para estudiar la evolución del programa.

Esta primera lección no pretende explicar todavía cada línea del código. Su objetivo es construir un mapa mental del sistema completo. En las siguientes lecciones iremos ampliando cada bloque hasta llegar al funcionamiento interno del microcontrolador ATmega328P.

## Cómo utilizar esta lección

Esta lección está escrita para poder empezar sin conocimientos previos de células de carga, Arduino, C, C++ o sistemas embebidos. Aun así, no intenta enseñar todos esos temas completos de una sola vez. Su función es proporcionar una primera explicación suficiente para reconocer cada pieza y saber dónde se estudiará con mayor profundidad.

La profundidad se organiza en tres niveles:

1. **Intuición:** qué problema resuelve cada elemento.
2. **Modelo técnico:** qué recibe, qué transforma y qué entrega.
3. **Implementación:** qué código, interfaz o periférico realiza la operación.

Por ejemplo:

```text
Intuición:
el HX711 permite que el microcontrolador "escuche" la señal de la célula.

Modelo técnico:
amplifica una tensión diferencial pequeña y la convierte en un código digital.

Implementación:
el ATmega328P comprueba DOUT, genera pulsos en SCK y reconstruye 24 bits.
```

En la Lección 00 llegaremos principalmente hasta los dos primeros niveles. Cuando una idea de implementación sea importante para comprender el mapa general, la introduciremos sin exigir todavía que se pueda programar desde cero.

Cada apartado termina con una lista de comprobación. Si una pregunta no puede responderse todavía, no significa que haya que memorizar el texto. Conviene volver al ejemplo correspondiente, explicarlo con palabras propias y continuar cuando la relación entre las piezas resulte clara.

### Mapa de la lección

| Apartado | Pregunta principal |
| --- | --- |
| 1. Problema | ¿Qué mide realmente el sistema y para qué lo hace? |
| 2. Hardware | ¿Qué función cumple cada componente físico? |
| 3. Medida | ¿Cómo llega una carga a convertirse en un estado de nivel? |
| 4. Firmware | ¿Cómo se distribuyen las decisiones dentro del programa? |
| 5. Evolución | ¿Por qué el proyecto pasó de Arduino y Bogde a AVR directo? |
| 6. Repositorios | ¿Por qué separamos el producto del material didáctico? |
| 7. Método | ¿Cómo estudiaremos un commit o un tag sin perdernos? |
| 8. Conceptos | ¿Qué conocimientos aparecerán y en qué orden? |
| 9. Roadmap | ¿Qué lección viene después y cuál es el recorrido completo? |
| 10. Comprobación | ¿Qué deberíamos ser capaces de explicar al terminar? |

## 1. Qué problema resuelve el sistema

El objetivo del proyecto es estimar la cantidad de material que contiene un recipiente y comunicar su estado mediante varios indicadores LED.

La cantidad no se determina observando directamente la altura alcanzada por el contenido. En su lugar, el recipiente se apoya sobre una célula de carga y el sistema mide la fuerza que ejerce debido a la gravedad.

Por tanto, se trata de una **medición indirecta del nivel**:

1. El contenido aumenta la masa total colocada sobre la célula.
2. Esa masa produce una fuerza debido a la gravedad.
3. La fuerza deforma ligeramente la célula de carga.
4. La deformación modifica una señal eléctrica.
5. La electrónica convierte esa señal en un número.
6. El firmware transforma ese número en una estimación de masa.
7. La masa obtenida se compara con unos umbrales.
8. Los LED indican el estado correspondiente.

### 1.1 Masa, peso y nivel

En el lenguaje cotidiano solemos decir que una báscula “mide el peso en gramos”. Físicamente, esta expresión no es completamente exacta.

La **masa** representa la cantidad de materia de un cuerpo y normalmente se expresa en kilogramos o gramos.

El **peso** es una fuerza causada por la gravedad:

$$F = m \cdot g$$

donde:

- $F$ es la fuerza o peso, expresada en newtons.
- $m$ es la masa, expresada en kilogramos.
- $g$ es la aceleración de la gravedad, aproximadamente $9{,}81\ \text{m/s}^2$ en la superficie terrestre.

La célula de carga responde realmente a una **fuerza**. Sin embargo, como la gravedad permanece prácticamente constante durante el uso normal del dispositivo, podemos calibrar el sistema para presentar el resultado como una masa equivalente expresada en gramos.

En el código utilizaremos nombres como `weight` o hablaremos de “peso” porque es habitual en aplicaciones de básculas. Aun así, conviene recordar la diferencia física entre peso y masa.

El sistema tampoco mide directamente la altura geométrica del líquido dentro del recipiente. Para relacionar masa y nivel necesitamos que se cumplan ciertas condiciones, por ejemplo:

- Que se utilice siempre el mismo recipiente.
- Que el recipiente permanezca correctamente colocado sobre la célula.
- Que conozcamos o mantengamos aproximadamente constante la densidad del contenido.
- Que los umbrales se hayan elegido para ese recipiente y esa aplicación.

Si cambiásemos de líquido por otro con una densidad diferente, una misma masa podría corresponder a un volumen y una altura distintos.

Por eso, una descripción más precisa del proyecto sería:

> Un sistema que mide la masa contenida en un recipiente mediante una célula de carga y la clasifica en varios estados asociados a su nivel.

### 1.2 La célula de carga no entrega gramos

Una célula de carga no envía al Arduino un número como `1500 g`.

En su interior contiene elementos resistivos llamados **galgas extensométricas**. Estas galgas cambian ligeramente de resistencia cuando la estructura metálica de la célula se deforma.

Normalmente las galgas están conectadas formando un puente de Wheatstone. Cuando se alimenta el puente y no se aplica carga, su salida debería estar cerca del equilibrio. Al aplicar una fuerza, el puente se desequilibra y aparece una pequeña tensión diferencial.

Esta señal tiene varias características importantes:

- Es analógica.
- Es diferencial: importa la diferencia de tensión entre dos conductores.
- Es extremadamente pequeña, normalmente del orden de milivoltios.
- Puede contener ruido eléctrico.
- También incluye errores producidos por el montaje, la temperatura y las tolerancias de fabricación.

El Arduino Nano no puede interpretar esta señal directamente con la precisión necesaria. Necesitamos una etapa intermedia capaz de amplificarla y convertirla en información digital.

En las primeras versiones del proyecto esa función la realiza el **HX711**.

### 1.3 Función general del HX711

El HX711 es un circuito integrado diseñado principalmente para aplicaciones de pesaje. Contiene dos bloques especialmente importantes para nuestro proyecto:

- Un amplificador de ganancia programable, que amplifica la pequeña señal diferencial procedente de la célula de carga.
- Un convertidor analógico-digital, o ADC, que transforma la señal amplificada en un número digital.

El resultado entregado por el HX711 no está expresado en gramos. Es un número de conversión que habitualmente llamaremos:

- Lectura bruta.
- Valor bruto.
- Cuentas del ADC.
- `raw value` o `raw reading` en inglés.

Estas cuentas dependen de numerosos factores: la célula utilizada, la tensión de excitación, la ganancia, el montaje mecánico, la carga aplicada y el offset del sistema.

### 1.4 De las cuentas del ADC a los gramos

Para obtener una medida útil, el firmware debe realizar varias transformaciones.

Primero se determina la lectura correspondiente a la estructura sin la carga que queremos medir. Esa lectura se guarda como **offset de tara**.

Después se resta dicho offset a las lecturas posteriores:

$$\text{lectura neta} = \text{lectura bruta} - \text{offset de tara}$$

La lectura neta todavía se expresa en cuentas del ADC. Para convertirla a gramos necesitamos conocer la relación entre el cambio de cuentas y una masa conocida. Esa relación se obtiene mediante el proceso de **calibración**.

De forma simplificada, la conversión utilizada en el proyecto puede representarse como:

$$\text{masa en gramos} = \frac{\text{lectura neta}}{\text{factor de calibración}}$$

La tara y la calibración cumplen funciones diferentes:

- La **tara** establece qué lectura consideraremos como cero.
- La **calibración** establece cuántas cuentas del ADC corresponden a una determinada cantidad de gramos.

Si colocamos un recipiente vacío y realizamos la tara, su masa pasa a formar parte del cero. Las medidas posteriores representan principalmente el contenido añadido al recipiente.

### 1.5 Decisión y señalización

Cuando el firmware ha calculado una masa, la compara con unos umbrales configurados.

Según el intervalo en el que se encuentre la medida, el sistema selecciona un estado y activa los LED correspondientes. Por ejemplo, puede indicar que el contenido está muy bajo, bajo, en un nivel intermedio o alto.

No basta con realizar comparaciones simples. Las medidas reales presentan pequeñas fluctuaciones. Si el valor se encuentra muy cerca de un umbral, podría cruzarlo repetidamente y provocar que dos LED se alternasen rápidamente.

Para evitarlo se utiliza **histéresis**. La histéresis hace que el umbral necesario para entrar en un estado no sea exactamente el mismo que el utilizado para salir de él.

Más adelante estudiaremos su implementación exacta y veremos por qué normalmente necesita recordar el estado anterior.

### 1.6 Responsabilidad general del firmware

Aunque desde fuera el sistema parece limitarse a “leer una báscula y encender un LED”, el firmware debe coordinar numerosas tareas:

- Inicializar el hardware.
- Comunicarse con el HX711.
- Comprobar cuándo existe una nueva conversión disponible.
- Obtener lecturas brutas.
- Aplicar la tara.
- Aplicar el factor de calibración.
- Reducir el efecto del ruido.
- Detectar la pulsación del botón sin confundir los rebotes mecánicos con varias pulsaciones.
- Comparar la medida con los umbrales.
- Aplicar histéresis.
- Controlar los LED.
- Gestionar procedimientos de calibración.
- Guardar determinados datos en memoria no volátil.
- Recuperar esos datos después de apagar el dispositivo.
- Detectar configuraciones inválidas.
- Arrancar en un estado seguro.
- Continuar funcionando sin bloquear innecesariamente el programa.

Precisamente por eso este proyecto es una buena plataforma de aprendizaje. Parte de una idea fácil de visualizar, pero permite estudiar progresivamente electrónica, programación estructurada, arquitectura de firmware, pruebas, memoria, periféricos del microcontrolador y programación bare-metal.

### 1.7 Entrada, salida y objetivo del sistema

Una forma muy útil de comprender cualquier sistema consiste en separar:

- Lo que recibe.
- Lo que debe conseguir.
- Lo que entrega.

En este proyecto:

| Categoría | Elementos principales |
| --- | --- |
| Entradas físicas | Fuerza sobre la célula y pulsaciones del usuario |
| Entradas digitales | Bits del HX711 y caracteres de la consola |
| Parámetros | Tara, factor de calibración, umbrales e histéresis |
| Procesamiento | Medición, conversión, clasificación y coordinación |
| Salidas físicas | Tres LED |
| Salidas de diagnóstico | Mensajes por la consola serie |
| Datos persistentes | Calibración y tara guardadas en EEPROM |

El objetivo no es mostrar continuamente un número con precisión metrológica certificada. El alcance actual consiste en obtener una medida suficientemente estable para clasificar el contenido y representar el estado de forma comprensible.

Esta distinción es importante. Dos productos que utilicen la misma célula y el mismo HX711 pueden tener requisitos muy diferentes:

```text
báscula comercial:
prioriza exactitud, repetibilidad, normativa y visualización numérica

indicador de nivel:
prioriza distinguir intervalos y avisar de estados importantes
```

### 1.8 Condiciones y límites del modelo

El firmware calcula una masa a partir de una relación aproximadamente lineal:

```text
cambio de cuentas del ADC
↔
cambio de masa aplicada
```

Esa aproximación funciona dentro de unas condiciones:

- La célula trabaja dentro de su rango.
- El montaje transmite la fuerza de manera repetible.
- La señal no está saturada.
- La calibración corresponde a ese montaje.
- La temperatura y la alimentación no cambian de forma extrema.
- El recipiente no apoya accidentalmente en otra estructura.
- La densidad del contenido es adecuada si interpretamos la masa como nivel o volumen.

El programa no puede deducir por sí solo que el recipiente está rozando, que un tornillo está suelto o que la célula ha sufrido una sobrecarga. Algunas anomalías pueden detectarse mediante límites y diagnósticos, pero otras requieren inspección física.

### 1.9 Errores conceptuales frecuentes

| Idea incorrecta | Modelo correcto |
| --- | --- |
| La célula envía gramos | La célula produce una tensión diferencial relacionada con la fuerza |
| El HX711 es solo un amplificador | Integra amplificación y conversión analógico-digital |
| Tarar y calibrar son lo mismo | La tara fija el cero; la calibración fija la escala |
| El sistema mide directamente la altura | Mide fuerza, calcula masa y la asocia a estados de nivel |
| Más bits siempre significan más precisión real | El ruido y el sistema físico limitan la resolución efectiva |
| El firmware puede arreglar cualquier problema mecánico | Solo puede interpretar correctamente una señal físicamente válida |
| Un umbral basta para una salida estable | Cerca del límite suele ser necesaria histéresis |

### 1.10 Comprobación del apartado

Antes de continuar deberíamos poder explicar:

1. Qué diferencia existe entre masa, peso y nivel.
2. Por qué la medida del nivel es indirecta.
3. Qué entrega físicamente una célula de carga.
4. Qué transforma el HX711.
5. Para qué sirven la tara y la calibración.
6. Por qué una medida correcta todavía necesita umbrales e histéresis.
7. Qué condiciones del montaje no puede resolver el firmware por sí solo.

## 2. Componentes físicos

El proyecto no está formado solamente por un Arduino y unas líneas de código. Para obtener una medida útil deben colaborar correctamente tres partes:

- El sistema mecánico transmite la fuerza hasta la célula de carga.
- El sistema electrónico transforma una tensión muy pequeña en información digital.
- El firmware interpreta esa información y decide qué debe mostrar.

Un error en cualquiera de estas partes puede producir una medida incorrecta. Por ejemplo, un programa perfecto no puede compensar completamente una célula mal montada, una conexión eléctrica defectuosa o una alimentación con demasiado ruido.

Los componentes principales del prototipo actual son:

- La estructura mecánica y el recipiente.
- La célula de carga.
- El módulo HX711.
- La placa Arduino Nano y su microcontrolador ATmega328P.
- Un pulsador de tara.
- Un pulsador de calibración.
- Tres LED indicadores.
- Las resistencias limitadoras de corriente de los LED.
- El cableado, la alimentación y la conexión USB.

### 2.1 Estructura mecánica y recipiente

La cadena de medida comienza antes de la electrónica. Para que la célula responda correctamente, la fuerza ejercida por el recipiente debe transmitirse a través de una estructura mecánica adecuada.

De manera simplificada, el montaje contiene:

$$\text{contenido} \longrightarrow \text{recipiente} \longrightarrow \text{plataforma de carga} \longrightarrow \text{célula de carga} \longrightarrow \text{base fija}$$

La célula debe montarse de acuerdo con su diseño. En una célula de flexión típica, una zona se fija a una base rígida y la carga se aplica en otra zona. Esto permite que el cuerpo metálico se deforme de una manera controlada.

La deformación es extremadamente pequeña y normalmente no puede apreciarse a simple vista. Sin embargo, es suficiente para modificar la resistencia de las galgas extensométricas.

El montaje mecánico influye directamente en la medida. Pueden aparecer errores si:

- La fuerza no se aplica en la dirección prevista.
- Una parte móvil de la plataforma roza con la base.
- Los tornillos se aprietan o colocan incorrectamente.
- El cable transmite fuerzas a la célula.
- La carga se aplica fuera de la zona prevista.
- La base se flexiona.
- Aparecen fuerzas laterales, vibraciones o golpes.
- Se supera la carga nominal de la célula.

Esto explica por qué cambiar el montaje mecánico puede obligarnos a repetir no solo la tara, sino también la calibración. Aunque la célula y el HX711 sigan siendo los mismos, puede cambiar la relación entre la fuerza aplicada y la deformación que llega realmente a la célula.

### 2.2 Célula de carga

La célula de carga es el transductor principal del sistema.

Un transductor es un dispositivo que transforma una magnitud física en otra. En este caso, la célula transforma una fuerza mecánica en una señal eléctrica:

$$\text{fuerza} \longrightarrow \text{deformación} \longrightarrow \text{cambio de resistencia} \longrightarrow \text{tensión diferencial}$$

En su interior se encuentran varias galgas extensométricas unidas mecánicamente al cuerpo metálico. Cuando el cuerpo se deforma:

- Algunas galgas se estiran.
- Otras se comprimen.
- Sus resistencias cambian ligeramente.
- El puente de Wheatstone se desequilibra.
- Aparece una diferencia de tensión en su salida.

La célula es fundamentalmente un dispositivo pasivo: necesita recibir una tensión de excitación para que el puente produzca una señal medible.

En una célula típica de cuatro conductores aparecen estas conexiones:

| Conexión | Significado general |
| :--- | :--- |
| **E+** | Excitación positiva del puente |
| **E−** | Excitación negativa del puente |
| **A+** | Salida diferencial positiva |
| **A−** | Salida diferencial negativa |

La letra **E** procede de *excitation*, porque esos conductores alimentan el puente. Las conexiones **A+** y **A−** llevan la señal diferencial al canal A del HX711.

Los colores de los cables no son universales. Un fabricante puede utilizar rojo para **E+**, pero otro puede utilizar una combinación distinta. Por eso deben comprobarse siempre la documentación de la célula, su etiqueta o sus resistencias internas antes de conectarla.

La sensibilidad de una célula suele expresarse en milivoltios por voltio ($\text{mV/V}$).

Por ejemplo, una célula hipotética con una sensibilidad de $2\ \text{mV/V}$, excitada con $5\ \text{V}$, produciría aproximadamente esta señal a su carga nominal:

$$2\ \text{mV/V} \cdot 5\ \text{V} = 10\ \text{mV}$$

Este ejemplo muestra por qué la señal no se conecta directamente al ADC convencional del ATmega328P: incluso a plena carga puede ser de solo unos pocos milivoltios, y los cambios correspondientes a unos pocos gramos son mucho menores.

La célula no conoce:

- Qué masa tiene el recipiente.
- Qué lectura queremos considerar como cero.
- Cuántos gramos hemos colocado.
- Qué umbrales utiliza la aplicación.
- Qué LED debe encenderse.

Su única responsabilidad es transformar la fuerza que recibe en una pequeña señal eléctrica.

### 2.3 Módulo HX711

El HX711 ocupa la posición intermedia entre la célula de carga y el microcontrolador.

Conviene distinguir entre:

- El **HX711**, que es el circuito integrado.
- El **módulo HX711**, que es la pequeña placa que contiene el circuito integrado y otros componentes necesarios para utilizarlo.

El módulo suele incluir:

- El propio HX711.
- Condensadores de desacoplo y filtrado.
- Resistencias y componentes de configuración.
- Conexiones para la célula de carga.
- Conexiones de alimentación.
- Los terminales digitales `DOUT` y `SCK`.

El HX711 incorpora dos funciones esenciales:

1. Un amplificador de ganancia programable.
2. Un ADC sigma-delta con una salida digital de 24 bits.

El amplificador aumenta la amplitud de la señal diferencial procedente de la célula antes de la conversión. El ADC convierte después esa señal en un código numérico.

Que el ADC produzca un código de 24 bits no significa que obtengamos automáticamente 24 bits útiles de precisión. El ruido eléctrico, la célula, la alimentación, el montaje y el propio convertidor reducen la resolución efectiva del sistema.

#### Conexiones entre la célula y el HX711

En el montaje habitual:

$$\text{célula E+} \longrightarrow \text{HX711 E+}$$
$$\text{célula E−} \longrightarrow \text{HX711 E−}$$
$$\text{célula A+} \longrightarrow \text{HX711 A+}$$
$$\text{célula A−} \longrightarrow \text{HX711 A−}$$

El módulo proporciona la excitación al puente y recibe su tensión diferencial.

Si intercambiamos **A+** y **A−**, normalmente se invierte el signo de la lectura: al añadir carga, las cuentas podrían disminuir en lugar de aumentar. Esto no significa necesariamente que la célula esté averiada, pero la polaridad debe ser coherente con la configuración y la calibración del sistema.

#### Conexiones entre el HX711 y el Nano

El HX711 se comunica con el ATmega328P mediante dos señales digitales:

| Señal | Dirección respecto al Nano | Función |
| :--- | :--- | :--- |
| **DOUT** | Entrada | Indica disponibilidad y entrega los bits de la conversión |
| **SCK** | Salida | El Nano genera los pulsos de reloj |

La dirección depende del dispositivo desde el que se observe:

- `DOUT` es una salida del HX711, pero una entrada del Nano.
- `SCK` es una salida del Nano, pero una entrada del HX711.

Cuando una nueva conversión está preparada, `DOUT` pasa al estado correspondiente de “dato disponible”. El microcontrolador genera entonces pulsos en `SCK` y lee, uno a uno, los bits entregados por `DOUT`.

Los pulsos adicionales después de los 24 bits también permiten seleccionar el canal y la ganancia que utilizará la siguiente conversión.

Aunque las señales recuerdan a otros buses síncronos, esta comunicación no es SPI estándar. En las primeras versiones la gestiona la biblioteca de Bogde. Más adelante el proyecto sustituye esa biblioteca por su propio driver del HX711.

El HX711 tampoco entrega gramos. Su responsabilidad termina al proporcionar un código digital relacionado con la tensión diferencial medida.

### 2.4 Arduino Nano y ATmega328P

El Arduino Nano es una placa de desarrollo. El ATmega328P es el microcontrolador que ejecuta el firmware. No son exactamente lo mismo.

El microcontrolador contiene, entre otros elementos:

- Una CPU AVR de 8 bits.
- Memoria flash para el programa.
- SRAM para los datos utilizados durante la ejecución.
- EEPROM no volátil.
- Puertos digitales de entrada y salida.
- Temporizadores.
- Un ADC interno.
- Una interfaz serie USART.
- Otros periféricos internos.

En este proyecto trabaja a una frecuencia de reloj de $16\ \text{MHz}$.

Sus memorias principales son:

| Memoria | Capacidad física | Uso general |
| :--- | :--- | :--- |
| **Flash** | $32\ \text{KiB}$ | Instrucciones y datos constantes |
| **SRAM** | $2\ \text{KiB}$ | Variables y estado durante la ejecución |
| **EEPROM** | $1\ \text{KiB}$ | Datos que deben sobrevivir al apagado |

Aunque el ATmega328P contiene $32\ \text{KiB}$ de flash, el entorno actual reserva espacio para el bootloader del Nano y permite utilizar $30\ 720\ \text{bytes}$ para la aplicación.

La placa Nano añade alrededor del ATmega328P elementos útiles para el desarrollo:

- Regulación y distribución de alimentación.
- Reloj u oscilador.
- Conector USB.
- Conversor USB-serie.
- Circuito de reinicio.
- Bootloader.
- Pines accesibles mediante conectores.
- Un LED integrado asociado normalmente a `D13`.

El conversor USB-serie puede ser, dependiendo de la placa, un CH340, FT232 u otro dispositivo equivalente. Este circuito no ejecuta el programa principal: actúa como puente entre el USB del ordenador y la interfaz serie del ATmega328P.

En el proyecto utilizamos el USB para:

- Cargar el firmware.
- Recibir mensajes de diagnóstico.
- Introducir comandos mediante la consola serie.
- Alimentar el prototipo durante parte del desarrollo.

#### El ADC interno no mide la célula

El ATmega328P contiene un ADC de 10 bits, pero no lo utilizamos para leer directamente la célula.

La señal de la célula es diferencial y extremadamente pequeña. El HX711 aporta una entrada diferencial, amplificación y una conversión especializada para pesaje. El Nano recibe después datos digitales mediante `DOUT`.

Por tanto, el camino no es:

$$\text{célula} \longrightarrow \text{pin analógico del Nano}$$

Es:

$$\text{célula} \longrightarrow \text{HX711} \longrightarrow \text{pines digitales del Nano}$$

#### Arduino al principio, AVR directo al final

La placa física sigue siendo un Arduino Nano durante toda la evolución, pero la capa de software cambia.

En las primeras versiones utilizamos:

- El framework Arduino.
- `setup()` y `loop()`.
- Funciones como `pinMode()`, `digitalRead()` y `digitalWrite()`.
- La biblioteca de Bogde para el HX711.

En las últimas versiones utilizamos:

- Un `main()` propio.
- AVR-LibC.
- Acceso directo a los periféricos del ATmega328P.
- Un driver HX711 propio.
- HAL y módulos desarrollados dentro del proyecto.

Por tanto, usar una placa Arduino no obliga a utilizar permanentemente el framework Arduino. La placa es el hardware; el framework es una capa de software.

### 2.5 Pulsadores

El prototipo actual tiene dos pulsadores momentáneos:

- Pulsador de tara conectado a `D4`.
- Pulsador de calibración conectado a `D8`.

En las primeras versiones solo aparece el pulsador de tara. El segundo pulsador se incorpora posteriormente al evolucionar el procedimiento de calibración.

Cada pulsador se conecta entre su entrada digital y GND. El firmware activa la resistencia pull-up interna del ATmega328P.

El comportamiento eléctrico es:

$$\text{pulsador liberado} \longrightarrow \text{entrada conectada débilmente a } V_\text{CC} \longrightarrow \text{HIGH}$$
$$\text{pulsador pulsado} \longrightarrow \text{entrada conectada directamente a GND} \longrightarrow \text{LOW}$$

Por eso decimos que los botones son activos en nivel bajo o *active-low*: la acción física de pulsar se representa eléctricamente con un cero lógico.

La resistencia pull-up evita que el pin quede flotante cuando el pulsador está abierto. Una entrada flotante podría captar interferencias y cambiar aparentemente de estado sin que nadie pulsase el botón.

El pulsador físico no envía al programa un evento como “el usuario ha pulsado una vez”. Solo cambia el nivel eléctrico de un pin.

El firmware debe interpretar esa señal y determinar:

- Si el botón está pulsado o liberado.
- Si el cambio es estable o un rebote mecánico.
- Si se produjo una pulsación corta.
- Si el usuario mantiene el botón pulsado.
- Si la pulsación debe ignorarse en el estado actual.
- Si la misma pulsación ya fue procesada.

Cuando los contactos metálicos de un pulsador se cierran o abren, pueden producir varios cambios rápidos antes de estabilizarse. Este fenómeno se llama rebote. Sin antirrebote, una sola pulsación podría parecer varias.

### 2.6 LED indicadores y resistencias

El prototipo utiliza tres LED externos:

- LED de nivel bajo.
- LED de nivel medio.
- LED de nivel alto.

Están conectados a las salidas `D5`, `D6` y `D7`, respectivamente.

Las salidas son activas en nivel alto:

$$\text{salida LOW} \longrightarrow \text{LED apagado}$$
$$\text{salida HIGH} \longrightarrow \text{LED encendido}$$

Cada LED necesita una resistencia limitadora de corriente. Sin ella, la corriente estaría limitada principalmente por las características internas del LED y del pin, lo que podría dañar ambos componentes.

La resistencia puede estimarse mediante la ley de Ohm:

$$R = \frac{V_\text{salida} - V_\text{LED}}{I_\text{LED}}$$

Por ejemplo, para una salida de $5\ \text{V}$, un LED rojo con una caída aproximada de $2\ \text{V}$ y una corriente deseada de $4{,}4\ \text{mA}$:

$$R = \frac{5\ \text{V} - 2\ \text{V}}{4{,}4\ \text{mA}} \approx 680\ \Omega$$

Es solamente un ejemplo de cálculo; el valor apropiado depende del LED, del brillo necesario y de los límites eléctricos del microcontrolador.

Los tres LED físicos permiten representar cuatro estados lógicos:

| Estado | Indicación normal |
| :--- | :--- |
| **`VERY_LOW`** | LED bajo parpadeando |
| **`LOW`** | LED bajo encendido permanentemente |
| **`MEDIUM`** | LED medio encendido |
| **`HIGH`** | LED alto encendido |

El parpadeo permite reutilizar el LED bajo para distinguir `VERY_LOW` de `LOW`; no existe un cuarto LED dedicado.

Los LED también se reutilizan temporalmente para mostrar operaciones como:

- Tara requerida.
- Tara en curso.
- Etapas de calibración.
- Operación correcta.
- Error de operación.

Esto significa que los LED son recursos físicos compartidos por distintos comportamientos del firmware. El programa debe decidir qué módulo tiene el control de ellos en cada momento.

#### Futuras luces de torre de 24 V

Las futuras luces de torre de $24\ \text{V}$ no pueden sustituir directamente a estos LED conectándolas a los pines del Nano.

Un pin del ATmega328P:

- Trabaja aproximadamente a $5\ \text{V}$.
- Solo puede entregar o absorber una corriente limitada.
- No está protegido para soportar $24\ \text{V}$.
- No está diseñado para alimentar cargas industriales.

Será necesario utilizar una etapa de potencia, por ejemplo con transistores o MOSFET de nivel lógico. Según el tipo de carga también podrían ser necesarias protecciones contra transitorios, como un diodo de rueda libre en cargas inductivas.

Esta etapa de potencia todavía no forma parte del hardware actual del repositorio.

### 2.7 Alimentación, masa y USB

Todos los circuitos que intercambian directamente señales digitales necesitan referencias eléctricas compatibles.

En el prototipo, el Nano y el HX711 comparten GND. Esto permite que los niveles de `DOUT` y `SCK` tengan el mismo punto de referencia.

GND no significa necesariamente “ausencia absoluta de tensión”. Es el nodo que el circuito toma como referencia de $0\ \text{V}$ para comparar las demás tensiones.

La calidad de la alimentación también afecta a la medida. La señal de la célula es muy pequeña, por lo que el sistema puede verse afectado por:

- Ruido de convertidores de alimentación.
- Cables largos.
- Malas conexiones de masa.
- Motores, relés o cargas conmutadas.
- Acoplamiento electromagnético.
- Falta de desacoplo.
- Variaciones térmicas.

Durante el desarrollo, la conexión USB simplifica la alimentación, la programación y la consola. En una instalación futura alimentada a $24\ \text{V}$ será necesario diseñar una arquitectura que obtenga una tensión adecuada para el Nano y la electrónica de medida, manteniendo las cargas de potencia correctamente controladas.

### 2.8 Conexiones utilizadas por el firmware actual

Las asignaciones se encuentran en `src/config.h`.

| Pin del Nano | Dirección principal | Función |
| :--- | :--- | :--- |
| **D0 / RX** | Entrada | Recepción de la consola serie |
| **D1 / TX** | Salida | Transmisión de la consola serie |
| **D2** | Entrada | `DOUT` del HX711 |
| **D3** | Salida | `SCK` del HX711 |
| **D4** | Entrada con pull-up | Pulsador de tara/cancelación |
| **D5** | Salida | LED de nivel bajo |
| **D6** | Salida | LED de nivel medio |
| **D7** | Salida | LED de nivel alto |
| **D8** | Entrada con pull-up | Pulsador de calibración |

Los nombres `D0`, `D1`, etc. pertenecen a la numeración de la placa Arduino. Internamente, estos pines corresponden a bits concretos de los puertos del ATmega328P.

Por ejemplo, más adelante veremos que `D2` no es el “pin 2” físico del encapsulado ni una entidad especial dentro de la CPU. Es un nombre de la placa que Arduino y nuestro HAL traducen al puerto y bit correspondientes del microcontrolador.

### 2.9 Límites de responsabilidad

Es importante no atribuir a cada componente funciones que realmente pertenecen a otro.

| Componente | Responsabilidad principal | Lo que no hace |
| :--- | :--- | :--- |
| **Estructura mecánica** | Transmitir la fuerza | No produce una lectura digital |
| **Célula de carga** | Convertir fuerza en tensión diferencial | No entrega gramos |
| **HX711** | Amplificar y digitalizar la señal | No conoce la tara ni los niveles |
| **ATmega328P** | Ejecutar el firmware | No corrige por sí solo un montaje defectuoso |
| **Pulsadores** | Cambiar un nivel eléctrico | No generan directamente pulsaciones cortas o largas |
| **LED** | Emitir luz cuando circula corriente | No conocen el estado del sistema |
| **Resistencias de LED** | Limitar la corriente | No controlan cuándo se enciende el LED |
| **Conversor USB-serie** | Comunicar ordenador y USART | No ejecuta la aplicación |

La medida final aparece como resultado de la colaboración de todos ellos:

$$\text{montaje correcto} + \text{célula conectada} + \text{HX711 alimentado} + \text{comunicación válida} + \text{firmware} + \text{tara/calibración} = \text{medida útil}$$

### 2.10 Tensión, corriente y masa eléctrica

Para comprender las conexiones conviene distinguir tres ideas básicas:

- La **tensión** es una diferencia de potencial eléctrico entre dos puntos y se mide en voltios.
- La **corriente** es el movimiento de carga eléctrica y se mide en amperios.
- La **masa eléctrica** o `GND` es el nodo que el circuito utiliza como referencia común de tensión.

Decir que un pin tiene `5 V` significa realmente:

```text
la tensión de ese pin es aproximadamente 5 V respecto a GND
```

La masa eléctrica no es necesariamente la tierra de protección de una instalación. En este prototipo, `GND` es la referencia común de baja tensión del Nano, el HX711, los pulsadores y los LED.

Para que dos circuitos intercambien señales digitales necesitan interpretar las tensiones con la misma referencia. Por eso, cuando el Nano y el HX711 se alimentan de una misma fuente, también comparten `GND`.

### 2.11 Alimentación y señal no son la misma cosa

Un conductor de alimentación entrega energía al circuito. Un conductor de señal transporta información.

En el HX711 aparecen ambos tipos:

| Tipo | Ejemplos | Función |
| --- | --- | --- |
| Alimentación | `VCC`, `GND` | Permitir que funcione la electrónica |
| Excitación | `E+`, `E−` | Alimentar el puente de la célula |
| Señal analógica | `A+`, `A−` | Llevar la pequeña tensión diferencial |
| Señal digital | `DOUT`, `SCK` | Intercambiar estado, bits y reloj |

No debemos intercambiarlos porque todos sean cables. Aplicar una tensión de alimentación a una entrada de señal puede producir una lectura incorrecta o dañar el componente.

### 2.12 Entrada, salida y punto de vista

Las palabras **entrada** y **salida** siempre necesitan un punto de vista.

Por ejemplo:

```text
HX711 DOUT:
salida para el HX711
entrada para el ATmega328P

HX711 SCK:
entrada para el HX711
salida para el ATmega328P
```

El firmware configura cada pin del microcontrolador según ese sentido:

- Un pin de entrada observa un nivel eléctrico.
- Un pin de salida fuerza un nivel eléctrico.
- Una entrada con pull-up añade una resistencia interna hacia la alimentación para evitar que quede flotante.

Una entrada flotante no tiene un nivel definido y puede cambiar debido al ruido. El pull-up hace que el estado sin pulsar sea estable.

### 2.13 Niveles eléctricos y valores lógicos

`HIGH` y `LOW` son nombres lógicos. Se corresponden con intervalos de tensión que el microcontrolador interpreta como uno o cero.

No significan necesariamente:

```text
HIGH = exactamente 5,000 V
LOW  = exactamente 0,000 V
```

El datasheet define los límites que garantizan cada interpretación.

Con el pulsador conectado a `GND` y el pull-up activado:

```text
sin pulsar:
pin llevado hacia la alimentación
→ HIGH

pulsado:
pin conectado a GND
→ LOW
```

Por eso se dice que el pulsador es **activo en nivel bajo**. La acción física ocurre cuando el valor lógico es `LOW`.

### 2.14 Por qué los LED necesitan resistencia

Un LED es un diodo que emite luz cuando circula corriente en el sentido adecuado. No limita por sí solo esa corriente de forma segura.

La resistencia en serie absorbe parte de la tensión y establece aproximadamente la corriente:

$$I = \frac{V_\text{salida} - V_\text{LED}}{R}$$

Por ejemplo, con una salida cercana a `5 V`, un LED rojo con una caída aproximada de `2 V` y una resistencia de `330 Ω`:

$$I \approx \frac{5 - 2}{330} \approx 0{,}0091\ \text{A} = 9{,}1\ \text{mA}$$

Los valores son aproximados porque la tensión del pin y la caída del LED cambian con la corriente y con el dispositivo concreto.

Una torre luminosa de `24 V` no se conecta directamente al pin. El pin solo proporciona una señal de control a una etapa de potencia, por ejemplo un MOSFET adecuado, mientras una fuente de `24 V` alimenta la carga.

### 2.15 Qué pertenece al prototipo y qué pertenece al producto futuro

El montaje actual permite aprender y validar el firmware, pero todavía no define por completo un equipo industrial.

| Prototipo actual | Futuro producto |
| --- | --- |
| Nano por USB o baja tensión | Fuente diseñada desde una entrada industrial |
| LED pequeños | Posible torre luminosa de 24 V |
| Cableado de banco | Conectores, protección y caja |
| HX711 en módulo | Posible ADC diferente o PCB propia |
| Consola USB-serie | Interfaz de servicio definida |
| Montaje temporal | Mecánica rígida y repetible |

Esta separación evita introducir requisitos futuros como si ya estuviesen implementados.

### 2.16 Comprobación del apartado

Antes de continuar deberíamos poder:

1. Recorrer físicamente el camino desde el recipiente hasta el ATmega328P.
2. Diferenciar la célula, el chip HX711 y el módulo HX711.
3. Explicar para qué sirven `E+`, `E−`, `A+`, `A−`, `DOUT` y `SCK`.
4. Distinguir la placa Nano del microcontrolador ATmega328P.
5. Explicar por qué el ADC interno del ATmega328P no se usa directamente.
6. Explicar por qué un pulsador con pull-up entrega `LOW` al pulsarlo.
7. Explicar por qué el LED necesita una resistencia.
8. Identificar qué elementos del prototipo necesitarían una etapa de potencia en una instalación de `24 V`.

## 3. Recorrido completo de una medida

Para comprender el firmware no basta con conocer los componentes por separado. También debemos entender cómo circula la información entre ellos.

Una medida completa atraviesa varias transformaciones:

1. La masa produce una fuerza.
2. La fuerza deforma la célula de carga.
3. La deformación modifica la resistencia de las galgas.
4. El puente de Wheatstone genera una tensión diferencial.
5. El HX711 amplifica y digitaliza esa tensión.
6. El microcontrolador recibe una lectura bruta.
7. El firmware elimina el offset de tara.
8. El factor de calibración convierte las cuentas netas en gramos.
9. La aplicación compara la masa con los umbrales.
10. La histéresis determina si debe cambiar el estado.
11. El módulo de LED representa visualmente el estado elegido.

Cada etapa recibe una información, la transforma y entrega un resultado a la siguiente.

### 3.1 El recorrido físico de la medida

El proceso comienza cuando colocamos una masa sobre el sistema.

La masa y la fuerza no son exactamente la misma magnitud:

- La masa expresa la cantidad de materia y se mide normalmente en gramos o kilogramos.
- La fuerza expresa una interacción mecánica y se mide en newtons.

La fuerza gravitatoria ejercida por una masa puede representarse aproximadamente como:

```text
fuerza = masa × aceleración de la gravedad
```

La célula de carga responde realmente a la fuerza aplicada sobre su estructura. Sin embargo, como el sistema se utiliza bajo una gravedad aproximadamente constante, podemos calibrarlo para expresar el resultado como una masa en gramos.

La fuerza debe transmitirse desde el recipiente hasta la zona sensible de la célula:

```text
contenido
→ recipiente
→ plataforma
→ célula de carga
→ soporte fijo
```

Si parte de la fuerza se desvía por otro camino, la célula no recibe toda la carga. Esto puede ocurrir, por ejemplo, si el recipiente roza contra una estructura externa o si un cable tira de la plataforma.

En ese caso, aunque la masa real no cambie, la fuerza que llega a la célula sí puede cambiar.

### 3.2 Deformación y cambio de resistencia

Cuando recibe la carga, el cuerpo metálico de la célula se deforma ligeramente. Esta deformación es muy pequeña y se mantiene dentro de la región elástica del material durante el funcionamiento normal.

Que la deformación sea elástica significa que la célula debería recuperar aproximadamente su forma original cuando se retira la carga.

Las galgas extensométricas están adheridas al cuerpo metálico. Cuando este se deforma:

- Algunas galgas se estiran.
- Otras se comprimen.
- Las galgas estiradas cambian su resistencia.
- Las galgas comprimidas cambian su resistencia en el sentido contrario.

Los cambios de resistencia son muy pequeños. Por eso las galgas suelen conectarse formando un puente de Wheatstone, que permite convertir esas pequeñas variaciones en una tensión diferencial.

### 3.3 Excitación del puente

El puente de Wheatstone necesita alimentación para funcionar. El HX711 proporciona normalmente esa excitación a través de las conexiones `E+` y `E−`.

La tensión de excitación puede expresarse como:

```text
tensión de excitación = tensión en E+ − tensión en E−
```

Las conexiones `A+` y `A−` transportan la señal producida por el puente.

La tensión diferencial que recibe el HX711 es:

```text
tensión diferencial = tensión en A+ − tensión en A−
```

Cuando no existe carga, la tensión diferencial ideal sería cero. En un sistema real normalmente aparece una pequeña tensión incluso sin carga debido a:

- Tolerancias de las galgas.
- Tensiones mecánicas del montaje.
- Peso de la plataforma.
- Peso del recipiente.
- Diferencias en las resistencias.
- Variaciones térmicas.
- Pequeños desequilibrios electrónicos.

Por eso la lectura sin contenido no suele ser cero. Posteriormente utilizaremos la tara para decidir qué lectura queremos tratar como cero.

### 3.4 Amplificación y conversión en el HX711

La tensión diferencial de la célula puede ser de solamente unos pocos milivoltios a plena carga. Los cambios producidos por pequeñas variaciones de masa son todavía menores.

El HX711 amplifica esta señal mediante su amplificador de ganancia programable y después la convierte en un número digital utilizando su ADC sigma-delta.

El recorrido interno simplificado es:

```text
tensión diferencial
→ amplificador
→ ADC sigma-delta
→ código digital de 24 bits
```

El ADC no convierte directamente la señal en gramos. Solo produce un código numérico relacionado con la tensión diferencial presente en su entrada.

Este código depende de numerosos factores:

- La señal de la célula.
- La tensión de excitación.
- La ganancia seleccionada.
- La referencia interna del convertidor.
- El offset del sistema.
- El ruido eléctrico.
- La configuración del HX711.
- El montaje mecánico.

Por tanto, todavía necesitamos interpretar el código mediante el firmware.

### 3.5 Disponibilidad de una nueva conversión

El HX711 realiza conversiones de forma periódica. La velocidad depende de la configuración de su pin `RATE` y del diseño del módulo.

Mientras está realizando una conversión, el microcontrolador todavía no puede obtener un resultado nuevo.

La señal `DOUT` cumple dos funciones:

- Indicar si existe una nueva conversión disponible.
- Entregar los bits de dicha conversión durante la lectura.

De forma simplificada:

```text
DOUT en HIGH → conversión todavía no disponible
DOUT en LOW  → nueva conversión preparada
```

El firmware debe comprobar el estado de `DOUT` antes de iniciar la lectura.

Si todavía no existe una conversión disponible, el programa puede continuar realizando otras tareas, como:

- Actualizar el antirrebote de los pulsadores.
- Gestionar la máquina de estados de calibración.
- Actualizar el parpadeo de los LED.
- Procesar la consola serie.
- Comprobar temporizadores.

Esto permite evitar que todo el programa quede detenido esperando innecesariamente al HX711.

### 3.6 Lectura de los 24 bits

Cuando `DOUT` indica que existe una conversión disponible, el microcontrolador genera pulsos en `SCK`.

En cada pulso recibe un bit a través de `DOUT`. Después de 24 pulsos se ha transferido la conversión completa.

De manera conceptual:

```text
pulso de SCK
→ leer un bit de DOUT
→ guardar el bit
→ repetir hasta completar 24 bits
```

Los pulsos adicionales permiten seleccionar el canal y la ganancia que utilizará la siguiente conversión.

Esto tiene una consecuencia importante: la selección efectuada al terminar una lectura configura la conversión siguiente, no la que acabamos de recibir.

El valor de 24 bits utiliza una representación con signo. Por eso el resultado puede ser positivo o negativo.

En el ATmega328P normalmente se guarda en una variable de 32 bits después de extender correctamente el signo. En las primeras versiones, esta operación la realiza la biblioteca de Bogde. En el futuro driver propio tendremos que implementarla nosotros.

Una lectura negativa no significa automáticamente que exista una masa negativa. Solamente indica que el código del ADC se encuentra en la zona negativa de su escala numérica.

Lo importante para calcular la masa es cuánto cambia la lectura con respecto al offset de tara.

### 3.7 Lectura bruta

El número recibido directamente del HX711 se denomina lectura bruta o `raw reading`.

Por ejemplo:

```text
lectura bruta = −104 318 cuentas
```

La unidad que utilizamos informalmente es `cuentas del ADC`.

Esta lectura todavía incluye:

- El peso de la plataforma.
- El peso del recipiente.
- El desequilibrio inicial de la célula.
- Las tensiones mecánicas del montaje.
- El offset del HX711.
- La carga que queremos medir.
- El ruido presente en esa conversión.

Una sola lectura bruta puede fluctuar ligeramente aunque la carga permanezca inmóvil. Por esa razón puede resultar útil combinar varias muestras.

### 3.8 Promedio y reducción del ruido

Una forma sencilla de reducir la variación aleatoria consiste en calcular el promedio de varias lecturas.

```text
promedio = suma de las lecturas / número de lecturas
```

Por ejemplo, si obtenemos cinco muestras:

```text
−104 320
−104 316
−104 321
−104 317
−104 316
```

El promedio será aproximadamente:

```text
−104 318 cuentas
```

El promedio reduce parte del ruido aleatorio porque las variaciones positivas y negativas tienden a compensarse.

Sin embargo, también tiene costes:

- Necesita esperar o acumular varias conversiones.
- Aumenta el tiempo necesario para obtener un resultado.
- Puede hacer que la respuesta a un cambio real de masa sea más lenta.
- No elimina errores sistemáticos.
- No corrige un montaje defectuoso.
- No evita por sí solo todos los cambios de estado cerca de un umbral.

El filtrado actúa sobre la medida numérica. La histéresis, en cambio, actúa posteriormente sobre la decisión de nivel. Son mecanismos relacionados, pero resuelven problemas diferentes.

### 3.9 Aplicación de la tara

El offset de tara es la lectura que el firmware ha decidido considerar como cero.

Supongamos que obtenemos esta lectura con el recipiente vacío:

```text
offset de tara = −172 702 cuentas
```

Posteriormente colocamos contenido y obtenemos:

```text
lectura bruta = −104 318 cuentas
```

La lectura neta se calcula así:

```text
lectura neta = lectura bruta − offset de tara
```

Sustituyendo los valores:

```text
lectura neta = −104 318 − (−172 702)
lectura neta = 68 384 cuentas
```

Aunque ambas lecturas brutas eran negativas, su diferencia es positiva.

Esto demuestra por qué el signo de la lectura bruta no indica directamente el signo de la masa.

La tara desplaza el cero del sistema, pero no modifica su sensibilidad. Después de tarar:

```text
recipiente vacío → aproximadamente 0 g
recipiente con contenido → masa aproximada del contenido
```

Si cambiamos el recipiente por otro más pesado, normalmente cambia el offset de tara. El factor de calibración no debería cambiar si la sensibilidad y el montaje permanecen iguales.

### 3.10 Aplicación del factor de calibración

La lectura neta todavía se expresa en cuentas. Para convertirla en gramos utilizamos el factor de calibración.

En nuestro sistema, el factor puede interpretarse como:

```text
factor de calibración = cuentas que cambian por cada gramo
```

Sus unidades son:

```text
cuentas por gramo
```

La conversión se realiza así:

```text
masa en gramos = lectura neta / factor de calibración
```

Utilizando un factor real obtenido durante nuestras pruebas:

```text
lectura neta = 68 384 cuentas
factor = 45.589332 cuentas por gramo
```

La masa calculada será:

```text
masa = 68 384 / 45.589332
masa ≈ 1 500 g
```

Las unidades también permiten comprobar que la operación tiene sentido:

```text
cuentas / (cuentas por gramo) = gramos
```

Las cuentas aparecen tanto en el numerador como en el denominador y el resultado queda expresado en gramos.

En C y C++ los números decimales se escriben utilizando un punto:

```text
45.589332
```

Aunque en español escribamos normalmente:

```text
45,589332
```

No debemos utilizar la coma decimal dentro del código fuente.

### 3.11 Cómo se obtiene el factor de calibración

Para calcular el factor se utiliza una masa conocida.

Primero se realiza la tara con la estructura que queremos considerar como cero. Después se coloca una masa conocida y se obtiene una nueva lectura.

El cálculo conceptual es:

```text
factor de calibración =
    lectura neta con la masa conocida
    /
    masa conocida en gramos
```

Por ejemplo:

```text
lectura neta = 68 384 cuentas
masa conocida = 1 500 g
```

Entonces:

```text
factor = 68 384 / 1 500
factor ≈ 45.589332 cuentas por gramo
```

Si intercambiásemos `A+` y `A−`, la lectura neta podría pasar a ser negativa al añadir carga. En ese caso, el factor de calibración también podría ser negativo:

```text
lectura neta negativa / factor negativo = masa positiva
```

No es obligatorio que el factor sea positivo. Lo importante es que su signo sea coherente con el sentido en el que cambia la lectura.

### 3.12 De la masa al estado de nivel

Una vez calculada la masa, termina la responsabilidad principal del módulo de medida y comienza la decisión propia de la aplicación.

La aplicación no necesita conocer las cuentas del ADC ni los detalles del protocolo del HX711. Recibe una masa y la compara con los umbrales configurados.

Por ejemplo, de forma conceptual:

```text
masa muy pequeña → VERY_LOW
masa baja        → LOW
masa intermedia  → MEDIUM
masa alta        → HIGH
```

Los valores exactos de los umbrales dependen del recipiente y de la aplicación.

Esta separación es importante porque permite cambiar el sistema de medida sin reescribir toda la lógica de nivel. Podríamos sustituir el HX711 por un NAU7802 o un ADS1232 y seguir entregando gramos a la aplicación.

La lógica de nivel podría continuar trabajando con la misma idea:

```text
masa en gramos → estado de nivel
```

### 3.13 Aplicación de la histéresis

Si la masa está lejos de los umbrales, elegir el estado resulta sencillo. El problema aparece cuando la medida fluctúa alrededor de uno de ellos.

Supongamos un límite nominal de `1 000 g` entre `LOW` y `MEDIUM`.

Sin histéresis podría ocurrir:

```text
999 g  → LOW
1001 g → MEDIUM
998 g  → LOW
1002 g → MEDIUM
```

Aunque la masa real apenas haya cambiado, los LED podrían alternarse constantemente.

Con histéresis podemos utilizar dos límites diferentes:

```text
subir de LOW a MEDIUM: masa igual o superior a 1 000 g
bajar de MEDIUM a LOW: masa inferior a 980 g
```

Entre `980 g` y `1 000 g`, el sistema conserva el estado anterior.

Por ejemplo, si el estado actual es `LOW`:

```text
990 g → continúa en LOW
```

Pero si el estado actual es `MEDIUM`:

```text
990 g → continúa en MEDIUM
```

La misma masa puede producir una decisión diferente porque también se tiene en cuenta el estado anterior.

Por eso la histéresis necesita memoria. No puede implementarse correctamente observando solamente la medida actual.

### 3.14 Estado lógico y señalización física

Después de decidir el estado, el módulo encargado de los LED transforma ese estado lógico en señales eléctricas.

Por ejemplo:

| Estado lógico | Salida visual        |
| ------------- | -------------------- |
| `VERY_LOW`    | LED bajo parpadeando |
| `LOW`         | LED bajo fijo        |
| `MEDIUM`      | LED medio fijo       |
| `HIGH`        | LED alto fijo        |

La decisión conceptual es:

```text
masa
→ estado de nivel
→ patrón de los LED
```

El módulo de nivel no debería necesitar saber cómo se obtuvo la masa. Del mismo modo, el driver del HX711 no debería decidir qué LED debe encenderse.

Separar estas responsabilidades permite modificar cada parte con menos riesgo de afectar a las demás.

### 3.15 El parpadeo introduce una dimensión temporal

Los estados `VERY_LOW` y `LOW` utilizan el mismo LED físico. Se diferencian mediante el tiempo:

```text
VERY_LOW → alternar periódicamente entre encendido y apagado
LOW      → permanecer encendido
```

Por tanto, no basta con escribir una vez el estado del pin. El firmware debe recordar:

- Si el LED está actualmente encendido o apagado.
- Cuándo se produjo el último cambio.
- Cuánto dura cada intervalo.
- Si el estado actual necesita parpadeo.

El programa compara el tiempo actual con el instante del último cambio. Cuando transcurre el intervalo configurado, conmuta el LED.

Este mecanismo permite que el resto del programa siga funcionando mientras el LED parpadea. No es necesario detener el microcontrolador con una espera larga.

### 3.16 Los pulsadores siguen otro recorrido

Los pulsadores no forman parte directa del camino normal de una medida. Constituyen entradas de control que pueden modificar la forma en la que se interpreta esa medida.

El recorrido de una pulsación es:

```text
pulsación física
→ cambio eléctrico en el pin
→ antirrebote
→ detección de un evento
→ ejecución de una acción
```

Por ejemplo, al pulsar el botón de tara:

1. El contacto conecta el pin con `GND`.
2. La entrada pasa a `LOW`.
3. El módulo del botón comprueba que el cambio sea estable.
4. El firmware detecta una nueva pulsación.
5. El módulo de la báscula obtiene o utiliza una lectura estable.
6. Esa lectura se guarda como nuevo offset de tara.
7. Las medidas posteriores se calculan respecto a ese nuevo cero.

La pulsación no modifica físicamente la célula ni ordena al HX711 que entregue gramos. Modifica un parámetro utilizado posteriormente por el firmware.

El botón de calibración inicia un procedimiento más largo. Durante ese procedimiento, una máquina de estados coordina:

- La tara inicial.
- La espera de una masa conocida.
- La captura de lecturas.
- El cálculo del factor.
- La validación del resultado.
- El almacenamiento en EEPROM.
- La señalización mediante los LED.
- La posibilidad de cancelar la operación.

### 3.17 Recuperación de la calibración al arrancar

Cuando se apaga el Nano, las variables guardadas solamente en SRAM desaparecen.

Para conservar el offset de tara y el factor de calibración, las versiones posteriores del proyecto los almacenan en EEPROM.

Durante el arranque, el firmware sigue un recorrido diferente al de una medida normal:

1. Inicializa el hardware.
2. Lee los datos guardados en EEPROM.
3. Comprueba si tienen un formato válido.
4. Recupera el offset y el factor.
5. Configura el módulo de la báscula.
6. Comienza la adquisición de medidas.

Si los datos no son válidos, el sistema no debería utilizar cualquier contenido de la EEPROM como si fuese una calibración real. Debe adoptar un comportamiento seguro, utilizar valores predeterminados cuando proceda o solicitar una nueva calibración.

La EEPROM no participa en cada lectura. Se utiliza principalmente para recuperar o guardar parámetros que deben sobrevivir al apagado.

### 3.18 Ejemplo completo

Podemos seguir una medida real de principio a fin.

Se coloca una masa conocida de `1 500 g` en el recipiente.

La cadena conceptual es:

```text
1 500 g
→ fuerza sobre la plataforma
→ deformación de la célula
→ cambio de resistencia en las galgas
→ tensión diferencial
→ amplificación en el HX711
→ conversión digital
→ lectura bruta de −104 318 cuentas
```

El firmware conoce este offset:

```text
offset de tara = −172 702 cuentas
```

Calcula la lectura neta:

```text
lectura neta = −104 318 − (−172 702)
lectura neta = 68 384 cuentas
```

Aplica el factor de calibración:

```text
masa = 68 384 / 45.589332
masa ≈ 1 500 g
```

La aplicación compara `1 500 g` con sus umbrales y con el estado anterior.

Supongamos que el resultado es:

```text
estado = MEDIUM
```

El módulo de los LED lo representa así:

```text
LED bajo  = apagado
LED medio = encendido
LED alto  = apagado
```

Lo que el usuario observa como un LED encendido es, por tanto, el resultado final de una cadena completa de transformaciones físicas, eléctricas y lógicas.

### 3.19 Qué ocurre si falla una etapa

Un resultado incorrecto no implica automáticamente que el error esté en el código.

| Problema observado                                             | Posibles etapas afectadas                   |
| -------------------------------------------------------------- | ------------------------------------------- |
| La lectura cambia al tocar el cable                            | Montaje, cableado o interferencias          |
| El valor tiene el signo contrario                              | Polaridad de `A+` y `A−` o signo del factor |
| El cero es incorrecto                                          | Tara u offset guardado                      |
| El cero es correcto, pero la masa proporcionalmente incorrecta | Factor de calibración                       |
| La medida fluctúa mucho                                        | Ruido, alimentación, montaje o filtrado     |
| La masa es correcta, pero cambia mucho de estado               | Umbrales o histéresis                       |
| El estado interno es correcto, pero el LED no se enciende      | Salida, cableado, resistencia o LED         |
| El botón genera varias acciones                                | Antirrebote o detección de eventos          |
| La calibración se pierde al apagar                             | Almacenamiento o recuperación de EEPROM     |

Esta división ayuda a diagnosticar el sistema de forma ordenada.

En lugar de cambiar código al azar, podemos preguntar en qué punto de la cadena aparece por primera vez el resultado incorrecto:

```text
¿La mecánica transmite la fuerza?
¿La célula genera una señal coherente?
¿El HX711 produce cuentas coherentes?
¿La lectura neta es correcta?
¿La conversión a gramos es correcta?
¿El estado seleccionado es correcto?
¿Los LED representan ese estado?
```

### 3.20 Resumen del flujo

El camino principal de una medida puede resumirse así:

```text
masa
→ fuerza
→ deformación
→ cambio de resistencia
→ tensión diferencial
→ amplificación
→ conversión ADC
→ lectura bruta
→ promedio o filtrado
→ resta de la tara
→ lectura neta
→ división por el factor
→ masa calibrada
→ comparación con umbrales
→ aplicación de histéresis
→ estado de nivel
→ patrón de LED
```

A lo largo del recorrido aparecen tres dominios diferentes:

| Dominio     | Información principal                       |
| ----------- | ------------------------------------------- |
| Mecánico    | Fuerza y deformación                        |
| Electrónico | Resistencias, tensiones y señales digitales |
| Software    | Cuentas, gramos, estados y eventos          |

Comprender dónde cambia la naturaleza de la información será fundamental cuando estudiemos el código. Cada módulo del firmware debería trabajar principalmente con la representación que corresponde a su responsabilidad.

### 3.21 Representaciones y unidades a lo largo del recorrido

La misma realidad física se representa de maneras distintas según la etapa:

| Etapa | Representación | Unidad o tipo conceptual |
| --- | --- | --- |
| Contenido | Masa | `g` o `kg` |
| Acción sobre la célula | Fuerza | `N` |
| Puente de Wheatstone | Tensión diferencial | `mV` |
| HX711 | Código digital | cuentas del ADC |
| Después de la tara | Lectura neta | cuentas del ADC |
| Después de calibrar | Masa estimada | `g` |
| Lógica de nivel | Estado enumerado | `VERY_LOW`, `LOW`, `MEDIUM`, `HIGH` |
| Señalización | Niveles y tiempo | LED fijo o intermitente |

Las unidades ayudan a detectar operaciones equivocadas. Si dividimos cuentas entre cuentas por gramo, obtenemos gramos. Si sumásemos directamente gramos y cuentas, estaríamos mezclando representaciones incompatibles.

### 3.22 Datos, estado y eventos

En el recorrido aparecen tres clases de información:

- Un **dato** representa un valor, como `1 500 g`.
- Un **estado** representa una situación que se mantiene, como `MEDIUM`.
- Un **evento** representa algo que acaba de ocurrir, como `button_pressed`.

Esta diferencia afecta al código:

```text
dato:
puede actualizarse con cada lectura

estado:
debe recordarse entre iteraciones

evento:
normalmente se consume una vez
```

La histéresis necesita el estado anterior. El parpadeo necesita recordar el instante anterior. El botón produce un evento a partir de varios niveles eléctricos observados a lo largo del tiempo.

### 3.23 Tiempo de adquisición y tiempo de aplicación

El HX711 no entrega infinitas muestras de manera instantánea. Produce conversiones a una frecuencia limitada. El superloop del firmware, en cambio, puede recorrer otras tareas muchas veces entre dos muestras.

Por eso conviven dos ritmos:

```text
ritmo del convertidor:
cuándo existe una lectura nueva

ritmo de la aplicación:
cuándo se actualizan botones, consola, estados y LED
```

Una aplicación cooperativa no debe asumir que cada vuelta del bucle contiene una masa nueva. Debe distinguir:

```text
hay una muestra disponible
```

de:

```text
todavía no hay una muestra nueva
```

Este principio reaparecerá en el driver, la HAL de tiempo, las máquinas de estados y las pruebas.

### 3.24 Comprobación del apartado

Deberíamos poder reconstruir sin consultar el texto:

1. El recorrido desde la masa hasta el código de 24 bits.
2. La diferencia entre lectura bruta, offset y lectura neta.
3. La fórmula que convierte las cuentas en gramos.
4. Por qué el signo de la lectura bruta no equivale al signo de la masa.
5. La diferencia entre promedio e histéresis.
6. Por qué el estado anterior influye en una decisión con histéresis.
7. Cómo un estado lógico termina produciendo un patrón de LED.
8. Qué parte del recorrido corresponde a datos, estados y eventos.

## 4. Responsabilidades del firmware

El sistema completo realiza una tarea aparentemente sencilla:

```text
medir una masa
→ determinar un nivel
→ encender los LED correspondientes
```

Sin embargo, dentro de esa tarea existen varias responsabilidades diferentes:

- Comunicarse con el HX711.
- Interpretar sus lecturas.
- Aplicar la tara y el factor de calibración.
- Leer y filtrar los pulsadores.
- Determinar el nivel mediante umbrales e histéresis.
- Controlar los LED.
- Ejecutar el procedimiento de calibración.
- Guardar parámetros en EEPROM.
- Coordinar el funcionamiento general.
- Comunicarse con el usuario mediante el puerto serie.

Podríamos programar todas estas operaciones dentro de un único archivo y una única función. El microcontrolador sería capaz de ejecutar ese programa, pero el código se volvería progresivamente más difícil de comprender, comprobar y modificar.

La separación de responsabilidades intenta que cada parte del firmware tenga un propósito definido y unos límites claros.

### 4.1 Qué significa responsabilidad

Una responsabilidad es una tarea o conjunto de decisiones que pertenecen al mismo ámbito.

Por ejemplo, el módulo encargado de los pulsadores puede ser responsable de:

- Leer el nivel eléctrico del pin.
- Aplicar antirrebote.
- Recordar el estado anterior.
- Detectar una nueva pulsación.
- Detectar, si fuese necesario, una pulsación prolongada.

Sin embargo, no debería decidir que una pulsación concreta debe iniciar la calibración. Esa decisión depende del estado general de la aplicación.

Podemos distinguir las dos preguntas:

```text
¿Se ha producido una pulsación válida?
```

Esta pregunta pertenece al módulo del pulsador.

```text
¿Qué debe hacer el sistema como consecuencia de esa pulsación?
```

Esta pregunta pertenece a la aplicación.

Separar responsabilidades no significa crear un archivo diferente para cada línea o cada función. Significa agrupar el código según aquello que conoce y las decisiones que debe tomar.

Una forma útil de reconocer una responsabilidad consiste en preguntar:

```text
¿Por qué razón tendría que cambiar este código?
```

Por ejemplo:

- El código del botón cambia si modificamos el algoritmo de antirrebote.
- El código de nivel cambia si modificamos los umbrales o la histéresis.
- El driver del HX711 cambia si modificamos su protocolo.
- El almacenamiento cambia si modificamos el formato usado en EEPROM.
- La aplicación cambia si modificamos el comportamiento general del producto.

Si un mismo archivo cambia por demasiadas razones completamente diferentes, probablemente contiene responsabilidades que convendría separar.

### 4.2 Separación de responsabilidades no significa independencia absoluta

Los módulos necesitan colaborar entre sí. Separarlos no significa aislarlos completamente.

Por ejemplo:

1. El módulo de la báscula obtiene una masa.
2. La aplicación entrega esa masa al módulo de nivel.
3. El módulo de nivel determina un estado.
4. El sistema de señalización representa ese estado mediante los LED.

Existe comunicación entre los módulos, pero cada uno trabaja con la información apropiada para su responsabilidad.

El módulo de nivel no necesita saber:

- Cómo funciona el protocolo del HX711.
- Cuántos pulsos necesita `SCK`.
- Cómo se extiende el signo de un número de 24 bits.
- Qué valor bruto tenía el ADC.
- Cómo se guardó la calibración en EEPROM.

Solamente necesita recibir algo como:

```text
masa = 1 500 g
```

De forma parecida, el driver del HX711 no necesita saber:

- Qué significa `VERY_LOW`.
- Cuáles son los umbrales.
- Qué LED debe encenderse.
- Si el usuario está realizando una calibración.
- Si el producto mide leche, pienso, agua u otro material.

Solamente debe ocuparse de comunicarse correctamente con el convertidor.

### 4.3 Responsabilidades principales del proyecto

A medida que el proyecto evoluciona, sus responsabilidades se distribuyen entre distintos módulos.

| Parte del firmware                 | Responsabilidad principal                                       |
| ---------------------------------- | --------------------------------------------------------------- |
| `main`                             | Iniciar el programa y mantener su ejecución                     |
| `app`                              | Coordinar el comportamiento general                             |
| `config`                           | Reunir la configuración del proyecto                            |
| Driver HX711 o biblioteca de Bogde | Comunicarse con el HX711                                        |
| `scale`                            | Convertir las lecturas en una medida útil                       |
| `button`                           | Convertir niveles eléctricos inestables en eventos de pulsación |
| `level_indicator`                  | Convertir una masa en un estado de nivel                        |
| Módulo de LED                      | Controlar las salidas y los patrones luminosos                  |
| Lógica de calibración              | Coordinar el procedimiento de calibración                       |
| Almacenamiento                     | Guardar y recuperar datos de EEPROM                             |
| Consola serie                      | Recibir comandos y mostrar información                          |

Esta tabla representa responsabilidades conceptuales. En algunas versiones del proyecto, varias de ellas todavía pueden encontrarse dentro del mismo módulo.

La evolución no consiste necesariamente en crear todos los archivos posibles desde el primer momento. Consiste en separar una responsabilidad cuando esa separación aporta claridad y tiene sentido para el tamaño actual del proyecto.

### 4.4 `main`: el punto de entrada

Todo programa necesita un punto por el que comienza su ejecución.

Cuando utilizamos el framework Arduino escribimos:

```cpp
void setup()
{
    // Inicialización.
}

void loop()
{
    // Trabajo repetitivo.
}
```

Aunque no veamos un `main()` en nuestro código, el framework Arduino proporciona uno internamente. De forma simplificada, hace algo parecido a:

```cpp
int main(void)
{
    arduino_hardware_init();
    setup();

    while (true)
    {
        loop();
    }
}
```

En la futura versión sin el framework Arduino tendremos nuestro propio `main()`:

```cpp
int main(void)
{
    app_init();

    while (true)
    {
        app_update();
    }
}
```

Los nombres exactos pueden variar, pero la idea es la misma:

1. Inicializar una vez.
2. Entrar en un bucle infinito.
3. Actualizar repetidamente el sistema.

En un sistema embebido como este, el programa normalmente no termina. Mientras exista alimentación, el microcontrolador continúa ejecutando el bucle principal.

`main` debería contener muy pocas decisiones propias. Su responsabilidad consiste principalmente en poner en marcha la aplicación y permitir que continúe ejecutándose.

No debería encargarse directamente de:

- Calcular el factor de calibración.
- Leer los 24 bits del HX711.
- Aplicar el antirrebote.
- Elegir los LED.
- Acceder al formato interno de la EEPROM.

Si `main` conoce todos esos detalles, deja de ser un punto de entrada y se convierte en un nuevo programa monolítico.

### 4.5 `app`: coordinación de la aplicación

El módulo `app` conoce el comportamiento global del sistema.

Es el lugar apropiado para coordinar preguntas como:

- ¿Estamos en funcionamiento normal o en calibración?
- ¿Debe aceptarse una pulsación de tara en este momento?
- ¿Qué ocurre si el usuario cancela una calibración?
- ¿Debe mostrarse el nivel normal o un patrón temporal?
- ¿Cuándo debe guardarse un nuevo factor en EEPROM?
- ¿Qué tareas deben actualizarse en cada iteración?

Podemos imaginarlo como el coordinador de varios especialistas:

```text
app
├── pide medidas a scale
├── obtiene eventos de button
├── entrega masas a level_indicator
├── solicita patrones al módulo de LED
├── dirige la calibración
└── solicita guardar o recuperar parámetros
```

El coordinador conoce el objetivo general, pero no necesita ejecutar personalmente todos los detalles.

Por ejemplo, `app` puede decidir:

```text
se ha pulsado tara
→ solicitar una nueva tara a scale
```

Pero no necesita calcular directamente:

```text
offset = promedio de las lecturas brutas
```

Ese cálculo pertenece a la báscula.

De forma parecida, `app` puede decidir:

```text
la calibración ha terminado correctamente
→ solicitar el patrón visual de éxito
```

Pero no necesita manipular directamente cada pin y cada intervalo de tiempo si existe un módulo de LED encargado de hacerlo.

### 4.6 `config`: configuración compartida

El archivo `config.h` reúne valores que describen la configuración del producto.

Por ejemplo:

- Pines utilizados.
- Umbrales de nivel.
- Intervalos de parpadeo.
- Tiempo de antirrebote.
- Masa conocida utilizada durante la calibración.
- Velocidad de la comunicación serie.
- Valores predeterminados.
- Tiempos máximos de espera.

Una constante de configuración podría verse así:

```cpp
constexpr uint8_t HX711_DOUT_PIN = 2;
constexpr uint8_t HX711_SCK_PIN = 3;
constexpr uint8_t TARE_BUTTON_PIN = 4;
```

Centralizar la configuración tiene varias ventajas:

- Permite localizar fácilmente los valores importantes.
- Evita repetir números sin explicación.
- Reduce el riesgo de utilizar valores diferentes para una misma función.
- Facilita adaptar el firmware a otro cableado.
- Hace que el resto del código exprese intención.

Esta línea:

```cpp
digitalRead(TARE_BUTTON_PIN);
```

explica mejor lo que ocurre que esta otra:

```cpp
digitalRead(4);
```

El número `4` solamente indica un valor. El nombre `TARE_BUTTON_PIN` explica su significado.

No obstante, `config.h` no debería convertirse en un lugar donde se ejecuta la lógica de la aplicación. Su responsabilidad principal es declarar configuración, no decidir el comportamiento dinámico del sistema.

### 4.7 El driver del HX711

El nivel más próximo al hardware es el encargado de comunicarse con el HX711.

En las primeras versiones, esta responsabilidad pertenece principalmente a la biblioteca de Bogde. Posteriormente la asumirá nuestro driver propio.

El driver debe conocer detalles como:

- Qué pines se utilizan para `DOUT` y `SCK`.
- Qué nivel de `DOUT` indica que existe una conversión disponible.
- Cómo generar los pulsos de reloj.
- Cuándo leer cada bit.
- Cómo construir el valor de 24 bits.
- Cómo extender correctamente el signo.
- Cómo seleccionar el canal y la ganancia siguientes.
- Qué restricciones temporales tiene el HX711.
- Cómo ponerlo en reposo o reactivarlo, si utilizamos esas funciones.

Su interfaz podría ofrecer operaciones conceptuales como:

```cpp
hx711_init();
hx711_is_ready();
hx711_read_raw();
```

La palabra `raw` es importante. El driver entrega una lectura bruta.

No debería aplicar conceptos propios de una báscula concreta como:

- Tara del recipiente.
- Gramos.
- Factor de calibración.
- Nivel bajo o alto.
- Masa utilizada durante la calibración.
- Umbrales de la aplicación.

El driver conoce el dispositivo electrónico. No conoce el significado final de la medida.

### 4.8 `scale`: de las cuentas a una masa útil

El módulo `scale` se encuentra por encima del driver del HX711.

Su responsabilidad es transformar las lecturas del convertidor en una medida útil para la aplicación.

Puede encargarse de:

- Obtener una o varias lecturas brutas.
- Calcular promedios.
- Mantener el offset de tara.
- Mantener el factor de calibración.
- Calcular la lectura neta.
- Convertir cuentas en gramos.
- Actualizar el factor en tiempo de ejecución.
- Entregar la masa resultante.
- Comprobar que los parámetros utilizados sean razonables.

La transformación principal es:

```text
lectura bruta
→ resta de la tara
→ lectura neta
→ división por el factor
→ masa
```

Conceptualmente:

```text
lectura neta = lectura bruta − offset de tara

masa = lectura neta / factor de calibración
```

El módulo puede ofrecer funciones parecidas a:

```cpp
scale_init();
scale_is_ready();
scale_read_raw();
scale_read_mass();
scale_tare();
scale_set_calibration_factor();
scale_get_calibration_factor();
```

Los nombres exactos dependen de cada versión, pero la frontera conceptual es la misma.

`scale` sí debe conocer:

- El offset de tara.
- El factor de calibración.
- La relación entre cuentas y gramos.
- El mecanismo necesario para obtener lecturas estables.

No debería conocer:

- Qué LED representa `LOW`.
- Cuándo inicia el usuario una calibración.
- Qué comando serie se utiliza para cancelar.
- Qué estado de nivel corresponde a una masa.
- Cómo se codifican los datos en EEPROM, salvo que todavía no hayamos separado esa responsabilidad.

### 4.9 Diferencia entre driver y módulo de báscula

Puede parecer que el driver del HX711 y `scale` hacen lo mismo, pero trabajan a niveles diferentes.

| Driver HX711             | Módulo `scale`                    |
| ------------------------ | --------------------------------- |
| Conoce pulsos y bits     | Conoce tara y calibración         |
| Entrega cuentas brutas   | Entrega una masa                  |
| Depende del HX711        | Representa el concepto de báscula |
| Trabaja con el protocolo | Trabaja con unidades físicas      |
| No conoce gramos         | Convierte cuentas en gramos       |

Esta separación será especialmente útil cuando sustituyamos la biblioteca de Bogde por un driver propio.

La parte superior del firmware debería poder continuar solicitando una masa de la misma forma:

```text
app → scale → masa
```

El cambio principal queda por debajo:

```text
Antes:
scale → biblioteca de Bogde → HX711

Después:
scale → driver propio → HX711
```

De esa forma, aprender e implementar el protocolo del HX711 no obliga a reescribir la lógica de nivel, los pulsadores o la aplicación completa.

### 4.10 `button`: de un nivel eléctrico a un evento

El microcontrolador no recibe directamente el concepto de “pulsación”. Solamente observa un nivel eléctrico:

```text
HIGH
```

o:

```text
LOW
```

Como utilizamos la resistencia `pull-up` interna:

```text
HIGH → pulsador liberado
LOW  → pulsador pulsado
```

Además, los contactos mecánicos producen rebotes. Una transición física puede generar temporalmente algo parecido a:

```text
HIGH
LOW
HIGH
LOW
LOW
HIGH
LOW
```

aunque el usuario solamente haya pulsado una vez.

El módulo `button` transforma esta señal eléctrica en información más útil:

```text
nivel instantáneo
→ antirrebote
→ estado estable
→ detección de transición
→ evento de pulsación
```

Para conseguirlo, normalmente necesita recordar:

- La lectura instantánea anterior.
- El estado estable actual.
- Cuándo cambió por última vez la lectura.
- Si ha transcurrido el tiempo de antirrebote.
- Si una pulsación ya fue comunicada a la aplicación.

La diferencia entre estado y evento es importante.

Un estado puede permanecer verdadero durante mucho tiempo:

```text
el botón está pulsado
```

Un evento representa algo que acaba de ocurrir:

```text
el botón acaba de ser pulsado
```

Si la aplicación comprobase solamente el estado dentro de un bucle rápido:

```cpp
if (button_is_pressed())
{
    perform_tare();
}
```

podría ejecutar la tara muchas veces mientras el usuario mantiene pulsado el botón.

En cambio, una función orientada a eventos puede indicar la pulsación una sola vez:

```cpp
if (button_was_pressed())
{
    perform_tare();
}
```

Aunque el botón continúe físicamente pulsado, el evento no vuelve a generarse hasta que se libere y se produzca una nueva pulsación válida.

### 4.11 El botón no decide su función

El mismo módulo `button` puede utilizarse para diferentes pulsadores:

- Tara.
- Calibración.
- Cancelación.
- Confirmación.
- Menú.
- Modo de servicio.

El algoritmo de antirrebote no cambia por el significado del botón.

Podríamos tener dos objetos o estructuras configurados con pines diferentes:

```text
tare_button
calibration_button
```

Ambos utilizan la misma lógica genérica, pero la aplicación interpreta sus eventos de manera distinta.

Por ejemplo:

```text
pulsación de tare_button durante funcionamiento normal
→ realizar tara
```

Pero durante una calibración podría significar:

```text
pulsación de tare_button durante calibración
→ cancelar la calibración
```

El módulo del botón solamente comunica el evento. `app`, que conoce el modo actual, decide qué significa.

### 4.12 `level_indicator`: de la masa al estado de nivel

El módulo `level_indicator` recibe una masa y determina un estado lógico:

```text
VERY_LOW
LOW
MEDIUM
HIGH
```

Para ello conoce:

- Los umbrales configurados.
- La histéresis.
- El estado anterior.
- Las reglas para subir o bajar de nivel.

No debería necesitar conocer:

- La lectura bruta del HX711.
- El offset de tara.
- El factor de calibración.
- El protocolo digital del convertidor.
- El estado eléctrico de los pulsadores.
- El formato de la EEPROM.

Su entrada conceptual es:

```text
masa en gramos
```

Su salida conceptual es:

```text
estado de nivel
```

La histéresis obliga a conservar el estado anterior. Por tanto, el módulo no es una función puramente instantánea que observa una masa y olvida todo lo demás.

Debe recordar algo como:

```text
estado actual = MEDIUM
```

y utilizar esa información para decidir cuándo permite una transición.

Por ejemplo:

```text
si estamos en LOW:
    pasar a MEDIUM al alcanzar 1 000 g

si estamos en MEDIUM:
    volver a LOW al bajar de 980 g
```

Una masa de `990 g` no contiene información suficiente para decidir por sí sola. También necesitamos saber de qué estado venimos.

### 4.13 Estado lógico frente a representación visual

El estado lógico y el LED encendido no son exactamente la misma cosa.

El estado lógico puede ser:

```text
VERY_LOW
```

Su representación visual puede ser:

```text
hacer parpadear el LED bajo
```

Esta separación permite cambiar la forma de señalización sin modificar las reglas de nivel.

Por ejemplo, en el futuro podríamos sustituir los LED pequeños por una torre de señalización de 24 V:

| Estado lógico | Señalización actual  | Posible señalización futura   |
| ------------- | -------------------- | ----------------------------- |
| `VERY_LOW`    | LED bajo parpadeando | Luz roja de torre parpadeando |
| `LOW`         | LED bajo fijo        | Luz roja fija                 |
| `MEDIUM`      | LED medio fijo       | Luz ámbar                     |
| `HIGH`        | LED alto fijo        | Luz verde                     |

La lógica que decide `LOW`, `MEDIUM` o `HIGH` puede mantenerse. Lo que cambia es la capa que transforma ese estado en una salida física.

### 4.14 El módulo de LED

Al principio, el control de los LED puede estar incluido dentro del indicador de nivel. Esto resulta suficiente mientras los LED solamente representen el nivel.

El problema aparece cuando también queremos utilizarlos para:

- Indicar una tara.
- Mostrar las etapas de calibración.
- Avisar de una calibración correcta.
- Avisar de un error.
- Indicar que el sistema necesita una acción del usuario.
- Mostrar un patrón temporal.

Entonces los LED dejan de pertenecer exclusivamente al indicador de nivel. Se convierten en un recurso compartido.

Un módulo de LED puede encargarse de:

- Configurar los pines como salidas.
- Encender o apagar cada LED.
- Mantener un patrón.
- Actualizar parpadeos sin bloquear.
- Finalizar una señalización temporal.
- Restaurar posteriormente la indicación normal.

Puede recibir órdenes conceptuales como:

```text
mostrar nivel MEDIUM
mostrar tara en curso
mostrar éxito
mostrar error
apagar todos
```

El módulo sabe cómo producir físicamente los patrones, pero la aplicación decide cuál debe mostrarse.

### 4.15 Quién tiene el control de los LED

Cuando varias funciones quieren utilizar los mismos LED, necesitamos definir una prioridad.

Supongamos que el nivel actual es `LOW`, pero el usuario inicia una calibración.

Tenemos dos peticiones:

```text
indicador de nivel:
mostrar LOW
```

y:

```text
calibración:
mostrar espera de masa conocida
```

No podemos mostrar ambos comportamientos de forma independiente sobre los mismos LED. La aplicación debe decidir cuál domina.

Una política razonable puede ser:

```text
1. Señalización de error
2. Procedimiento de calibración o tara
3. Indicación normal de nivel
```

Durante una operación especial, la señalización normal queda temporalmente suspendida. Cuando termina la operación, la aplicación vuelve a mostrar el nivel.

Esto demuestra por qué conviene que exista un coordinador. Si cada módulo escribiese directamente sobre los pines sin conocer a los demás, podrían sobrescribirse continuamente:

```text
level_indicator enciende un LED
→ calibration lo apaga
→ level_indicator vuelve a encenderlo
→ calibration vuelve a apagarlo
```

El resultado sería impredecible o visualmente incoherente.

### 4.16 La calibración como procedimiento

Una tara puede ser una operación relativamente breve. Una calibración completa necesita varias etapas.

De forma conceptual:

```text
reposo
→ iniciar calibración
→ realizar tara
→ esperar masa conocida
→ capturar lecturas
→ calcular factor
→ validar resultado
→ guardar parámetros
→ indicar éxito o error
→ volver al funcionamiento normal
```

No podemos tratar todo el procedimiento como una única acción instantánea porque entre algunas etapas debemos esperar al usuario o al hardware.

Por ejemplo:

- Esperar a que el usuario retire la carga.
- Esperar una pulsación de confirmación.
- Esperar a que coloque la masa conocida.
- Esperar nuevas conversiones del HX711.
- Permitir que cancele la operación.
- Mostrar una indicación durante cierto tiempo.

Por eso utilizamos una máquina de estados.

Cada estado representa la etapa actual:

```text
IDLE
WAITING_FOR_EMPTY_SCALE
TARING
WAITING_FOR_KNOWN_MASS
MEASURING_KNOWN_MASS
SAVING
SUCCESS
ERROR
CANCELLED
```

Los nombres reales pueden ser diferentes. Lo importante es que el firmware recuerda en qué parte del procedimiento se encuentra.

En cada iteración del bucle, la aplicación pregunta:

```text
¿En qué estado estamos?
¿Qué eventos han ocurrido?
¿Se cumplen las condiciones para avanzar?
```

### 4.17 Por qué la calibración no debe bloquear el programa

Una implementación bloqueante podría intentar ejecutar toda la calibración dentro de una función:

```cpp
start_calibration();
wait_for_button();
perform_tare();
wait_for_known_mass();
calculate_factor();
save_to_eeprom();
```

El problema es que funciones como `wait_for_button()` podrían detener el programa durante un tiempo indeterminado.

Mientras espera, el sistema podría dejar de:

- Actualizar los LED.
- Procesar la cancelación.
- Leer otros botones.
- Atender la consola serie.
- Comprobar errores.
- Ejecutar tareas periódicas.

Una máquina de estados permite repartir el procedimiento entre muchas iteraciones:

```text
iteración 1:
comprobar el estado actual

iteración 2:
actualizar botones y LED

iteración 3:
comprobar si llegó una lectura

iteración 4:
detectar una confirmación

iteración 5:
cambiar al estado siguiente
```

Cada iteración realiza una cantidad pequeña de trabajo y devuelve el control al bucle principal.

Esto se conoce como funcionamiento no bloqueante.

### 4.18 Responsabilidad del almacenamiento en EEPROM

La EEPROM conserva información aunque se apague la alimentación.

El firmware puede utilizarla para guardar:

- Offset de tara.
- Factor de calibración.
- Identificador o firma del formato.
- Versión de los datos.
- Información de validación.

La responsabilidad del almacenamiento no consiste solamente en leer y escribir direcciones.

También debe responder preguntas como:

- ¿Los datos guardados pertenecen realmente a nuestra aplicación?
- ¿Tienen el formato esperado?
- ¿El factor recuperado es válido?
- ¿La escritura terminó correctamente?
- ¿Qué hacemos si la EEPROM está vacía?
- ¿Qué hacemos si contiene datos de una versión anterior?
- ¿Debemos evitar escrituras innecesarias?

Una representación conceptual podría contener:

```cpp
struct CalibrationData
{
    uint32_t magic;
    int32_t offset;
    float factor;
    uint16_t version;
};
```

El campo `magic` no hace que los datos sean infalibles. Sirve para reducir la posibilidad de interpretar bytes aleatorios como una calibración válida.

La lógica de almacenamiento debería ofrecer operaciones parecidas a:

```text
cargar calibración
validar calibración
guardar calibración
```

La aplicación decide cuándo guardar. El módulo de almacenamiento sabe cómo hacerlo.

No conviene escribir continuamente la EEPROM dentro del bucle principal. Tiene un número limitado de ciclos de escritura y solo necesitamos actualizarla cuando cambian realmente los datos persistentes.

### 4.19 Parámetros en SRAM y parámetros persistentes

No todos los datos necesitan guardarse en EEPROM.

Podemos distinguir:

| Tipo de dato            | Ejemplo                   | ¿Debe sobrevivir al apagado?       |
| ----------------------- | ------------------------- | ---------------------------------- |
| Configuración constante | Pin del LED bajo          | Ya forma parte del firmware        |
| Estado temporal         | LED actualmente encendido | No                                 |
| Estado del antirrebote  | Última lectura del botón  | No                                 |
| Estado de calibración   | Esperando masa conocida   | Normalmente no                     |
| Última masa medida      | `1 498 g`                 | No                                 |
| Factor de calibración   | `45.589332 cuentas/g`     | Sí                                 |
| Offset persistente      | Lectura considerada cero  | Depende del comportamiento elegido |

Cuando el microcontrolador se reinicia:

- La configuración compilada vuelve a estar disponible desde la memoria de programa.
- Las variables de SRAM se inicializan de nuevo.
- La EEPROM conserva sus bytes.
- El firmware debe reconstruir un estado de ejecución coherente.

Conservar un valor no significa necesariamente que siempre sea seguro utilizarlo. Por ejemplo, un offset de tara guardado podría dejar de representar el cero real si alguien cambia el recipiente mientras el equipo está apagado.

La persistencia y la política de arranque son responsabilidades relacionadas, pero no idénticas:

```text
almacenamiento:
¿qué valor estaba guardado?

aplicación:
¿es apropiado utilizarlo ahora?
```

### 4.20 La consola serie

Durante el desarrollo, la consola serie permite:

- Mostrar lecturas.
- Consultar estados.
- Iniciar operaciones.
- Confirmar etapas.
- Cancelar procedimientos.
- Diagnosticar errores.
- Observar valores de calibración.

Podemos diferenciar tres responsabilidades:

```text
recepción:
obtener caracteres desde USART

interpretación:
convertir caracteres en comandos

aplicación:
decidir qué significa el comando en el estado actual
```

Por ejemplo, recibir el carácter `c` no realiza físicamente una calibración. Solamente genera una petición conceptual:

```text
comando recibido = iniciar calibración
```

La aplicación comprueba después:

- Si el comando es válido.
- Si el sistema puede calibrarse en ese momento.
- A qué estado debe pasar.
- Qué indicación debe mostrar.

En las primeras versiones es razonable que estas responsabilidades aparezcan juntas. Más adelante podrían separarse si la consola crece o si queremos sustituirla por otra interfaz.

### 4.21 Flujo de datos y flujo de control

Dentro del firmware circulan dos clases de información especialmente importantes.

El flujo de datos transporta medidas y resultados:

```text
HX711
→ lectura bruta
→ lectura neta
→ masa
→ estado de nivel
→ patrón visual
```

El flujo de control transporta eventos y órdenes:

```text
pulsador
→ evento de pulsación
→ decisión de la aplicación
→ iniciar tara
```

Otro ejemplo:

```text
comando serie
→ petición de calibración
→ cambio de modo
→ señalización de calibración
```

Ambos flujos pueden encontrarse.

Por ejemplo, durante una calibración:

1. Un evento de control inicia el procedimiento.
2. El procedimiento solicita datos de medida.
3. Los datos permiten calcular un factor.
4. El resultado provoca otro cambio de estado.
5. La aplicación solicita una nueva salida visual.

Distinguir datos de control ayuda a comprender qué representa cada variable.

Una variable como:

```cpp
float mass_grams;
```

transporta un dato.

Una variable como:

```cpp
bool tare_requested;
```

representa una petición o evento.

Una variable como:

```cpp
CalibrationState calibration_state;
```

representa el estado de un procedimiento.

### 4.22 Estado local y estado global de la aplicación

Cada módulo puede necesitar recordar información.

El botón recuerda:

- Su lectura anterior.
- Su estado estable.
- El instante del último cambio.

El indicador de nivel recuerda:

- El nivel anterior.
- La dirección desde la que se aproxima a un umbral.

El sistema de LED recuerda:

- El patrón activo.
- Si un LED está encendido.
- El instante de la última conmutación.

La calibración recuerda:

- La etapa actual.
- Las lecturas acumuladas.
- Si el usuario ha confirmado.
- Si ocurrió un error.

La aplicación recuerda:

- El modo general del sistema.
- Qué operación posee temporalmente los LED.
- Qué acciones deben estar permitidas.

No todo este estado debe almacenarse en una única estructura global.

Siempre que sea posible, cada módulo debe conservar internamente el estado que necesita para cumplir su responsabilidad.

Esto evita que cualquier parte del programa pueda modificar accidentalmente cualquier variable.

### 4.23 Interfaces entre módulos

Un módulo suele dividirse entre una interfaz y una implementación.

En C y C++ es habitual utilizar:

```text
archivo .h   → interfaz pública
archivo .cpp → implementación
```

El archivo de cabecera declara qué operaciones puede solicitar el resto del programa.

Por ejemplo:

```cpp
void button_init(Button* button, uint8_t pin);
void button_update(Button* button, uint32_t now_ms);
bool button_was_pressed(Button* button);
```

El resto del firmware puede utilizar el botón sin conocer exactamente cómo se implementa el antirrebote.

El archivo `.cpp` contiene los detalles:

- Cómo se lee el pin.
- Cómo se comparan los tiempos.
- Cómo se actualiza el estado.
- Cómo se genera el evento.

La interfaz actúa como un contrato:

```text
si inicializas y actualizas correctamente el botón,
puedes consultar si se produjo una pulsación válida
```

Una buena interfaz expone lo que los demás módulos necesitan y oculta los detalles que no deberían manipular.

### 4.24 Ocultar información

Supongamos que el módulo de la báscula almacena internamente:

```cpp
static long tare_offset;
static float calibration_factor;
```

Si esas variables solamente son necesarias dentro de `scale.cpp`, no hay razón para permitir que cualquier archivo las modifique directamente.

En lugar de escribir:

```cpp
calibration_factor = new_value;
```

desde cualquier parte, podemos utilizar:

```cpp
scale_set_calibration_factor(new_value);
```

La función puede:

- Comprobar que el factor no sea cero.
- Rechazar valores no finitos.
- Mantener invariantes internas.
- Facilitar cambios futuros.
- Permitir realizar pruebas más controladas.

Ocultar información no pretende complicar el acceso. Pretende evitar dependencias innecesarias y modificaciones que el módulo no puede controlar.

### 4.25 Dependencias entre módulos

Una dependencia aparece cuando una parte del programa necesita conocer o utilizar otra.

En este proyecto, una dirección razonable es:

```text
main
└── app
    ├── scale
    │   └── HX711
    ├── button
    ├── level_indicator
    ├── leds
    └── calibration_storage
```

Esto no significa que todos esos archivos tengan que existir desde la primera versión. Representa la dirección conceptual de las dependencias.

Las capas superiores conocen objetivos más generales:

```text
aplicación
nivel
masa
```

Las capas inferiores conocen detalles más concretos:

```text
pines
bits
pulsos
registros
bytes de EEPROM
```

Conviene evitar dependencias en la dirección contraria.

Por ejemplo, el driver del HX711 no debería incluir `app.h` para comunicar directamente un error a toda la aplicación. Puede devolver un resultado:

```text
lectura disponible
lectura no disponible
error
```

y permitir que la capa superior decida qué hacer.

### 4.26 Un módulo no debe saltarse las fronteras

Imaginemos que `level_indicator` recibe directamente una lectura bruta y hace esto:

```text
si cuentas > 50 000:
    encender LED alto
```

Esto mezcla varias responsabilidades:

- Las cuentas dependen de la tara.
- También dependen del factor de calibración.
- El signo puede cambiar según el cableado.
- Los umbrales dejan de estar expresados en una unidad física.
- El módulo de nivel pasa a depender del HX711 y del montaje concreto.

Una frontera más limpia es:

```text
scale entrega gramos
→ level_indicator decide el estado
```

Otro ejemplo incorrecto sería que el módulo del botón guardase directamente una nueva tara en EEPROM. El botón no debería conocer:

- Qué valor se considera una tara.
- Cuándo es seguro guardarla.
- Qué formato utiliza la EEPROM.
- Si el sistema está en calibración.

Debe limitarse a comunicar la pulsación.

### 4.27 Orden de actualización dentro del bucle

En cada vuelta del bucle principal, la aplicación actualiza las diferentes partes del sistema.

De forma simplificada:

```cpp
void app_update()
{
    update_time();
    update_buttons();
    process_serial_commands();
    update_calibration();
    update_measurement();
    update_level();
    update_leds();
}
```

El orden puede importar.

Por ejemplo:

1. Primero actualizamos los botones.
2. Después comprobamos si apareció un evento.
3. El evento puede iniciar una tara o una calibración.
4. Según el modo resultante, decidimos si procesar normalmente la medida.
5. Finalmente actualizamos la señalización.

No todas las tareas tienen que realizar una acción visible en todas las iteraciones.

La mayoría simplemente comprueba si tiene algo pendiente:

```text
¿ha cambiado el botón?
¿ha llegado una conversión?
¿ha vencido un temporizador?
¿ha llegado un carácter?
¿debe cambiar el LED?
```

Si la respuesta es no, la función termina rápidamente y la aplicación continúa.

### 4.28 El superloop cooperativo

Este diseño se denomina frecuentemente `superloop`.

Su estructura básica es:

```cpp
int main(void)
{
    initialize_everything();

    while (true)
    {
        update_everything();
    }
}
```

No utilizamos un sistema operativo que ejecute varios hilos. Los módulos colaboran devolviendo el control con rapidez.

Por eso hablamos de funcionamiento cooperativo:

- `button_update()` hace su trabajo y termina.
- `scale_update()` hace su trabajo y termina.
- `calibration_update()` hace su trabajo y termina.
- `leds_update()` hace su trabajo y termina.

Si una de estas funciones se queda esperando durante mucho tiempo, perjudica a todas las demás.

Por ejemplo:

```cpp
delay(5000);
```

detiene el flujo normal durante cinco segundos. Durante ese tiempo, salvo que intervengan interrupciones, la aplicación no puede actualizar sus demás tareas.

Por eso preferimos comparar tiempos:

```text
tiempo actual − tiempo inicial >= intervalo
```

La función comprueba la condición y devuelve el control mientras todavía no se ha cumplido.

### 4.29 Responsabilidad de las interrupciones

En versiones bare-metal necesitaremos configurar directamente periféricos e interrupciones del ATmega328P.

Sin embargo, una interrupción no debería asumir automáticamente toda la lógica de la aplicación.

Una rutina de interrupción suele ser más segura cuando:

- Es corta.
- Realiza el mínimo trabajo necesario.
- Captura un dato o actualiza una marca.
- Devuelve rápidamente el control.
- Evita operaciones lentas o complejas.

Por ejemplo, una interrupción de temporizador podría mantener una base de tiempo. La aplicación utilizaría después esa información para actualizar botones y LED.

La interrupción no necesita decidir directamente:

```text
estamos en VERY_LOW y toca cambiar el LED
```

Puede limitarse a proporcionar el tiempo necesario para que el módulo correspondiente tome esa decisión fuera de la interrupción.

### 4.30 Tratamiento de errores

Cada módulo puede detectar errores propios de su responsabilidad.

El driver del HX711 puede detectar:

- Que no aparece una conversión.
- Un tiempo de espera excesivo.
- Una lectura fuera del rango representable esperado.

`scale` puede detectar:

- Un factor igual a cero.
- Un resultado no finito.
- Parámetros de calibración inválidos.
- Una lectura incoherente.

El almacenamiento puede detectar:

- Una firma incorrecta.
- Una versión desconocida.
- Datos incompletos o inválidos.

La aplicación decide la reacción general:

- Continuar con un valor predeterminado.
- Solicitar una calibración.
- Mostrar un error.
- Impedir el funcionamiento normal.
- Reintentar una operación.
- Informar mediante la consola.

Esta división evita que un módulo de bajo nivel tenga que conocer toda la política del producto.

Podemos resumirlo así:

```text
módulo:
detecta y comunica el problema

aplicación:
decide la reacción del sistema
```

### 4.31 Separación y pruebas

Una responsabilidad bien delimitada resulta más fácil de probar.

Por ejemplo, podemos probar la histéresis sin conectar una célula real:

```text
entrada: 950 g
estado esperado: LOW

entrada: 1 005 g
estado esperado: MEDIUM

entrada: 990 g
estado esperado: MEDIUM

entrada: 970 g
estado esperado: LOW
```

Estamos proporcionando masas directamente al módulo de nivel. No necesitamos que el HX711 produzca esas lecturas.

También podemos probar un botón simulando una secuencia de niveles:

```text
HIGH
LOW
HIGH
LOW
LOW estable
```

y comprobar que solamente se genera una pulsación.

De forma parecida, podemos probar:

- El cálculo de la lectura neta.
- La conversión de cuentas a gramos.
- La validación de un factor.
- Las transiciones de la calibración.
- El comportamiento ante datos de EEPROM inválidos.

Las pruebas no demuestran por sí solas que el sistema físico completo funcione. No pueden detectar una célula mal montada o un cable suelto si esos elementos no participan en la prueba.

Pero permiten comprobar cada responsabilidad de forma controlada.

### 4.32 Separación y cambio de hardware

Una de las ventajas más importantes de esta arquitectura aparecerá cuando cambiemos partes del hardware.

Supongamos que sustituimos el HX711 por un ADS1232 o un NAU7802.

Cambiarán:

- El protocolo de comunicación.
- La inicialización.
- Los registros, si el dispositivo los tiene.
- La forma de detectar nuevas conversiones.
- El formato de las lecturas.
- Posiblemente la ganancia y la velocidad.

Sin embargo, pueden mantenerse los conceptos superiores:

```text
lectura
→ tara
→ calibración
→ masa en gramos
→ nivel
→ LED
```

No significa que la sustitución sea completamente automática. Tendremos que adaptar y validar la capa de medida. Pero la lógica de botones, estados de nivel, histéresis y señalización no debería depender de los registros concretos del convertidor.

Lo mismo ocurre cuando pasemos del framework Arduino a AVR directo.

Cambiarán implementaciones como:

```text
digitalRead()
digitalWrite()
millis()
Serial
EEPROM
```

por versiones construidas sobre:

```text
registros GPIO
temporizadores
USART
registros o funciones de AVR-LibC
```

Las responsabilidades superiores pueden conservarse si sus interfaces están bien diseñadas.

### 4.33 Separación no significa diseñar todo por adelantado

La primera versión monolítica del proyecto tenía utilidad.

Permitía comprobar rápidamente:

- Que la célula funcionaba.
- Que el HX711 entregaba lecturas.
- Que el factor producía valores razonables.
- Que los LED respondían.
- Que la idea general del producto era viable.

Habría sido posible intentar diseñar desde el primer día una arquitectura completa con muchos módulos, máquinas de estados y abstracciones. Pero todavía no conocíamos con suficiente precisión todas las necesidades reales.

La evolución utilizada en el proyecto permite aprender dos cosas:

1. Cómo construir una versión mínima funcional.
2. Cómo reconocer responsabilidades y refactorizarla.

Esta segunda parte es especialmente valiosa. Separar código existente obliga a comprender:

- Qué datos utiliza cada función.
- Qué módulos dependen de otros.
- Qué estado debe conservarse.
- Qué interfaz necesita cada responsabilidad.
- Qué comportamiento debe permanecer exactamente igual.

Por tanto, la versión monolítica no fue código desperdiciado. Fue una etapa funcional y una referencia para la refactorización.

### 4.34 Cuándo una separación es útil

Una separación suele resultar útil cuando:

- Un grupo de funciones trabaja sobre los mismos datos.
- El código tiene una razón de cambio claramente diferente.
- Podemos describir su responsabilidad con una frase sencilla.
- Queremos probarlo de forma independiente.
- Queremos sustituir su implementación.
- Los detalles internos no deberían ser conocidos por el resto.
- Varias partes de la aplicación necesitan reutilizarlo.

Por ejemplo:

```text
button:
interpretar correctamente un pulsador físico
```

es una responsabilidad clara.

En cambio, crear un módulo denominado:

```text
utils
```

y colocar dentro funciones sin relación puede ocultar las responsabilidades en lugar de aclararlas.

Tampoco necesitamos crear una abstracción genérica para algo que solo existe una vez y todavía es extremadamente sencillo. La arquitectura debe servir al proyecto, no convertirse en el objetivo principal.

### 4.35 Ejemplo completo de colaboración

Supongamos que el sistema está en funcionamiento normal y el usuario coloca contenido en el recipiente.

Una iteración puede ocurrir así:

1. `app` actualiza los pulsadores.
2. `button` informa de que no hay pulsaciones nuevas.
3. `app` consulta si existe una lectura disponible.
4. `scale` utiliza el HX711 para obtener la lectura.
5. `scale` resta la tara y aplica el factor.
6. `scale` entrega una masa de `1 500 g`.
7. `app` entrega la masa a `level_indicator`.
8. `level_indicator` aplica umbrales e histéresis.
9. El resultado es `MEDIUM`.
10. `app` solicita representar el nivel normal.
11. El módulo de LED enciende el LED medio.
12. Todos los módulos devuelven el control.
13. Comienza una nueva iteración.

Ahora supongamos que el usuario pulsa el botón de calibración:

1. `button` filtra el rebote.
2. `button` genera un evento de pulsación.
3. `app` recibe el evento.
4. `app` comprueba que puede iniciarse una calibración.
5. Cambia el modo general.
6. La máquina de estados entra en su primera etapa.
7. La señalización de calibración recibe prioridad.
8. La indicación normal de nivel queda temporalmente suspendida.
9. Las iteraciones siguientes hacen avanzar el procedimiento.
10. Al terminar, se valida el nuevo factor.
11. El almacenamiento guarda los parámetros.
12. Se muestra éxito o error.
13. La aplicación vuelve al funcionamiento normal.
14. Los LED vuelven a representar el nivel.

Ningún módulo realiza por sí solo todo el procedimiento. El comportamiento aparece mediante su colaboración.

### 4.36 Resumen de las fronteras

Podemos resumir las principales fronteras así:

| Frontera                        | Información entregada                |
| ------------------------------- | ------------------------------------ |
| HX711 a driver                  | Bits de una conversión               |
| Driver a `scale`                | Lectura bruta con signo              |
| `scale` a `app`                 | Masa calibrada o estado de la medida |
| `button` a `app`                | Eventos de pulsación                 |
| `app` a calibración             | Eventos y órdenes                    |
| Calibración a almacenamiento    | Parámetros que deben guardarse       |
| `app` a `level_indicator`       | Masa actual                          |
| `level_indicator` a `app` o LED | Estado lógico de nivel               |
| `app` a módulo de LED           | Patrón que debe mostrarse            |
| Módulo de LED a hardware        | Niveles eléctricos en los pines      |

La idea fundamental de la separación de responsabilidades puede expresarse así:

```text
cada módulo debe conocer lo suficiente para realizar bien su tarea,
pero no todos los detalles del sistema completo
```

El resultado sigue siendo un único firmware ejecutado por un único ATmega328P. La separación existe en la organización lógica del programa, no porque cada módulo se ejecute en un procesador diferente.

Esta organización permitirá estudiar cada parte por separado y, posteriormente, sustituir progresivamente Arduino y la biblioteca de Bogde por nuestras propias capas sin perder de vista el funcionamiento completo del producto.

### 4.37 Comprobación del apartado

Deberíamos poder explicar:

1. Qué es una responsabilidad y cómo se reconoce.
2. Por qué separar módulos no significa que dejen de colaborar.
3. La diferencia entre `main`, `app`, driver, HAL y lógica de producto.
4. Por qué `scale` no debe decidir qué LED se enciende.
5. Por qué `button` detecta eventos, pero no decide su significado.
6. Qué diferencia existe entre flujo de datos y flujo de control.
7. Cómo funciona un superloop cooperativo.
8. Qué clase de trabajo corresponde a una interrupción y qué clase debe permanecer fuera.
9. Cómo una interfaz permite sustituir una implementación.
10. Por qué una buena separación facilita las pruebas y el cambio de hardware.

## 5. Evolución del proyecto

El firmware actual no apareció completamente formado desde el primer día. Se construyó mediante una sucesión de versiones, ramas y refactorizaciones.

Cada etapa respondió a una necesidad diferente:

- Primero había que comprobar que el sistema físico funcionaba.
- Después hubo que organizar el código.
- Más adelante fue necesario calibrar sin recompilar.
- Luego se sustituyó la biblioteca del HX711.
- A continuación se creó una capa de abstracción de hardware.
- Después se añadieron pruebas ejecutables en el ordenador.
- Finalmente se sustituyó progresivamente el framework Arduino por acceso directo al ATmega328P.
- Tras alcanzar una versión estable, apareció un problema real de arranque que dio lugar a `v1.1-safe-startup-tare`.

La evolución puede resumirse así:

```text
probar la idea
→ organizar el firmware
→ añadir funciones de producto
→ controlar el HX711 directamente
→ separar el hardware
→ automatizar las pruebas
→ sustituir Arduino por AVR directo
→ corregir el comportamiento ante cortes de alimentación
```

### 5.1 Commit, rama, tag y versión

Antes de estudiar la cronología conviene distinguir varios conceptos de Git.

Un commit representa un cambio concreto guardado en el historial:

```text
Añadir antirrebote al pulsador
```

Una rama representa una línea de trabajo que puede contener varios commits:

```text
feature/persistent-calibration
```

Un tag identifica permanentemente un commit importante:

```text
v0.3-persistent-calibration
```

`main` representa la línea principal integrada del proyecto.

El flujo habitual ha sido:

```text
main
→ crear rama
→ realizar varios commits
→ probar el resultado
→ fusionar la rama en main
→ crear un tag
```

Por ejemplo:

```text
main en v0.2
→ feature/persistent-calibration
→ varios commits de implementación
→ validación
→ merge en main
→ tag v0.3-persistent-calibration
```

La rama puede continuar moviéndose mientras trabajamos. El tag no se mueve: identifica exactamente la versión que quedó validada.

### 5.2 La primera versión no pretendía ser la definitiva

Al comenzar el proyecto todavía había muchas incógnitas:

- Si la célula de carga funcionaría correctamente.
- Si el HX711 entregaría lecturas razonables.
- Qué factor de calibración necesitaríamos.
- Qué estabilidad tendría el montaje.
- Cómo responderían los LED.
- Qué umbrales resultarían apropiados.
- Qué comportamiento necesitaría realmente el producto.

En esa situación, la prioridad no era diseñar una arquitectura perfecta. La prioridad era reducir el riesgo principal:

```text
¿es viable construir el indicador de nivel?
```

Por eso la primera versión reunió una cantidad considerable de lógica en pocos archivos.

Aquello permitió probar rápidamente el recorrido completo:

```text
célula de carga
→ HX711
→ lectura
→ calibración
→ masa
→ estado de nivel
→ LED
```

Esta versión monolítica no fue un error. Fue una herramienta para descubrir el problema.

### 5.3 El primer commit: preparar el entorno

Antes de medir nada fue necesario preparar la estructura mínima de PlatformIO.

Un proyecto de este tipo necesita, como mínimo:

- Una configuración de placa.
- Un framework o entorno de compilación.
- Un punto de entrada.
- Una carpeta para el código fuente.
- Las dependencias necesarias.
- Un procedimiento para compilar y cargar el firmware.

En la primera etapa utilizamos:

```text
PlatformIO
+ Arduino AVR
+ Arduino Nano con ATmega328P
+ biblioteca HX711 de Bogde
```

PlatformIO era y sigue siendo el sistema encargado de organizar la compilación. Arduino proporcionaba inicialmente el framework:

- `setup()`.
- `loop()`.
- `pinMode()`.
- `digitalRead()`.
- `digitalWrite()`.
- `millis()`.
- `delay()`.
- `Serial`.
- Acceso simplificado a EEPROM.

La biblioteca de Bogde se encargaba del protocolo del HX711.

Esta combinación permitió empezar por el comportamiento del producto sin tener que resolver simultáneamente todos los detalles del microcontrolador y del convertidor.

### 5.4 `v0.1-minimal-functional`: demostrar que el producto funciona

El primer hito funcional quedó identificado con:

```text
v0.1-minimal-functional
```

Su objetivo era demostrar el funcionamiento básico del sistema.

La versión incluía los elementos esenciales:

- Lectura de la célula mediante el HX711.
- Conversión de lecturas a una masa aproximada.
- Tara.
- Factor de calibración.
- Pulsador físico con antirrebote.
- Tres estados principales de nivel.
- Tres LED.
- Umbrales.
- Histéresis.
- Información por el puerto serie.

El flujo general podía expresarse así:

```text
leer masa
→ clasificarla
→ actualizar los LED
→ comprobar el pulsador de tara
→ repetir
```

Gran parte del comportamiento estaba reunido en el mismo archivo. Esto tenía inconvenientes, pero también una ventaja muy importante: era fácil comprobar la idea completa.

La pregunta que resolvió `v0.1` fue:

```text
¿podemos medir el contenido del recipiente y representarlo mediante LED?
```

La respuesta fue sí.

#### Qué se aprendió con `v0.1`

Esta versión confirmó varias cosas:

- La célula de carga producía una señal utilizable.
- El HX711 podía digitalizarla.
- La biblioteca de Bogde funcionaba con el montaje.
- Era posible obtener masas razonables mediante un factor.
- El pulsador podía utilizarse para realizar una tara.
- La histéresis evitaba cambios rápidos entre estados.
- Los tres LED podían representar el nivel.

También reveló el siguiente problema: al crecer el código, todas las responsabilidades empezaban a mezclarse.

### 5.5 El problema del programa monolítico

Cuando una versión mínima empieza a recibir nuevas funciones, el archivo principal tiende a crecer.

En el mismo lugar podían aparecer:

- Pines.
- Configuración.
- Lectura del HX711.
- Conversión a gramos.
- Tara.
- Lectura del pulsador.
- Antirrebote.
- Histéresis.
- Control de LED.
- Impresión por puerto serie.
- Coordinación general.

Aunque cada parte fuese relativamente sencilla, la combinación hacía más difícil responder preguntas como:

- ¿Qué código pertenece al pulsador?
- ¿Dónde se decide el nivel?
- ¿Quién controla los LED?
- ¿Qué cambiaríamos para sustituir el HX711?
- ¿Qué parte podríamos probar por separado?
- ¿Qué variables necesita realmente cada responsabilidad?

Por tanto, el siguiente riesgo ya no era físico. Era estructural:

```text
el producto funciona,
pero el código será difícil de ampliar y estudiar
```

### 5.6 La rama `refactor/separation-of-responsibilities`

Para resolverlo se creó una rama específica:

```text
refactor/separation-of-responsibilities
```

La palabra `refactor` indica que el objetivo principal no era añadir un comportamiento visible, sino reorganizar la implementación conservando el funcionamiento.

La refactorización se dividió en varios commits pequeños. La rama llegó a contener quince commits y terminó extrayendo también la coordinación de la aplicación.

La estructura resultante separó responsabilidades como:

```text
main
app
config
scale
button
level_indicator
```

La evolución conceptual fue:

```text
Antes:

main
└── casi todo el firmware

Después:

main
└── app
    ├── scale
    ├── button
    └── level_indicator
```

`main.cpp` quedó reducido esencialmente a:

```cpp
void setup()
{
    app_init();
}

void loop()
{
    app_update();
}
```

El cambio importante no era la cantidad de líneas. Era la dirección de las dependencias.

`main` ya no necesitaba conocer:

- Cómo funciona la histéresis.
- Cómo se filtra el rebote.
- Cómo se obtiene la masa.
- Qué pines corresponden a cada LED.
- Cómo se mantiene el estado de la aplicación.

### 5.7 `v0.2-structured-bogde`: misma función, mejor estructura

Después de validar y fusionar la refactorización se creó:

```text
v0.2-structured-bogde
```

El término `structured` indica que el firmware ya estaba dividido en responsabilidades.

El término `bogde` recuerda que todavía utilizábamos la biblioteca externa para comunicarnos con el HX711.

Conceptualmente:

```text
v0.1:
producto funcional y monolítico

v0.2:
producto funcional y modular
```

El objetivo no era que el usuario observase una función nueva. El objetivo era permitir que el proyecto continuase creciendo de forma controlada.

La pregunta que resolvió `v0.2` fue:

```text
¿podemos conservar el comportamiento
mientras dividimos el firmware en módulos comprensibles?
```

Esta versión fue especialmente importante porque creó las fronteras que permitirían realizar los cambios posteriores.

Por ejemplo, más adelante pudimos sustituir:

```text
scale → biblioteca de Bogde
```

por:

```text
scale → driver HX711 propio
```

sin reescribir el módulo del pulsador o la lógica de nivel.

### 5.8 Calibrar sin recompilar

En las primeras versiones, modificar el factor de calibración podía requerir:

1. Realizar mediciones manuales.
2. Calcular el nuevo factor.
3. Cambiar una constante del código.
4. Volver a compilar.
5. Volver a cargar el firmware.

Esto puede ser aceptable durante las primeras pruebas, pero no para un dispositivo desplegado.

Un usuario del producto no debería necesitar:

- Abrir Visual Studio Code.
- Modificar C++.
- Ejecutar PlatformIO.
- Conectar un programador.
- Volver a cargar el firmware.

Por tanto, apareció una nueva necesidad:

```text
el sistema debe poder calcular y utilizar
un nuevo factor durante la ejecución
```

El primer cambio fue permitir que `scale` recibiese y actualizase el factor:

```cpp
scale_set_calibration_factor(new_factor);
```

Esto parece una modificación pequeña, pero cambia un concepto importante.

Antes:

```text
factor = propiedad fija del firmware
```

Después:

```text
factor = parámetro modificable del producto
```

### 5.9 La calibración como máquina de estados

Calibrar no es una acción instantánea. Requiere varias etapas:

```text
iniciar
→ retirar la carga
→ realizar tara
→ colocar una masa conocida
→ tomar lecturas
→ calcular el factor
→ validar
→ guardar
→ finalizar
```

Entre estas etapas, el firmware debe esperar:

- Al usuario.
- A una pulsación.
- A un comando serie.
- A una conversión del HX711.
- A que se coloque o retire una masa.

No conviene detener todo el programa dentro de una función de espera. Por eso se introdujo una máquina de estados.

Entre sus estados conceptuales se encontraban:

```text
CALIBRATION_IDLE
CALIBRATION_WAITING_FOR_ZERO
CALIBRATION_WAITING_FOR_MASS
```

La consola serie permitió desarrollar y diagnosticar inicialmente el procedimiento mediante comandos como:

```text
c
q
t
s
x
```

No es necesario memorizar todavía la función concreta de cada carácter. Lo importante es comprender la separación:

```text
carácter recibido
→ comando interpretado
→ evento para la aplicación
→ transición de la calibración
```

La calibración dejó de ser un cálculo aislado y pasó a ser un procedimiento coordinado.

### 5.10 Persistencia en EEPROM

Actualizar el factor solamente en SRAM no era suficiente.

Si apagábamos el Nano:

```text
se pierde la SRAM
→ se pierde el factor calculado
→ vuelve el valor compilado
```

Por eso fue necesario guardar los parámetros en EEPROM.

La EEPROM conserva la información sin alimentación. El firmware podía recuperar al arrancar:

- El factor de calibración.
- El offset asociado.
- Información para reconocer si los datos eran válidos.

La secuencia pasó a ser:

```text
calibrar
→ validar
→ guardar en EEPROM
→ apagar
→ encender
→ recuperar la calibración
```

Esto convirtió la calibración en una característica real del producto.

No bastaba con escribir bytes. También había que evitar utilizar datos aleatorios o inválidos:

```text
leer EEPROM
→ comprobar formato
→ comprobar valores
→ aceptar o utilizar valores predeterminados
```

### 5.11 Optimización de SRAM durante la calibración

La incorporación de la máquina de estados y de numerosos mensajes por puerto serie provocó un problema importante.

Los literales de texto estaban ocupando SRAM. El resultado llegó a ser aproximadamente:

```text
2643 bytes utilizados
2048 bytes disponibles
129,1 % de SRAM
```

Esto no representaba simplemente un uso elevado. Era una compilación inviable para el ATmega328P.

El microcontrolador dispone de diferentes memorias:

- Flash para el programa.
- SRAM para variables durante la ejecución.
- EEPROM para datos persistentes.

Los textos constantes no necesitaban copiarse a la escasa SRAM. Por eso se utilizó `F()`:

```cpp
Serial.println(F("Calibration started"));
```

De esa forma, el literal permanece en memoria flash.

Después del cambio, el uso estático quedó aproximadamente en:

```text
SRAM:   723 / 2048 bytes   → 35,3 %
Flash: 11208 / 30720 bytes → 36,5 %
```

Esta etapa enseñó que en sistemas embebidos no basta con que el algoritmo sea correcto. También debe caber en los recursos reales del microcontrolador.

### 5.12 Interfaz física de calibración

La consola serie era muy útil durante el desarrollo, pero no podía ser la única interfaz del producto.

Se añadió una interacción física para:

- Iniciar la calibración.
- Confirmar etapas.
- Cancelar el procedimiento.
- Realizar el proceso sin conectar un ordenador.

Se incorporó un botón adicional de calibración y se reutilizó de forma contextual el botón de tara.

Esto ilustra la diferencia entre el evento físico y su significado.

El módulo `button` puede informar:

```text
se ha producido una pulsación
```

La aplicación decide:

```text
en funcionamiento normal → realizar tara
durante calibración       → cancelar o confirmar
```

La misma pulsación puede tener significados distintos dependiendo del estado general del producto.

### 5.13 Los LED como recurso compartido

Al principio, los LED solamente representaban el nivel.

Posteriormente también se necesitaron para:

- Indicar una tara.
- Mostrar etapas de calibración.
- Confirmar una calibración correcta.
- Comunicar errores.
- Mostrar una cancelación.
- Recuperar después la indicación normal.

Esto obligó a separar:

```text
estado lógico de nivel
```

de:

```text
representación física mediante LED
```

También fue necesario definir prioridades.

Por ejemplo:

```text
error
→ calibración o tara
→ nivel normal
```

Durante una calibración, la aplicación suspende temporalmente la representación del nivel. Cuando la operación termina, vuelve a mostrarlo.

Esta evolución resolvió un problema de propiedad del recurso:

```text
¿qué parte del firmware controla los LED
cuando varias funciones quieren utilizarlos?
```

### 5.14 `v0.3-persistent-calibration`

El conjunto de cambios relacionados con la calibración quedó integrado en:

```text
v0.3-persistent-calibration
```

Esta etapa añadió o consolidó:

- Factor modificable en ejecución.
- Procedimiento de calibración.
- Máquina de estados.
- Interfaz por consola serie.
- Almacenamiento en EEPROM.
- Validación de parámetros.
- Interacción mediante botones.
- Señalización mediante LED.
- Cancelación del procedimiento.
- Recuperación de los parámetros al arrancar.
- Reducción del consumo de SRAM mediante `F()`.

La pregunta resuelta por `v0.3` fue:

```text
¿puede el dispositivo calibrarse y conservar el resultado
sin modificar ni volver a compilar el firmware?
```

La respuesta pasó a ser sí.

### 5.15 `v0.4-very-low-warning`: una necesidad de producto

Hasta ese momento, el indicador clasificaba la masa principalmente como:

```text
LOW
MEDIUM
HIGH
```

Sin embargo, no era lo mismo tener un nivel bajo que encontrarse en una situación que requería atención inmediata.

Se añadió:

```text
VERY_LOW
```

Su representación visual utilizaba un parpadeo del LED correspondiente, con un periodo configurado de:

```cpp
VERY_LOW_BLINK_PERIOD_MS = 250UL;
```

Esto introdujo una diferencia semántica:

```text
LOW
→ queda poco contenido

VERY_LOW
→ aviso más urgente
```

La histéresis siguió siendo necesaria para evitar transiciones inestables alrededor del nuevo umbral.

Además, el parpadeo debía actualizarse sin bloquear:

```text
comprobar tiempo
→ cambiar LED si corresponde
→ devolver el control
```

No convenía implementar el aviso así:

```cpp
digitalWrite(LED_PIN, HIGH);
delay(250);
digitalWrite(LED_PIN, LOW);
delay(250);
```

porque detendría la aplicación y perjudicaría a botones, consola, calibración y medida.

El nuevo comportamiento se desarrolló en:

```text
feature/very-low-warning
```

y quedó identificado mediante:

```text
v0.4-very-low-warning
```

La pregunta resuelta fue:

```text
¿puede el indicador distinguir un nivel bajo normal
de una situación especialmente crítica?
```

### 5.16 Sustitución de la biblioteca de Bogde

Hasta `v0.4`, la comunicación con el HX711 seguía delegada en la biblioteca de Bogde.

Esto era perfectamente válido para construir el producto, pero uno de los objetivos educativos era comprender el dispositivo y escribir nuestro propio driver.

La biblioteca ocultaba detalles como:

- Detección de una conversión disponible.
- Generación de pulsos en `SCK`.
- Lectura de los 24 bits.
- Reconstrucción del valor.
- Extensión del signo.
- Selección de canal y ganancia.
- Restricciones temporales.
- Promediado de lecturas.

Se creó:

```text
feature/custom-hx711-driver
```

El cambio no debía afectar a la aplicación completa.

La arquitectura permitía conservar:

```text
app → scale → masa
```

y sustituir solamente la parte inferior:

```text
Antes:
scale → Bogde → HX711

Después:
scale → driver propio → HX711
```

El hito `v0.5-custom-hx711-driver` representa este cambio de propiedad:

```text
antes dependíamos de un driver externo
después comprendíamos y controlábamos el protocolo
```

La pregunta resuelta fue:

```text
¿podemos obtener las mismas lecturas
utilizando nuestro propio protocolo para el HX711?
```

### 5.17 Crear una HAL propia

El driver propio todavía podía utilizar funciones de Arduino:

```cpp
pinMode();
digitalRead();
digitalWrite();
delayMicroseconds();
```

Eso significa que habíamos eliminado una dependencia, pero seguíamos acoplados al framework.

Para continuar la transición se creó una HAL:

```text
Hardware Abstraction Layer
```

La aplicación dejó de solicitar directamente una operación de Arduino y empezó a pedir una operación de hardware del proyecto.

Por ejemplo:

```text
Antes:
digitalWrite(pin, HIGH)

Después:
hal_gpio_write(pin, HAL_GPIO_HIGH)
```

La HAL define qué necesita el firmware:

- Configurar una entrada con `pull-up`.
- Configurar una salida.
- Leer un pin.
- Escribir un pin.
- Obtener el tiempo.
- Realizar una espera.
- Utilizar USART.
- Acceder a EEPROM.

Inicialmente, la implementación de la HAL podía seguir llamando internamente a Arduino:

```text
app
→ HAL
→ Arduino
→ hardware
```

Más adelante podía cambiarse por:

```text
app
→ HAL
→ registros AVR
→ hardware
```

El código superior no necesitaba conocer qué implementación estaba activa.

El hito `v0.6-project-hal` consolidó esta frontera.

La pregunta resuelta fue:

```text
¿podemos separar el comportamiento del firmware
de la API concreta utilizada para acceder al hardware?
```

### 5.18 La HAL como punto de sustitución

La HAL no elimina el hardware. Lo concentra detrás de una interfaz.

Por ejemplo:

```cpp
bool hal_gpio_read(hal_gpio_pin_t pin);
```

puede tener distintas implementaciones.

En el Arduino Nano:

```text
hal_gpio_read()
→ digitalRead()
```

En AVR directo:

```text
hal_gpio_read()
→ leer PINB, PINC o PIND
```

En una prueba ejecutada en el ordenador:

```text
hal_gpio_read()
→ devolver un nivel simulado
```

La misma lógica de `button` puede funcionar en los tres casos.

Esta es una de las decisiones arquitectónicas más importantes del proyecto, porque permitió avanzar simultáneamente hacia dos objetivos:

```text
hardware directo
+
pruebas nativas
```

### 5.19 Pruebas nativas

Las pruebas nativas se ejecutan en el ordenador, no en el ATmega328P.

Esto permite simular entradas y comprobar resultados de manera rápida.

Por ejemplo, podemos proporcionar al botón esta secuencia:

```text
HIGH
LOW
HIGH
LOW
LOW estable
```

y verificar que solo produce un evento.

Para ello se utiliza una implementación falsa de la HAL:

```text
button
→ fake HAL
→ niveles simulados
```

En lugar de leer un pin físico, la prueba controla el valor que devolverá la función.

Las pruebas fueron incorporándose progresivamente durante las versiones intermedias, especialmente en la serie `v0.7–v0.10`.

Se probaron responsabilidades como:

- Inicialización del botón.
- Configuración de `pull-up`.
- Antirrebote.
- Pulsaciones.
- Mantenimiento del botón.
- Desbordamiento del contador de tiempo.
- Punteros nulos.
- Histéresis.
- Conversión de medidas.
- Calibración.
- Codificación de datos persistentes.
- Consola.
- Transiciones de estados.
- Implementaciones de la HAL.

Con el tiempo, la colección alcanzó:

```text
177 pruebas nativas
```

Las pruebas no sustituyen la validación física. No pueden descubrir por sí mismas:

- Una célula mal montada.
- Un motor o LED desconectado.
- Ruido eléctrico real.
- Un cable roto.
- Un error en el pinout de una placa física.
- Deriva mecánica.

Pero sí permiten comprobar que la lógica responde de la forma esperada ante entradas controladas.

### 5.20 Sustitución progresiva de Arduino

Eliminar Arduino de una sola vez habría cambiado demasiadas cosas simultáneamente:

- GPIO.
- Tiempo.
- USART.
- EEPROM.
- Arranque.
- Punto de entrada.
- Biblioteca HX711.
- Posibles tipos y constantes.
- Configuración del microcontrolador.

Si después de una modificación tan grande el sistema dejase de funcionar, sería difícil localizar la causa.

Por eso la eliminación se realizó progresivamente durante la serie de versiones que llegó hasta `v0.16`.

La estrategia general fue:

```text
1. Crear una interfaz estable.
2. Mantener una implementación Arduino funcional.
3. Añadir una implementación AVR directa.
4. Probar ambas.
5. Cambiar una responsabilidad cada vez.
6. Conservar el comportamiento observable.
```

Entre los elementos sustituidos se encontraban:

```text
digitalRead()/digitalWrite()
→ registros GPIO

millis()
→ temporizador propio

Serial
→ USART propia

EEPROM
→ acceso AVR

delay()
→ función de tiempo de la HAL

setup()/loop()
→ main() propio
```

### 5.21 Conservar el comportamiento durante una sustitución

Una refactorización segura intenta controlar la cantidad de cambios conceptuales simultáneos.

Por ejemplo, en `v0.15` se eliminó la llamada directa a `delay()` desde `app.cpp`.

La nueva interfaz era:

```cpp
hal_time_delay_ms(uint32_t delay_ms);
```

En esa etapa se conservó intencionadamente la espera bloqueante.

Es decir, se cambió:

```text
quién proporciona la espera
```

pero no:

```text
cómo se comporta temporalmente la aplicación
```

Esto permite distinguir dos modificaciones:

1. Eliminar la dependencia de Arduino.
2. Rediseñar posteriormente la operación para que sea no bloqueante.

Hacer ambas a la vez habría dificultado saber cuál causaba un posible error.

Esta forma de trabajar es una idea fundamental:

```text
cambiar una dimensión
mientras se mantienen estables las demás
```

### 5.22 `v0.16-direct-avr-entrypoint`

Uno de los últimos pasos fue sustituir el punto de entrada proporcionado por Arduino.

Antes, el framework contenía internamente algo parecido a:

```cpp
int main(void)
{
    arduino_init();
    setup();

    while (true)
    {
        loop();
    }
}
```

Después, el proyecto pasó a controlar directamente el punto de entrada:

```cpp
int main(void)
{
    app_init();

    while (true)
    {
        app_update();
    }
}
```

El hito quedó identificado como:

```text
v0.16-direct-avr-entrypoint
```

En ese momento, el proyecto ya contaba con:

- Driver HX711 propio.
- HAL propia.
- Acceso directo a periféricos AVR.
- Punto de entrada propio.
- Firmware bare-metal para el ATmega328P.
- Pruebas nativas.
- 177 casos de prueba.

Es importante observar que PlatformIO podía seguir utilizándose.

```text
eliminar Arduino
≠
eliminar PlatformIO
```

PlatformIO continúa organizando la compilación y los entornos. Lo que desaparece del firmware de producción es la dependencia del core y de la API Arduino.

### 5.23 Qué significa bare-metal en este proyecto

Bare-metal no significa que el programa esté escrito enteramente en ensamblador.

Tampoco significa que no pueda utilizar ninguna biblioteca.

En este contexto significa principalmente que el firmware se ejecuta directamente sobre el microcontrolador, sin un sistema operativo y sin depender del framework Arduino para gestionar:

- Inicialización.
- GPIO.
- Temporizadores.
- USART.
- EEPROM.
- Punto de entrada.

La estructura continúa siendo un superloop cooperativo:

```cpp
int main(void)
{
    app_init();

    while (true)
    {
        app_update();
    }
}
```

Las interrupciones proporcionan determinados servicios de bajo nivel, mientras que la lógica principal permanece organizada en módulos.

### 5.24 `v1.0-functional-prototype`: cerrar el primer proyecto funcional

La transición culminó en la versión estable:

```text
v1.0-functional-prototype
```

Esta versión representa un sistema completo con:

- Medición mediante célula de carga.
- Driver HX711 propio.
- Tara.
- Calibración.
- Persistencia en EEPROM.
- Consola.
- Botones con antirrebote.
- Estados de nivel e histéresis.
- Aviso `VERY_LOW`.
- Patrones de LED.
- HAL propia.
- Implementaciones AVR directas.
- Punto de entrada propio.
- Pruebas nativas.
- Documentación técnica.
- Historial Git organizado.

El significado de `v1.0` no es:

```text
el producto nunca volverá a cambiar
```

Significa:

```text
hemos alcanzado una versión completa,
coherente y estable del alcance definido
```

En ese momento, el primer gran recorrido educativo estaba completo:

```text
Arduino + biblioteca
→ firmware modular
→ driver propio
→ HAL
→ pruebas
→ AVR directo
```

### 5.25 Un problema descubierto después de `v1.0`

Una vez considerado terminado el proyecto apareció una pregunta práctica:

```text
¿Qué ocurre si se corta la alimentación
cuando el recipiente todavía contiene material?
```

La política de arranque realizaba una tara automática.

Supongamos que el recipiente contiene `1 500 g` cuando regresa la alimentación.

Si el sistema realiza la tara en ese instante:

```text
lectura con 1 500 g
→ se guarda como nuevo cero
→ el sistema indica 0 g
```

El firmware interpretaría que el recipiente está vacío, aunque realmente continúe parcialmente lleno.

Esto no era un error del HX711 ni de la fórmula de calibración.

La tara estaba funcionando correctamente:

```text
masa = lectura bruta − offset de tara
```

El problema estaba en la decisión de la aplicación:

```text
realizar automáticamente una nueva tara en cada arranque
```

Era un error de política de producto.

### 5.26 La diferencia entre mecanismo y política

El mecanismo de tara responde:

```text
¿cómo establecemos el cero?
```

La política de arranque responde:

```text
¿cuándo está permitido establecer un nuevo cero?
```

El mecanismo podía ser técnicamente correcto y, al mismo tiempo, utilizarse en un momento inadecuado.

Esto vuelve a mostrar la separación de responsabilidades:

```text
scale:
sabe calcular y aplicar una tara

app:
decide cuándo debe realizarse
```

La solución no consistía en modificar el protocolo del HX711. Consistía en cambiar la política de arranque.

### 5.27 `v1.1-safe-startup-tare`

La solución quedó identificada como:

```text
v1.1-safe-startup-tare
```

Sus ideas principales fueron:

- Conservar de forma persistente el offset de tara.
- Recuperarlo después de un reinicio.
- Evitar una tara automática peligrosa.
- Introducir un estado `TARE_REQUIRED` cuando no existe una tara válida.
- Exigir una acción deliberada para establecer un nuevo cero.
- Mantener separada la calibración del procedimiento de tara.
- Validar el registro persistente antes de utilizarlo.

La nueva secuencia de arranque es conceptualmente:

```text
arrancar
→ buscar tara válida

si existe:
    recuperar offset
    continuar midiendo

si no existe:
    entrar en TARE_REQUIRED
    esperar una tara deliberada
```

Ante un corte de alimentación con contenido:

```text
se conserva el offset anterior
→ no se redefine el contenido como cero
→ la medida puede continuar coherentemente
```

### 5.28 Validación de `v1.1`

Esta versión no se consideró terminada solamente porque compilase.

Se comprobó, entre otros aspectos:

- La compilación del firmware de producción.
- La conservación del entorno Arduino utilizado como referencia.
- El reinicio después de un corte con carga aplicada.
- La recuperación después de una calibración completa.
- La cancelación física manteniendo pulsado el botón correspondiente.
- La independencia entre distintos comandos de la consola.
- El comportamiento cuando existe o no existe una tara persistente válida.

Estas pruebas combinaban:

```text
pruebas automáticas
+
compilación
+
validación física
+
escenarios de uso real
```

La pregunta resuelta por `v1.1` fue:

```text
¿puede el producto reiniciarse de forma segura
sin confundir el contenido actual con el recipiente vacío?
```

El hito estable quedó además respaldado por `225` pruebas nativas sin fallos. Esa cifra no sustituye a la validación física: describe la cantidad de casos automáticos existentes en ese momento.

### 5.29 `v1.2-non-blocking-application`

El siguiente problema no era la seguridad del cero, sino la capacidad de la
aplicación para continuar avanzando mientras el HX711 producía veinte
conversiones.

En `v1.1`, tara y calibración podían conservar una llamada activa durante unos
dos segundos a 10 SPS. La interrupción USART recibía caracteres, pero el
superloop no podía interpretarlos, actualizar botones ni cancelar entre
muestras.

`v1.2` introdujo:

- una máquina de estados de aplicación con once estados;
- un recolector incremental start/update/take/cancel en `scale`;
- arranque por polling de readiness y timeout total;
- un estado de fallo cooperativo y latched;
- tara y calibración divididas en pasos de cero o una muestra;
- cancelación antes de recoger la siguiente conversión;
- persistencia de candidatos antes de publicarlos en runtime;
- un estado explícito para patrones temporales;
- una política de descarte y supresión para entradas ocupadas;
- una suite nativa integral de `app`.

La pregunta resuelta fue:

```text
¿puede una operación seguir tardando varios segundos
sin retener durante ese tiempo el control del superloop?
```

### 5.30 Validación de `v1.2`

La release quedó identificada por:

```text
v1.2-non-blocking-application
a89ea34 — merge: integrate non-blocking application
```

Se validaron `269/269` tests en `11/11` suites. El firmware AVR directo ocupó
`217 B` de SRAM estática y `16 898 B` de flash; la referencia Arduino ocupó
`226 B` y `17 194 B`.

Diez pruebas físicas comprobaron startup, fault, cancelación entre muestras,
persistencia, reintentos, patrones de resultado y respuesta a 10 SPS. Todas
pasaron.

Una corrección documental posterior quedó en `1b91d9f` sin mover el tag. Esto
separa el objeto liberado de una rectificación honesta de su registro.

### 5.31 `v1.3-fault-recovery-and-watchdog`

La aplicación cooperativa de `v1.2` podía seguir avanzando mientras esperaba
al HX711, pero todavía no distinguía causas, no intentaba recuperar el sensor y
no podía reiniciar el ATmega328P si el propio flujo principal dejaba de
completar iteraciones.

`v1.3` añadió:

- códigos de fallo estables y políticas explícitas;
- lectura de `scale` con `NO_DATA`, `VALUE` y `ERROR`;
- supervisión de readiness durante operación normal;
- backoff, power cycle y espera cooperativa de recuperación;
- tres intentos antes del fallo terminal;
- descarte de entradas durante recovery;
- clasificación rica de carga EEPROM;
- watchdog AVR alimentado después de `app_update()`;
- builds exclusivos para provocar un bloqueo deliberado.

También documentó como ejercicio educativo A/B y wear leveling, sin
incorporarlos al firmware de producción.

### 5.32 Validación de `v1.3`

La release terminó en:

```text
v1.3-fault-recovery-and-watchdog
1c7f66b — merge: integrate fault recovery and watchdog
```

Pasaron `307/307` tests en `13/13` suites. La validación física comprobó el
watchdog en ambos entry points, el pull-up externo de 10 kΩ, al menos 16 power
cycles automáticos, `PD_SCK` durante `82.49783 us`, interrupciones de tara y
calibración, supresión de botones y descarte UART.

El bootloader del Nano no conservó una causa de reset compatible hasta la
aplicación. El reset por watchdog sí quedó demostrado por su intervalo físico;
la causa visible quedó honestamente registrada como `unknown`.

### 5.33 La hoja de ruta inicial no fue una profecía

Al principio se imaginó una secuencia aproximada:

```text
versión mínima
→ separación
→ driver propio
→ HAL
→ registros
→ bare-metal
```

Sin embargo, durante el desarrollo aparecieron necesidades de producto que alteraron el orden:

- Calibración persistente.
- EEPROM.
- Máquina de estados.
- Señalización física.
- Optimización de SRAM.
- Aviso `VERY_LOW`.
- Arranque seguro.

Por eso el plan inicial y el historial final no son idénticos.

Esto no significa que el plan fuese incorrecto. Una hoja de ruta describe una intención con la información disponible en ese momento.

El historial Git describe lo que realmente ocurrió.

Podemos distinguir:

```text
roadmap:
lo que pensamos hacer

historial:
lo que finalmente hicimos y validamos
```

Una buena planificación debe poder adaptarse cuando el prototipo revela necesidades nuevas.

### 5.34 Cuatro grandes fases del proyecto

Aunque existan muchos commits y tags, la evolución puede dividirse en cuatro fases principales.

| Fase | Versiones aproximadas | Pregunta principal |
| --- | ---: | --- |
| Producto funcional | `v0.1–v0.4` | ¿Qué debe hacer el sistema? |
| Control de las dependencias | `v0.5–v0.6` | ¿Quién controla el HX711 y el hardware? |
| Verificación y bare-metal | `v0.7–v1.0` | ¿Podemos probarlo y ejecutarlo sin Arduino? |
| Seguridad y tolerancia a fallos | `v1.1–v1.3` | ¿Arranca, responde y se recupera de forma segura? |

También puede verse como una reducción progresiva de riesgos:

| Riesgo | Respuesta |
| --- | --- |
| La idea física puede no funcionar | `v0.1-minimal-functional` |
| El código puede volverse inmanejable | `v0.2-structured-bogde` |
| La calibración se pierde o requiere recompilar | `v0.3-persistent-calibration` |
| Un nivel crítico no se diferencia de un nivel bajo | `v0.4-very-low-warning` |
| Dependemos de un driver que no controlamos | Driver HX711 propio |
| Los módulos dependen de Arduino | HAL propia |
| Los cambios pueden romper lógica existente | Pruebas nativas |
| El firmware sigue dependiendo del core Arduino | Sustitución progresiva por AVR directo |
| El arranque puede hacer una tara incorrecta | `v1.1-safe-startup-tare` |
| El muestreo puede retener el superloop | `v1.2-non-blocking-application` |
| El sensor o el flujo principal pueden fallar | `v1.3-fault-recovery-and-watchdog` |

### 5.35 Lo que permaneció estable

Aunque la implementación cambió profundamente, el recorrido principal de los datos permaneció reconocible:

```text
célula de carga
→ convertidor
→ lectura bruta
→ tara
→ calibración
→ masa
→ nivel
→ señalización
```

También se conservaron responsabilidades superiores como:

- Determinar un nivel a partir de una masa.
- Aplicar histéresis.
- Convertir pulsaciones físicas en eventos.
- Coordinar modos de funcionamiento.
- Mostrar información al usuario.

Lo que fue cambiando se encontraba principalmente por debajo:

```text
Bogde
→ driver propio

Arduino GPIO
→ HAL
→ registros AVR

Serial
→ USART propia

Arduino EEPROM
→ acceso AVR

setup()/loop()
→ main() propio
```

Esta estabilidad demuestra el valor de las fronteras creadas en `v0.2`.

### 5.36 No hubo una reescritura completa

El proyecto no pasó de Arduino a bare-metal mediante una reescritura total.

La estrategia fue sustituir piezas:

```text
una dependencia
→ una interfaz
→ una implementación nueva
→ pruebas
→ validación
→ siguiente dependencia
```

Una reescritura completa habría eliminado temporalmente una referencia funcional.

En cambio, la evolución incremental permitía comparar:

```text
versión anterior conocida
frente a
versión nueva modificada
```

Si aparecía un problema, el conjunto de posibles causas era más reducido.

Esta idea es aplicable a otros sistemas embebidos:

- Cambiar un ADC.
- Sustituir un sensor.
- Migrar de Arduino a STM32.
- Cambiar GPIO por un expansor.
- Añadir comunicación LoRa.
- Sustituir una consola serie por una interfaz industrial.

No es necesario rehacer todo el firmware si las responsabilidades están bien separadas.

### 5.37 El proyecto creció en dos direcciones

La evolución no consistió solamente en añadir funciones.

Creció en dos direcciones diferentes.

#### Evolución del producto

Añadió capacidades visibles:

- Tara.
- Calibración.
- Persistencia.
- Botones.
- Señalización.
- `VERY_LOW`.
- Arranque seguro.

#### Evolución de ingeniería

Mejoró cómo está construido:

- Separación de responsabilidades.
- Interfaces.
- Driver propio.
- HAL.
- Implementaciones falsas.
- Pruebas nativas.
- Acceso directo a registros.
- Punto de entrada propio.
- Historial Git.
- Documentación.

Una función visible responde:

```text
¿Qué puede hacer el producto?
```

Una mejora interna responde:

```text
¿Cómo conseguimos que sea comprensible,
verificable y modificable?
```

Ambas clases de evolución son necesarias.

### 5.38 Por qué estudiaremos primero las versiones antiguas

La versión más reciente es la más completa, pero no es necesariamente el mejor punto para aprender.

En `v1.2` aparecen simultáneamente:

- Driver HX711.
- HAL.
- Registros AVR.
- Máquinas de estados.
- Persistencia.
- Códecs de EEPROM.
- Consola.
- Pruebas.
- Pulsadores.
- Histéresis.
- Políticas de arranque.
- Señalización compartida.

Si comenzásemos directamente por esa versión, sería difícil distinguir qué problema resuelve cada construcción.

Por eso el orden de estudio seguirá la evolución:

```text
primer commit
→ v0.1
→ v0.2
→ v0.3
→ v0.4
→ driver propio
→ HAL
→ pruebas
→ AVR directo
→ v1.0
→ v1.1
→ v1.2
→ v1.3
```

Cada versión introduce una cantidad limitada de ideas nuevas.

Esto permite preguntar en cada etapa:

1. ¿Qué comportamiento existía antes?
2. ¿Qué problema apareció?
3. ¿Qué cambio se realizó?
4. ¿Qué conceptos nuevos se utilizaron?
5. ¿Qué permaneció igual?
6. ¿Cómo se comprobó el resultado?

### 5.39 Resumen de la evolución

La historia completa puede condensarse así:

```text
v0.1-minimal-functional
    demostrar que la medida y los LED funcionan

v0.2-structured-bogde
    separar responsabilidades sin cambiar el producto

v0.3-persistent-calibration
    calibrar en el propio dispositivo y conservar los datos

v0.4-very-low-warning
    distinguir un nivel críticamente bajo

v0.5-custom-hx711-driver
    sustituir la biblioteca de Bogde por un driver propio

v0.6-project-hal
    separar el firmware de la API Arduino mediante una HAL

desde v0.7-native-unit-tests
hasta v0.10-native-scale-tests
    ampliar las pruebas nativas y las implementaciones falsas

desde v0.8-avr-gpio-backend
hasta v0.16-direct-avr-entrypoint
    sustituir progresivamente Arduino por AVR directo

v0.16-direct-avr-entrypoint
    controlar también el punto de entrada del programa

v1.0-functional-prototype
    cerrar el primer prototipo bare-metal completo

v1.1-safe-startup-tare
    hacer seguro el arranque después de una pérdida de alimentación

v1.2-non-blocking-application
    conservar respuesta del superloop durante startup, tara y calibración

v1.3-fault-recovery-and-watchdog
    clasificar fallos, recuperar el HX711 y supervisar el flujo principal
```

La lección principal no es solamente que el proyecto terminó utilizando AVR directo.

La idea más importante es el método utilizado:

```text
construir algo pequeño
→ hacerlo funcionar
→ detectar el siguiente problema real
→ resolver una responsabilidad
→ comprobar el comportamiento
→ guardar un hito
→ continuar
```

El resultado final contiene muchas más capas que la primera versión, pero cada una apareció porque resolvía un problema concreto.

### 5.40 Comprobación del apartado

Deberíamos poder:

1. Diferenciar un commit, una rama y un tag.
2. Explicar qué pregunta principal resolvió cada hito desde `v0.1` hasta `v1.1`.
3. Justificar por qué `v0.1` fue deliberadamente pequeña y directa.
4. Explicar por qué `v0.2` separó responsabilidades sin cambiar el producto.
5. Distinguir una función visible de producto de una mejora interna de ingeniería.
6. Explicar por qué el driver propio, la HAL y las pruebas aparecieron en etapas diferentes.
7. Explicar cómo se sustituyó Arduino progresivamente.
8. Describir qué significa bare-metal en este proyecto.
9. Explicar el fallo de la tara automática al arrancar con contenido.
10. Identificar `v1.0-functional-prototype` como el primer prototipo completo,
    `v1.1` como corrección de arranque, `v1.2` como rediseño cooperativo y
    `v1.3` como tolerancia a fallos y watchdog.

El apartado 5 queda así terminado. El siguiente será `6. Repositorio de producción y repositorio de estudio`, donde explicaremos por qué mantenemos ambos repositorios, qué función cumple cada uno y por qué no conviene convertir directamente el historial de producción en material didáctico.

## 6. Repositorio de producción y repositorio de estudio

El proyecto tiene dos objetivos relacionados, pero diferentes:

1. Construir un firmware real, funcional y mantenible.
2. Utilizar su evolución para aprender programación, electrónica y sistemas embebidos.

Intentar satisfacer ambos objetivos con los mismos archivos, comentarios e historial puede dificultar los dos. Por eso distinguimos:

```text
repositorio de producción
+
repositorio de estudio
```

No describen productos diferentes. Los dos se refieren al mismo indicador de nivel, pero responden a preguntas distintas.

### 6.1 El repositorio de producción

El repositorio `load-cell-level-indicator` contiene el firmware real.

Su pregunta principal es:

```text
¿cuál es la implementación funcional y validada del producto?
```

Contiene:

- El código de producción.
- La configuración de PlatformIO.
- El driver del HX711.
- La HAL y sus implementaciones.
- Las pruebas automáticas.
- La documentación técnica.
- Los commits del desarrollo real.
- Las ramas de trabajo mientras existen.
- Los tags que identifican hitos estables.

Su historial registra lo que ocurrió:

```text
necesidad
→ rama
→ commits
→ pruebas
→ correcciones
→ integración
→ tag
```

Cuando queremos saber qué código se compiló y validó en `v0.5-custom-hx711-driver`, la autoridad es ese tag del repositorio de producción.

### 6.2 El repositorio de estudio

El repositorio `load-cell-level-indicator-study` tiene otra pregunta principal:

```text
¿cómo podemos comprender paso a paso
todo lo que aparece en producción?
```

Puede contener:

- Explicaciones desde conocimientos básicos.
- Código comentado con mucha más densidad.
- Diagramas y recorridos de ejecución.
- Ejemplos aislados.
- Ejercicios y soluciones.
- Comparaciones entre versiones.
- Experimentos simplificados.
- Errores deliberados, claramente identificados.
- Referencias a datasheets, bibliotecas y herramientas.
- Preguntas de comprobación.

Su prioridad es la comprensión. Siempre que estudiemos código real, conservaremos la referencia exacta al commit o tag del que procede.

### 6.3 Diferentes criterios de diseño

| Aspecto | Producción | Estudio |
| --- | --- | --- |
| Objetivo | Construir y mantener el producto | Comprender cómo se construye |
| Historial | Desarrollo real | Progresión didáctica |
| Comentarios | Decisiones y restricciones no evidentes | También sintaxis y conceptos básicos |
| Repetición | Se evita si no aporta mantenimiento | Puede reforzar una idea |
| Experimentos | Solo los que pertenecen al desarrollo | También ejemplos independientes |
| Versiones incompletas | Estados que existieron realmente | Pasos intermedios didácticos |
| Audiencia | Mantenedor del firmware | Estudiante |
| Autoridad funcional | Sí | No sustituye a producción |

Un archivo excelente para aprender puede resultar demasiado largo para mantener. Un archivo limpio de producción puede ocultar demasiado contexto a quien todavía desconoce el lenguaje.

### 6.4 El historial real no es un temario

Un commit de producción representa una unidad de trabajo. Puede modificar simultáneamente:

- Código.
- Cabeceras.
- Pruebas.
- Documentación.
- Configuración.
- Nombres o interfaces.

Además, el orden real depende de lo que se descubrió durante el desarrollo:

- Un problema de SRAM.
- Una prueba física.
- Una limitación del hardware.
- Un fallo encontrado después.
- Una solución que necesitó correcciones.

Ese historial es valioso porque conserva la verdad del proyecto, pero no siempre introduce los conceptos en el orden más fácil.

El repositorio de estudio transforma:

```text
orden en que ocurrió
```

en:

```text
orden en que puede comprenderse
```

sin falsificar de dónde procede cada cambio.

### 6.5 No se reescribe la historia de producción

No modificaremos commits antiguos para añadir explicaciones didácticas.

Reescribirlos alteraría:

- Sus identificadores.
- Los tags que apuntan a ellos.
- La relación entre ramas.
- La trazabilidad de pruebas y documentación.

Una solución antigua e imperfecta también enseña. Permite observar:

1. Qué problema conocíamos.
2. Qué solución utilizamos.
3. Qué limitación apareció.
4. Por qué la siguiente versión fue necesaria.

Por tanto:

```text
producción:
conserva la historia real

estudio:
construye la explicación
```

### 6.6 Comentarios de producción y comentarios didácticos

En estudio puede ser apropiado escribir:

```cpp
// `static` limita la visibilidad de esta variable a este archivo
// y le proporciona duración de almacenamiento estática.
static bool initialized = false;
```

En producción, repetir esa explicación en cada uso de `static` dificultaría recorrer el código. Allí interesan especialmente comentarios como:

```cpp
// SCK must not remain HIGH for more than 60 us:
// the HX711 could enter power-down mode.
```

Este segundo comentario explica una restricción concreta que no resulta evidente leyendo solo la sintaxis.

Podemos resumirlo así:

| Comentario | Lugar más apropiado |
| --- | --- |
| Qué significa `uint32_t` | Estudio o referencia |
| Por qué se usa una sección crítica | Ambos, con distinta profundidad |
| Límite temporal específico del HX711 | Producción y estudio |
| Traducción línea por línea | Estudio |
| Motivo de una decisión no evidente | Producción y estudio |

### 6.7 Código comentado no significa firmware inventado

Cuando una lección analice un commit real, partiremos de sus archivos reales.

Podremos añadir:

- Comentarios.
- Nombres auxiliares en diagramas.
- Explicaciones.
- Fragmentos equivalentes.
- Seguimiento de funciones externas.

Pero cualquier cambio que altere el comportamiento debe indicarse.

La relación deseada es:

```text
mismo comportamiento de referencia
+
mayor capacidad de explicación
```

Siempre que resulte práctico, el código anotado también deberá compilar. Los comentarios no cambian el programa, pero copiar, recortar o reorganizar un ejemplo sí puede introducir errores.

### 6.8 Relación y trazabilidad

La relación principal es unidireccional:

```text
producción
→ seleccionar commit o tag
→ verificar el estado original
→ estudiar
→ añadir explicaciones y ejercicios
```

No haremos merges continuos desde estudio hacia producción.

Cada lección indicará como mínimo:

```text
Repositorio de origen: load-cell-level-indicator
Referencia: <commit o tag>
Commit exacto: <hash>
Referencia anterior: <commit o tag>
```

Así podremos responder:

- De dónde salió el código.
- Si existió realmente.
- Qué cambió.
- Qué permaneció igual.
- Cómo compararlo con producción.

### 6.9 Un commit de producción no equivale necesariamente a una lección

Un commit es una unidad de desarrollo. Una lección es una unidad de aprendizaje.

Un commit que introduzca una máquina de estados podría necesitar varios pasos didácticos:

```text
1. Entender el problema del bloqueo.
2. Definir qué es un estado.
3. Introducir `enum`.
4. Representar el estado actual.
5. Añadir eventos.
6. Implementar transiciones.
7. Probar casos válidos e inválidos.
```

También puede ocurrir lo contrario: varios commits pequeños pueden formar una única idea y estudiarse dentro de una misma lección.

Conservaremos ambos niveles:

```text
lección:
unidad pedagógica

ficha de commit:
unidad histórica
```

De esta manera podremos recorrer todos los commits sin obligarnos a crear un directorio independiente para cada uno.

### 6.10 Cómo seguiremos una dependencia externa

Las primeras versiones utilizan componentes que no escribimos:

- Core Arduino.
- Biblioteca HX711 de Bogde.
- AVR-GCC.
- AVR-LibC.
- PlatformIO.
- Unity para pruebas.

Cuando aparezca una llamada externa, seguiremos solo el camino relevante:

```text
nuestra llamada
→ declaración pública
→ implementación utilizada
→ efecto sobre el hardware o el programa
```

Por ejemplo, ante:

```cpp
scale.begin(HX711_DOUT_PIN, HX711_SCK_PIN);
```

estudiaremos:

1. Qué es `scale`.
2. Qué significa el operador `.`.
3. Qué parámetros recibe `begin()`.
4. Dónde se declara e implementa.
5. Qué configuración realiza.
6. Qué detalles del HX711 sigue ocultando.

No copiaremos una dependencia completa si el recorrido estudiado utiliza solo una parte.

### 6.11 Las fuentes originales siguen siendo necesarias

El material de estudio ayudará a interpretar:

- Datasheet del ATmega328P.
- Datasheet del HX711.
- Documentación y código de Arduino.
- Documentación de PlatformIO.
- Biblioteca de Bogde.
- Manuales de AVR-GCC y AVR-LibC.
- Documentación de Unity.

La meta no es depender para siempre de una traducción. Queremos evolucionar desde:

```text
no sé por dónde empezar en el datasheet
```

hasta:

```text
puedo localizar un periférico,
interpretar sus registros
y relacionarlos con el código
```

### 6.12 Simplificaciones y errores controlados

Un concepto puede entenderse mejor mediante un programa mínimo.

Para estudiar antirrebote podríamos utilizar:

```text
un pulsador
+
un LED
+
una base de tiempo
```

Ese ejemplo no es una versión completa del producto. Se marcará como:

```text
ejemplo didáctico
```

También podemos mostrar una solución limitada:

```cpp
digitalWrite(LED_PIN, HIGH);
delay(250);
digitalWrite(LED_PIN, LOW);
delay(250);
```

Servirá para observar qué ocurre cuando el programa queda bloqueado, siempre indicando que no representa la solución final validada.

Distinguiremos explícitamente:

- Código original del commit.
- Código anotado equivalente.
- Ejemplo didáctico.
- Alternativa hipotética.
- Código incorrecto usado para diagnosticar.

### 6.13 Si el estudio descubre un error

Una lectura muy detallada puede revelar un problema real.

El flujo correcto será:

```text
detectar
→ reproducir
→ comprobar el alcance
→ corregir en producción
→ probar
→ integrar y versionar
→ explicar en estudio
```

No corregiremos solo la copia didáctica mientras producción conserva silenciosamente el fallo.

Una mejora puramente explicativa —por ejemplo, aclarar un diagrama o añadir un ejemplo— sí pertenece únicamente al repositorio de estudio.

### 6.14 La explicación no sustituye a la verificación

Un texto convincente puede describir incorrectamente lo que hace el código.

Por eso relacionaremos:

```text
explicación
+
código
+
compilación
+
pruebas
+
validación física cuando corresponda
```

No todas las etapas utilizarán las cinco formas. El primer commit no tiene una célula conectada y una prueba del montaje no se ejecuta en el ordenador. Cada afirmación debe apoyarse en la comprobación adecuada.

### 6.15 Estructura progresiva del repositorio de estudio

La estructura crecerá cuando exista contenido que la justifique:

```text
lessons/
├── 00-project-overview/
│   └── README.md
├── 01-initial-platformio-project/
│   ├── README.md
│   ├── annotated-source/
│   └── exercises.md
└── ...

reference/
├── c-cpp-glossary.md
├── execution-model.md
└── ...

exercises/
└── ...
```

No necesitamos crear desde ahora todas las carpetas vacías. La estructura debe seguir al contenido.

### 6.16 Función concreta de la Lección 00

La Lección 00 construye el mapa:

- Producto.
- Hardware.
- Flujo de medida.
- Arquitectura.
- Evolución.
- Método didáctico.
- Roadmap.

Todavía no pretende explicar cada línea ni reemplazar las lecciones posteriores.

La analogía sería estudiar una máquina industrial:

```text
primero:
comprender el proceso completo y sus bloques

después:
abrir cada bloque, seguir sus señales
y estudiar su implementación
```

### 6.17 Comprobación del apartado

Deberíamos poder:

1. Explicar qué autoridad conserva el repositorio de producción.
2. Explicar qué libertad didáctica tiene el repositorio de estudio.
3. Justificar por qué no se reescribe el historial real.
4. Diferenciar un comentario de mantenimiento de uno pedagógico.
5. Explicar cómo se conserva la trazabilidad.
6. Distinguir una lección de una ficha de commit.
7. Describir cómo se seguirá una función de una biblioteca externa.
8. Explicar qué hacer si el estudio descubre un fallo de producción.
9. Justificar por qué comentarios y explicaciones no sustituyen a pruebas.

## 7. Cómo estudiaremos los commits y los tags

Leer el firmware final de arriba abajo no es la mejor forma de aprender cómo se construyó. En la versión actual aparecen simultáneamente C, C++, registros AVR, máquinas de estados, EEPROM, pruebas, HAL y varias políticas de aplicación.

El método será incremental:

```text
estado anterior
→ problema nuevo
→ cambio pequeño
→ comportamiento resultante
→ comprobación
```

### 7.1 Tres objetos diferentes que consultaremos

#### Commit

Es una fotografía del repositorio acompañada por:

- Un identificador.
- Autor y fecha.
- Mensaje.
- Referencia al commit anterior.

Lo utilizaremos para estudiar un cambio histórico concreto.

#### Tag

Es un nombre estable que identifica un commit importante, por ejemplo:

```text
v0.1-minimal-functional
```

Lo utilizaremos para estudiar el resultado acumulado de un hito.

#### Diff

Un diff muestra las diferencias entre dos estados:

```text
líneas añadidas
líneas eliminadas
archivos creados
archivos modificados
```

El tag responde:

```text
¿cómo quedó el sistema?
```

El diff responde:

```text
¿qué cambió para llegar hasta aquí?
```

Necesitamos ambas perspectivas.

### 7.2 Orden de lectura de una etapa

Cada etapa seguirá el mismo orden.

#### Paso 1: formular la pregunta

Antes de abrir código escribiremos qué intenta conseguir el commit.

Ejemplo:

```text
Commit: 9a88a45
Pregunta: ¿podemos obtener cuentas brutas del HX711?
```

Esto evita interpretar cada línea como si ya perteneciese al producto final.

#### Paso 2: observar el estado anterior

Determinaremos:

- Qué funcionaba.
- Qué archivos existían.
- Qué conocimientos eran necesarios.
- Qué limitación motivó el cambio.

Sin esta referencia, una línea añadida puede parecer arbitraria.

#### Paso 3: inventariar los archivos modificados

Antes de leer el contenido veremos:

```text
qué archivos aparecen
qué archivos desaparecen
qué archivos cambian
```

La estructura proporciona una primera pista sobre las responsabilidades afectadas.

#### Paso 4: leer el diff

El diff se leerá por bloques funcionales, no solo por líneas aisladas.

Para cada bloque preguntaremos:

1. Qué entrada recibe.
2. Qué resultado produce.
3. Qué estado modifica.
4. Qué función externa utiliza.
5. Qué puede fallar.

#### Paso 5: reconstruir el archivo completo

Un diff no muestra siempre suficiente contexto. Después leeremos el archivo resultante completo para comprender:

- Orden de declaraciones.
- Alcance.
- Flujo de ejecución.
- Relación con otros archivos.

#### Paso 6: compilar el estado real

Siempre que el entorno siga siendo reproducible, compilaremos la referencia original.

La compilación responde:

```text
¿este estado del historial forma un programa válido
para el entorno previsto?
```

No demuestra que el hardware funcione, pero evita estudiar como real un fragmento incompleto o copiado incorrectamente.

#### Paso 7: ejecutar o probar

Según la etapa:

- Cargaremos el firmware y observaremos hardware.
- Ejecutaremos pruebas nativas.
- Simularemos entradas mediante fakes.
- Calcularemos manualmente un ejemplo.
- Inspeccionaremos la salida serie.

#### Paso 8: explicar el lenguaje

Analizaremos las construcciones nuevas:

- Sintaxis.
- Tipo.
- Ámbito.
- Duración de almacenamiento.
- Efecto en memoria.
- Posibles conversiones.

No repetiremos toda la explicación cada vez. La primera aparición tendrá una explicación completa y las posteriores enlazarán a la referencia correspondiente.

#### Paso 9: seguir las dependencias

Si una llamada no pertenece al proyecto:

```text
identificar dependencia
→ localizar declaración
→ localizar implementación relevante
→ relacionar con hardware
```

#### Paso 10: cerrar la etapa

Cada ficha terminará respondiendo:

1. Qué aprendimos.
2. Qué se verificó.
3. Qué limitaciones permanecen.
4. Qué siguiente commit las aborda.

### 7.3 Lectura de arriba abajo y lectura de abajo arriba

Utilizaremos dos sentidos complementarios.

#### De arriba abajo

Partimos del propósito:

```text
quiero mostrar el nivel
→ necesito una masa
→ necesito cuentas calibradas
→ necesito leer el HX711
→ necesito controlar pines
```

Sirve para entender la arquitectura.

#### De abajo arriba

Partimos del efecto físico:

```text
registro del puerto
→ nivel en un pin
→ pulso SCK
→ bit del HX711
→ lectura bruta
→ masa
```

Sirve para entender la implementación.

Si solo leemos de arriba abajo, el hardware puede quedar oculto. Si solo leemos de abajo arriba, podemos perdernos en bits sin saber para qué sirven.

### 7.4 Qué explicaremos de cada línea

No todas las líneas necesitan el mismo tipo de comentario.

Ante:

```cpp
static uint32_t last_change_ms = 0U;
```

podemos separar:

| Elemento | Pregunta |
| --- | --- |
| `static` | ¿Afecta a visibilidad, duración o ambas? |
| `uint32_t` | ¿Qué tipo es y qué rango tiene? |
| `last_change_ms` | ¿Qué representa y en qué unidad? |
| `=` | ¿Cuándo ocurre la inicialización? |
| `0U` | ¿Qué significa el sufijo `U`? |
| `;` | ¿Por qué termina la declaración? |

Después explicaremos la línea como una unidad:

```text
conserva entre actualizaciones el instante,
en milisegundos sin signo,
del último cambio
```

Descomponer la sintaxis es útil, pero siempre volveremos al propósito completo.

### 7.5 Qué ocurre antes de que el programa se ejecute

Al estudiar una versión distinguiremos:

```text
código fuente
→ preprocesado
→ compilación
→ ensamblado
→ enlazado
→ archivo de firmware
→ carga en flash
→ ejecución
```

Esto ayuda a ubicar construcciones diferentes:

| Construcción | Etapa principal |
| --- | --- |
| `#include` y macros | Preprocesado |
| Comprobación de tipos | Compilación |
| Símbolos entre archivos | Enlazado |
| Bootloader y carga | Programación de flash |
| Variables y periféricos | Ejecución |

No estudiaremos toda la cadena de herramientas en cada commit. La presentaremos en la primera lección y ampliaremos la etapa que resulte relevante.

### 7.6 Cómo trataremos C, C++ y Arduino

El proyecto comienza con:

```text
framework Arduino
+
C++ compilado por AVR-G++
```

Aunque el estilo sea procedural, archivos como `main.cpp` se compilan como C++. Por eso pueden aparecer:

- Objetos.
- Métodos.
- Referencias.
- Sobrecarga.
- `bool`.

Más adelante el driver y varias capas utilizan C:

```text
archivos .c
+
cabeceras compatibles con C y C++
```

Finalmente conviven módulos C y C++. Estudiaremos:

- Qué pertenece al lenguaje C.
- Qué pertenece a C++.
- Qué proporciona Arduino.
- Qué proporciona AVR-LibC.
- Qué código pertenece al proyecto.

No llamaremos “C” a todo el firmware solo porque su estilo sea sencillo.

### 7.7 Cómo estudiaremos memoria

Para cada variable importante preguntaremos:

1. Qué tipo tiene.
2. Cuántos bytes ocupa en esta plataforma.
3. Dónde vive conceptualmente.
4. Cuánto tiempo existe.
5. Quién puede acceder a ella.
6. Si debe sobrevivir a un reinicio.

Distinguiremos:

```text
Flash:
programa y determinados datos constantes

SRAM:
variables durante la ejecución

EEPROM:
registros persistentes actualizables

registros de periféricos:
control y estado del hardware
```

No asumiremos que `const` implica siempre una ubicación concreta. El lenguaje, el compilador, la arquitectura y el uso determinan el resultado.

### 7.8 Cómo estudiaremos hardware y datasheets

Cuando una línea acceda a un periférico, seguiremos un procedimiento:

1. Identificar el periférico.
2. Abrir la sección adecuada del datasheet.
3. Localizar el registro.
4. Identificar cada bit utilizado.
5. Explicar la máscara.
6. Relacionar el valor escrito con el efecto físico.
7. Comprobar restricciones y secuencias.

Por ejemplo:

```text
DDRD
→ registro de dirección del puerto D
→ un bit por pin
→ 0 configura entrada
→ 1 configura salida
```

No basta con traducir el nombre. Veremos por qué se escribe el valor, qué otros bits deben conservarse y qué riesgo tendría una operación incorrecta.

### 7.9 Cómo estudiaremos las pruebas

Cada prueba se leerá como un pequeño experimento:

```text
preparación
→ estímulo
→ comportamiento esperado
→ comprobación
```

Preguntaremos:

- Qué dependencia se sustituye por un fake.
- Qué entrada se controla.
- Qué salida se observa.
- Qué no demuestra la prueba.
- Qué caso límite representa.

Una prueba nativa puede verificar la histéresis con valores controlados, pero no demuestra que una célula real esté bien montada.

### 7.10 Herramientas Git que utilizaremos

Las operaciones de lectura más habituales serán:

```bash
git log --oneline --decorate
git show <commit>
git diff <anterior> <actual>
git ls-tree -r --name-only <commit>
```

Para consultar un archivo sin cambiar la rama:

```bash
git show <commit>:<ruta>
```

Por ejemplo:

```bash
git show e509f93:src/main.cpp
```

Cuando necesitemos compilar varias referencias sin mover continuamente el directorio principal, podremos utilizar worktrees separados. Esta técnica se explicará antes de usarla.

Los comandos se introducirán junto con el problema que resuelven. No es necesario memorizar una lista completa de Git antes de estudiar el primer commit.

### 7.11 Plantilla de una lección

Cada lección tendrá, cuando corresponda:

1. Objetivos.
2. Prerrequisitos.
3. Referencias exactas de producción.
4. Estado anterior.
5. Problema.
6. Diff comentado.
7. Código completo anotado.
8. Flujo de ejecución.
9. Conceptos de lenguaje.
10. Hardware o dependencia externa.
11. Memoria.
12. Verificación.
13. Errores frecuentes.
14. Ejercicios.
15. Preguntas de comprensión.
16. Conexión con la siguiente etapa.

No todos los epígrafes necesitarán la misma longitud. La plantilla garantiza que no olvidemos una perspectiva importante.

### 7.12 Definición de terminado de una etapa didáctica

Una lección no se considerará terminada solo porque el texto sea largo.

Debe cumplir:

- La referencia histórica es exacta.
- El código citado coincide con producción.
- Los términos nuevos están definidos.
- Las unidades están indicadas.
- Las dependencias relevantes se identifican.
- La explicación distingue hecho, aproximación y decisión de diseño.
- Los ejemplos no se presentan como producción si no lo son.
- Las comprobaciones propuestas son reproducibles.
- Los ejercicios corresponden a lo explicado.
- El siguiente paso se entiende.
- El Markdown se renderiza correctamente.

### 7.13 Comprobación del apartado

Deberíamos poder explicar:

1. Qué información aporta un commit, un tag y un diff.
2. Por qué se observa el estado anterior antes del cambio.
3. Por qué hay que leer tanto el diff como el archivo completo.
4. Qué diferencia existe entre compilar, probar y validar físicamente.
5. Cómo seguiremos una función externa.
6. Cómo separaremos C, C++, Arduino y AVR-LibC.
7. Qué preguntas haremos sobre una variable.
8. Cómo se relaciona una escritura de registro con un efecto físico.
9. Qué debe contener una lección.
10. Qué criterios permiten considerarla terminada.

## 8. Conceptos que aprenderemos

El proyecto permite estudiar muchas materias, pero no aparecerán como asignaturas aisladas. Cada concepto se introducirá cuando resuelva un problema real.

La progresión general será:

```text
qué queremos hacer
→ cómo se expresa en el lenguaje
→ cómo se organiza
→ cómo llega al hardware
→ cómo se comprueba
```

### 8.1 No existe una lista de prerrequisitos oculta

Para empezar la siguiente lección no será necesario dominar previamente:

- C.
- C++.
- Arduino.
- Git.
- Electrónica digital.
- Arquitectura AVR.
- Pruebas unitarias.

Sí necesitaremos una actitud incremental:

1. No avanzar sobre una palabra importante sin saber qué representa.
2. No intentar memorizar toda la implementación en la primera lectura.
3. Ejecutar los ejemplos.
4. Cambiar una cosa y observar.
5. Explicar con palabras propias.

Un tema puede aparecer primero de forma funcional y regresar después con mayor profundidad.

### 8.2 Capas que debemos distinguir

Muchas confusiones nacen de llamar “Arduino” a todo. En realidad colaboran varias capas:

| Capa | Ejemplo | Función |
| --- | --- | --- |
| Hardware | ATmega328P, HX711, célula | Ejecutar y medir físicamente |
| Placa | Arduino Nano | Hacer accesible el microcontrolador |
| Lenguaje | C y C++ | Expresar el programa |
| Compilador | AVR-GCC/AVR-G++ | Traducir código a instrucciones AVR |
| Biblioteca de bajo nivel | AVR-LibC | Tipos, registros y utilidades |
| Framework | Arduino Core | Inicialización y API simplificada |
| Biblioteca | Bogde/HX711 | Implementar el protocolo del convertidor |
| Sistema de build | PlatformIO | Resolver dependencias y construir entornos |
| Proyecto | Nuestros módulos | Implementar el producto |

Eliminar el framework Arduino no elimina C++, PlatformIO ni la placa Nano.

### 8.3 Fundamentos de programación

#### Instrucciones y flujo

Estudiaremos:

- Secuencia.
- Decisión mediante `if` y `switch`.
- Repetición mediante bucles.
- Llamadas a funciones.
- Retorno de valores.

La pregunta central será:

```text
¿qué instrucción se ejecuta ahora
y cuál puede ejecutarse después?
```

#### Variables y constantes

Una variable asocia:

- Un tipo.
- Un nombre.
- Un valor.
- Una ubicación o representación durante la ejecución.

Una constante expresa que determinada información no debe modificarse a través de ese nombre o que se fija en compilación, según la construcción utilizada.

Veremos:

- Inicialización.
- Asignación.
- Expresiones.
- Literales.
- Sufijos numéricos.
- Unidades en nombres.

#### Tipos

Utilizaremos:

- `bool`.
- Enteros con y sin signo.
- Tipos de tamaño fijo como `uint8_t`, `int32_t` y `uint32_t`.
- Números en coma flotante.
- Enumeraciones.
- Estructuras.
- Punteros.

No nos limitaremos a definirlos. Analizaremos rango, memoria, conversiones y adecuación al dato representado.

### 8.4 Funciones

Una función contiene una operación identificable.

Estudiaremos:

- Tipo devuelto.
- Nombre.
- Parámetros.
- Argumentos.
- Variables locales.
- `return`.
- Declaración y definición.
- Efectos secundarios.
- Precondiciones y errores.

Por ejemplo:

```cpp
bool scale_read_weight(float *weight_g);
```

plantea varias preguntas:

- Por qué devuelve `bool`.
- Por qué recibe un puntero.
- Quién reserva el `float`.
- Qué ocurre si no existe una lectura.
- Qué unidad utiliza.

### 8.5 Ámbito, duración y linkage

Estas tres ideas se confunden con frecuencia:

- **Ámbito:** dónde puede utilizarse un nombre en el código.
- **Duración de almacenamiento:** durante cuánto tiempo existe el objeto.
- **Linkage:** si el mismo nombre puede referirse a la misma entidad desde otras unidades de traducción.

`static` puede intervenir de manera diferente según el lugar:

```text
variable local static:
conserva el valor entre llamadas

variable o función de archivo static:
linkage interno
```

Lo estudiaremos con variables reales del antirrebote, temporización y módulos.

### 8.6 Punteros y referencias

Un puntero almacena una dirección. Permite:

- Entregar una variable para que una función escriba un resultado.
- Recorrer memoria o arrays.
- Representar recursos opcionales.
- Acceder a registros mapeados.
- Construir interfaces C.

Una referencia de C++ proporciona otra forma de referirse a un objeto existente.

No las trataremos como “magia” ni como equivalentes exactos a referencias de Python. Dibujaremos:

```text
objeto
→ dirección
→ puntero
→ desreferenciación
```

y estudiaremos validez, `nullptr`/`NULL`, constancia y vida del objeto.

### 8.7 Arrays, texto y buffers

La consola y los registros persistentes introducen:

- Arrays.
- Índices.
- Tamaño.
- Límites.
- Strings terminadas en cero en C.
- Buffers circulares.

Estudiaremos por qué escribir fuera de un array es peligroso y por qué el firmware evita memoria dinámica y la clase `String` en un ATmega328P con `2 KiB` de SRAM.

### 8.8 Preprocesador, cabeceras y unidades de traducción

Veremos:

- `#include`.
- Macros.
- Guardas de inclusión.
- Declaraciones en `.h`.
- Definiciones en `.c` o `.cpp`.
- Compilación separada.
- Enlazado.

Una cabecera no “copia un módulo completo”. El preprocesador inserta su texto, normalmente con declaraciones, y el linker relaciona esas declaraciones con las definiciones compiladas.

También estudiaremos cuándo una macro es apropiada y cuándo un `const`, `enum` o función ofrece más seguridad.

### 8.9 C y C++ en un mismo firmware

El proyecto combina ambos lenguajes.

Analizaremos:

- Extensiones `.c` y `.cpp`.
- Compiladores utilizados.
- Name mangling de C++.
- `extern "C"`.
- Tipos compatibles en interfaces.
- Diferencias entre objetos C++ y módulos procedurales C.

El objetivo no es convertir todo a un solo lenguaje, sino comprender las fronteras y elegir construcciones sencillas y predecibles.

### 8.10 Representación binaria y operaciones bit a bit

El acceso directo a periféricos necesita:

- Bits.
- Bytes.
- Binario y hexadecimal.
- Máscaras.
- Desplazamientos.
- AND, OR, XOR y NOT.
- Complemento a dos.
- Extensión de signo.

Por ejemplo, configurar un bit sin modificar los demás requiere una operación de lectura-modificación-escritura:

```text
leer registro
→ cambiar bits seleccionados
→ escribir resultado
```

El valor de 24 bits del HX711 permitirá estudiar extensión de signo hacia `int32_t`.

### 8.11 Aritmética, tipos y unidades

La conversión de cuentas a gramos introduce:

- División entera y división en coma flotante.
- Promoción de tipos.
- Redondeo.
- Overflow.
- Precisión.
- Signo.
- Comparación con cero.

Mantendremos las unidades visibles:

```cpp
uint32_t timeout_ms;
float reference_mass_g;
int32_t raw_counts;
```

El compilador no conoce estas unidades, pero el nombre y la documentación ayudan a evitar mezclas.

### 8.12 Modelo de ejecución embebido

Estudiaremos:

- Arranque y reset.
- Inicialización.
- `setup()`/`loop()`.
- `main()`.
- Superloop.
- Tareas cooperativas.
- Operaciones bloqueantes y no bloqueantes.
- Interrupciones.

Una CPU AVR ejecuta una secuencia de instrucciones. Los módulos no “funcionan a la vez” por existir en archivos diferentes. La concurrencia aparente surge del reparto rápido del tiempo y de las interrupciones.

### 8.13 Tiempo

El proyecto utiliza tiempo para:

- Antirrebote.
- Pulsaciones prolongadas.
- Timeouts del HX711.
- Parpadeos.
- Patrones de resultado.
- Base temporal del sistema.

Aprenderemos:

- Frecuencia de reloj.
- Temporizadores.
- Prescaler.
- Interrupción periódica.
- Contadores.
- Diferencias de tiempo.
- Overflow modular.
- Acceso atómico a valores multibyte.

No compararemos tiempos con expresiones vulnerables al desbordamiento sin entender por qué.

### 8.14 `volatile` y acceso atómico

`volatile` informa al compilador de que un objeto puede cambiar de una forma que el flujo normal no muestra, por ejemplo desde una interrupción.

No proporciona por sí solo:

- Exclusión mutua.
- Atomicidad.
- Orden completo entre tareas.
- Seguridad frente a condiciones de carrera.

En un AVR de 8 bits, leer un contador de 32 bits puede requerir varias instrucciones. Si una interrupción lo modifica entre medias, podemos obtener un valor incoherente. Estudiaremos las secciones críticas que protegen ese acceso.

### 8.15 Electrónica digital y GPIO

Aprenderemos:

- Entrada y salida.
- Pull-up.
- Activo en alto y activo en bajo.
- Registros `DDR`, `PORT` y `PIN`.
- Mapeo entre pines Arduino y puertos AVR.
- Corriente y límites de los pines.

Relacionaremos:

```cpp
digitalWrite(pin, HIGH);
```

con la operación equivalente en registros y con la tensión observada físicamente.

### 8.16 Protocolo del HX711 y diseño de drivers

El driver propio permitirá estudiar:

- Datasheet.
- Señales temporizadas.
- Bit banging.
- Disponibilidad de datos.
- Lectura de 24 bits.
- Selección de ganancia.
- Power-down.
- Timeouts.
- Códigos de error.
- Separación entre driver y plataforma.

También compararemos lo que ofrecía Bogde con la interfaz mínima necesaria para este producto.

### 8.17 Filtrado, tara, calibración e histéresis

Son operaciones distintas:

| Operación | Problema que resuelve |
| --- | --- |
| Promedio | Variación aleatoria de muestras |
| Tara | Offset o cero actual |
| Calibración | Relación entre cuentas y gramos |
| Histéresis | Oscilación de la decisión cerca del umbral |

Aprenderemos a no confundir una mejora numérica con una política de producto.

### 8.18 Antirrebote y eventos de botón

Un contacto mecánico puede producir varios cambios rápidos al pulsar una vez.

Estudiaremos:

- Lectura física.
- Estado observado.
- Estado estable.
- Tiempo de estabilidad.
- Flanco.
- Evento de pulsación.
- Pulsación prolongada.

El módulo de botón muestra cómo transformar una señal imperfecta en eventos útiles sin bloquear.

### 8.19 Máquinas de estados

Una máquina de estados representa:

- Estados posibles.
- Eventos.
- Transiciones.
- Acciones.
- Condiciones.

Se utilizará en calibración, patrones y políticas de arranque.

Aprenderemos a responder:

```text
¿en qué estado estamos?
¿qué evento ocurrió?
¿está permitida la transición?
¿qué debe ocurrir al entrar o salir?
```

### 8.20 Persistencia y EEPROM

La EEPROM introducirá:

- Direcciones.
- Layout.
- Lecturas y escrituras.
- Desgaste.
- `write` frente a `update`.
- Formato de registros.
- Versión.
- Magic value.
- CRC.
- Validación.
- Recuperación tras corte de alimentación.

Guardar bytes no basta. Debemos poder distinguir:

```text
registro válido
```

de:

```text
contenido antiguo, incompleto o corrupto
```

### 8.21 Arquitectura: módulos, drivers y HAL

Estudiaremos:

- Cohesión.
- Acoplamiento.
- Encapsulación.
- Interfaz.
- Implementación.
- Dependencia.
- Inversión de dependencias a escala pequeña.
- Driver.
- HAL.
- Aplicación.

La HAL no se presentará como una regla universal. Analizaremos el problema concreto que resolvió: permitir que la lógica superior dejase de depender directamente de Arduino.

### 8.22 Consola y comunicación serie

Aprenderemos:

- USART.
- Baud rate.
- Transmisión y recepción.
- Caracteres y números.
- Buffer.
- Ring buffer.
- Interrupciones.
- Política de entrada.
- Comandos.

La consola muestra por qué “recibir un byte” y “decidir qué orden representa” son responsabilidades distintas.

### 8.23 Pruebas

Estudiaremos:

- Caso de prueba.
- Arrange, act, assert.
- Fake.
- Dependencia controlada.
- Prueba unitaria.
- Prueba de integración.
- Validación física.
- Cobertura de comportamientos.
- Regresión.

No mediremos la utilidad solo por la cantidad de pruebas. Relacionaremos cada caso con el riesgo que reduce.

### 8.24 Git y proceso de ingeniería

El historial permite estudiar:

- Commits pequeños.
- Ramas.
- Merges.
- Tags.
- Diffs.
- Reverts.
- Trazabilidad.
- Versionado.

Git no se utilizará solo como copia de seguridad. Nos permitirá comparar decisiones y recuperar exactamente el contexto de una etapa.

### 8.25 Diagnóstico y pensamiento sistémico

Finalmente aprenderemos a localizar problemas por capas:

```text
mecánica
→ electrónica analógica
→ comunicación digital
→ conversión numérica
→ lógica
→ salida
```

Esta forma de diagnóstico es transferible al mezclador de leche, LoRa, STM32, ESP32 y automatización industrial.

### 8.26 Mapa de primera aparición

| Bloque | Conceptos que aparecen por primera vez con fuerza |
| --- | --- |
| Proyecto inicial | PlatformIO, compilación, `setup()`, `loop()`, GPIO, Serial |
| Camino hasta `v0.1` | Biblioteca, lecturas, variables, tara, calibración, botón, histéresis |
| `v0.2` | Cabeceras, módulos, interfaces, `static`, encapsulación |
| `v0.3` | FSM, EEPROM, validación, persistencia |
| `v0.4` | Tiempo no bloqueante y estado visual |
| `v0.5` | C, punteros, bits, protocolo y driver |
| `v0.6` | HAL e interfaces de plataforma |
| `v0.7–v0.10` | Pruebas, fakes y aislamiento |
| `v0.8–v0.16` | Registros, interrupciones, atomicidad, UART y entrypoint |
| `v1.0` | Integración y release |
| `v1.1` | Política segura, CRC, layout EEPROM y recuperación |
| `v1.2` | Cooperación, split-phase, deadlines y tests integrales de aplicación |
| `v1.3` | Códigos de fallo, recovery acotado, watchdog y clasificación persistente |

### 8.27 Comprobación del apartado

No necesitamos dominar ya todos los conceptos. Sí deberíamos poder:

1. Ubicar C, C++, Arduino, PlatformIO y AVR-LibC en capas diferentes.
2. Explicar por qué un concepto puede introducirse varias veces con distinta profundidad.
3. Distinguir ámbito, duración y linkage.
4. Identificar para qué sirven punteros, cabeceras y tipos de tamaño fijo.
5. Explicar por qué registros e interrupciones necesitan operaciones bit a bit y atomicidad.
6. Diferenciar tara, calibración, filtrado e histéresis.
7. Relacionar máquinas de estados con operaciones no bloqueantes.
8. Explicar qué problema resuelven HAL, fakes y pruebas.
9. Reconocer que guardar datos en EEPROM requiere un formato validable.
10. Entender que el diagnóstico debe seguir la cadena física y lógica.

## 9. Roadmap de estudio

El roadmap debe responder dos preguntas distintas:

```text
¿qué estudiaremos en todo el recorrido?
```

y:

```text
¿qué hacemos exactamente después de esta lección?
```

La respuesta inmediata es:

```text
terminar y revisar la Lección 00
→ estudiar el commit inicial e509f93
→ reconstruir el camino commit a commit hasta v0.1
```

No empezaremos directamente por `v0.2` ni por el firmware final.

### 9.1 Reglas del roadmap

1. Se parte siempre de referencias reales de producción.
2. Los tags definen grandes hitos.
3. Dentro de cada hito se estudian los commits relevantes en orden.
4. Los merges y commits documentales se explican, aunque no todos necesiten una lección independiente.
5. Cada lección introduce solo los conceptos necesarios para comprender su etapa.
6. Un tema vuelve a aparecer cuando puede estudiarse a mayor profundidad.
7. No se avanza por completar números, sino por adquirir comprensión verificable.
8. Si encontramos un error, el roadmap puede adaptarse.

### 9.2 Fase 0 — Construir el mapa

#### Lección 00 — Visión global del proyecto

Referencia principal:

```text
historial completo hasta v1.3-fault-recovery-and-watchdog
```

Objetivos:

- Comprender producto, hardware, medida, arquitectura y evolución.
- Distinguir producción y estudio.
- Definir el método.
- Conocer el recorrido posterior.

Resultado:

```text
podemos situar cada concepto,
aunque todavía no sepamos implementarlo
```

### 9.3 Fase 1 — Primer programa y producto mínimo

#### Lección 01 — Proyecto inicial con PlatformIO

Referencia:

```text
e509f93 — Create initial PlatformIO project for Arduino Nano
```

Es la primera lección posterior a esta visión global.

Estudiaremos desde cero:

- Qué archivos crea PlatformIO.
- Qué significa `platformio.ini`.
- Plataforma, placa y framework.
- Qué es `src/main.cpp`.
- `#include <Arduino.h>`.
- Funciones `setup()` y `loop()`.
- Llaves, paréntesis, punto y coma y comentarios.
- `pinMode()`, `digitalWrite()`, `Serial.begin()` y `delay()`.
- `LED_BUILTIN`, `OUTPUT`, `HIGH` y `LOW`.
- Compilación, carga, reset y ejecución.
- Por qué el LED parpadea.
- Por qué `loop()` vuelve a comenzar.

Prácticas:

- Compilar el commit original.
- Cargarlo en el Nano.
- Cambiar el intervalo.
- Predecir el comportamiento antes de ejecutar.
- Dibujar el flujo de una iteración.

Esta etapa es deliberadamente pequeña. Permite aprender la forma de estudiar antes de añadir el HX711.

#### Lección 02 — Camino hasta `v0.1-minimal-functional`

La lección se dividirá en fichas de commit:

| Orden | Commit | Pregunta principal |
| ---: | --- | --- |
| 1 | `24c0544` | ¿Cómo declara PlatformIO una dependencia? |
| 2 | `9a88a45` | ¿Cómo obtenemos lecturas brutas del HX711? |
| 3 | `32e2abd` | ¿Qué es la tara y cómo aparecen las cuentas netas? |
| 4 | `09df97f` | ¿Cómo calculamos interactivamente un factor? |
| 5 | `3a9749a` | ¿Cómo pasamos del experimento a una medida normal? |
| 6 | `25855fb` | ¿Cómo convertimos un pulsador con rebote en una acción? |
| 7 | `ea5ddd6` | ¿Cómo clasificamos la masa y aplicamos histéresis? |

Hito final:

```text
v0.1-minimal-functional
```

Conceptos principales:

- Objetos y métodos de la biblioteca de Bogde.
- Lecturas brutas.
- Tara.
- Calibración.
- Variables y tipos.
- Entrada activa en bajo.
- Antirrebote.
- Umbrales.
- Histéresis.
- Flujo monolítico.

Resultado:

```text
comprendemos el primer producto funcional completo
y también por qué todavía es difícil mantenerlo
```

### 9.4 Fase 2 — Organizar y completar el comportamiento de producto

#### Lección 03 — Arquitectura modular

Referencia final:

```text
v0.2-structured-bogde
```

Recorreremos los commits que:

- Extraen configuración.
- Extraen `level_indicator`.
- Introducen el merge intermedio.
- Extraen `scale`.
- Extraen `app`.

Conceptos:

- `.h` frente a `.cpp`.
- Declaración y definición.
- Unidad de traducción.
- Interfaz.
- Encapsulación.
- `static`.
- Dependencias.
- Refactorización sin cambio funcional.

Pregunta final:

```text
¿cómo sabemos que el producto hace lo mismo
aunque el código se haya repartido?
```

#### Lección 04 — Calibración persistente

Referencia:

```text
v0.3-persistent-calibration
```

Estudiaremos:

- Factor modificable en ejecución.
- EEPROM.
- Flujo por consola.
- Botón físico.
- Máquina de estados.
- LED compartidos.
- Cancelación.
- Señalización de resultado.
- Uso de `F()` y reducción de SRAM.

#### Lección 05 — Aviso `VERY_LOW`

Referencia:

```text
v0.4-very-low-warning
```

Estudiaremos:

- Cuarto estado con tres LED.
- Diferencia entre estado y representación.
- Parpadeo.
- Tiempo no bloqueante.
- Integración con histéresis.

### 9.5 Fase 3 — Controlar las dependencias

#### Lección 06 — Driver HX711 propio

Referencia:

```text
v0.5-custom-hx711-driver
```

Bloques:

- Leer el datasheet.
- Diseñar la interfaz.
- Inicializar.
- Comprobar disponibilidad.
- Añadir timeout.
- Leer y extender 24 bits con signo.
- Seleccionar ganancia.
- Controlar power-down.
- Integrar en `scale`.
- Eliminar Bogde.

Conceptos:

- C.
- Punteros.
- Tipos de tamaño fijo.
- Operaciones bit a bit.
- Protocolo temporizado.
- Códigos de error.
- Driver frente a aplicación.

#### Lección 07 — HAL del proyecto

Referencia:

```text
v0.6-project-hal
```

Estudiaremos:

- Interfaz GPIO.
- Tiempo.
- Secciones críticas.
- Backend Arduino.
- Migración de consumidores.
- Separación entre driver y plataforma.

Pregunta final:

```text
¿puede la lógica superior dejar de conocer
si debajo existe Arduino o AVR directo?
```

### 9.6 Fase 4 — Verificar en el ordenador

#### Lección 08 — Pruebas nativas

Referencia:

```text
v0.7-native-unit-tests
```

Estudiaremos:

- Entorno `native`.
- Unity.
- Fakes.
- Pruebas de botón.
- Pruebas del driver.
- Pruebas de nivel.
- Pruebas de indicadores.
- Casos normales, límites y errores.

#### Lección 11 — Pruebas nativas de `scale`

Referencia:

```text
v0.10-native-scale-tests
```

La numeración salta aquí porque las lecciones 09 y 10 siguen el orden real de los tags. Esta lección amplía:

- Fake del driver HX711.
- Inicialización.
- Tara.
- Lecturas netas.
- Factores.
- Conversión a masa.
- Propagación de errores.

### 9.7 Fase 5 — Sustituir Arduino periférico a periférico

#### Lección 09 — GPIO AVR directo

Referencia:

```text
v0.8-avr-gpio-backend
```

Conceptos:

- Puertos.
- Registros `DDR`, `PORT` y `PIN`.
- Máscaras.
- Mapeo de pines.
- Selección de backend en PlatformIO.

#### Lección 10 — Base de tiempo AVR

Referencia:

```text
v0.9-avr-timebase
```

Conceptos:

- Timer1.
- Frecuencia.
- Prescaler.
- Compare match.
- ISR.
- `volatile`.
- Acceso atómico.
- Delay de microsegundos.

#### Lección 12 — HAL de almacenamiento

Referencia:

```text
v0.11-calibration-storage-hal
```

Conceptos:

- Backend Arduino de EEPROM.
- Serialización explícita.
- Registro de calibración.
- Versión y validación.
- Pruebas de almacenamiento.

#### Lección 13 — EEPROM AVR directa

Referencia:

```text
v0.12-direct-avr-eeprom
```

Conceptos:

- Registros de EEPROM.
- Secuencia de escritura.
- Secciones críticas.
- `update` frente a escritura incondicional.
- Desgaste.

#### Lección 14 — Abstracción de consola

Referencia:

```text
v0.13-console-abstraction
```

Conceptos:

- Separar texto, formato y transporte.
- Interfaz serie.
- Conversión de números.
- Pruebas de formato y entrada.

#### Lección 15 — USART AVR directa

Referencia:

```text
v0.14-direct-avr-uart
```

Conceptos:

- Baud rate.
- Registros USART0.
- Transmisión.
- Recepción por interrupción.
- Ring buffer.
- Política de descarte.

#### Lección 16 — Eliminar `delay()` de la aplicación

Referencia:

```text
v0.15-remove-arduino-delay
```

Aquí distinguiremos:

```text
eliminar una dependencia de Arduino
```

de:

```text
rediseñar una operación bloqueante
```

La versión cambia quién proporciona la espera, pero conserva intencionadamente el comportamiento temporal.

#### Lección 17 — Punto de entrada AVR

Referencia:

```text
v0.16-direct-avr-entrypoint
```

Conceptos:

- Reset.
- Runtime de C/C++.
- Inicialización global.
- `main()`.
- Inicialización de la HAL.
- Interrupciones.
- Bucle infinito.
- Eliminación del core Arduino del camino de producción.

### 9.8 Fase 6 — Integración, release y seguridad

#### Lección 18 — Prototipo funcional `v1.0`

Referencia:

```text
v1.0-functional-prototype
```

No añadirá una gran función nueva. Estudiará:

- Integración.
- Criterios de release.
- Matriz de validación.
- Memoria.
- Documentación.
- Significado de una versión `1.0`.

#### Lección 19 — Tara segura al arrancar

Referencia:

```text
v1.1-safe-startup-tare
```

Estudiaremos:

- El escenario de pérdida de alimentación con carga.
- Mecanismo frente a política.
- Offset persistente.
- Registro con versión y CRC.
- Layout de EEPROM.
- Estado `TARE_REQUIRED`.
- Pulsación deliberada de tres segundos.
- Comandos de servicio.
- Rollback ante error.
- Validación automática y física.

Esta lección establece la política segura que `v1.2` conservará durante el
rediseño cooperativo.

#### Lección 20 — Aplicación cooperativa no bloqueante

Referencia:

```text
v1.2-non-blocking-application
```

Estudiaremos:

- Qué significa no bloqueante en un superloop bare-metal.
- Estados de aplicación y recolector incremental.
- Operaciones start/update/take/cancel.
- Arranque por readiness y timeout total.
- Tara y calibración con cero o una muestra por iteración.
- Persistencia antes de aplicar candidatos.
- Prioridad de cancelación y deadlines exactos.
- Política de entradas durante estados ocupados.
- Supresión de pulsaciones a través del debounce.
- Tests integrales con fakes y validación física.

Esta lección prepara la supervisión de fallos sin abandonar el modelo
cooperativo.

#### Lección 21 — Recuperación de fallos y watchdog

Referencia:

```text
v1.3-fault-recovery-and-watchdog
```

Estudiaremos:

- detección, código, política, recovery y fallo terminal;
- lectura triestado y readiness deadline;
- backoff, power cycle y tres intentos;
- conservación de commits de tara y calibración;
- entradas e indicadores durante recovery;
- clasificación de registros persistentes;
- `.init3`, `.noinit`, `MCUSR` y watchdog;
- validación nativa, build, osciloscopio y hardware;
- A/B y wear leveling como laboratorio educativo separado.

Esta lección cierra el recorrido del firmware estable actual.

### 9.9 Vista completa

| Lección | Referencia final | Tema central |
| ---: | --- | --- |
| 00 | `v1.3` como mapa | Visión global |
| 01 | `e509f93` | PlatformIO y primer programa |
| 02 | `v0.1` | Producto mínimo |
| 03 | `v0.2` | Módulos |
| 04 | `v0.3` | Calibración persistente |
| 05 | `v0.4` | `VERY_LOW` y tiempo |
| 06 | `v0.5` | Driver HX711 |
| 07 | `v0.6` | HAL |
| 08 | `v0.7` | Pruebas nativas |
| 09 | `v0.8` | GPIO AVR |
| 10 | `v0.9` | Timer AVR |
| 11 | `v0.10` | Pruebas de `scale` |
| 12 | `v0.11` | HAL de almacenamiento |
| 13 | `v0.12` | EEPROM AVR |
| 14 | `v0.13` | Consola |
| 15 | `v0.14` | USART AVR |
| 16 | `v0.15` | Espera sin Arduino |
| 17 | `v0.16` | `main()` AVR |
| 18 | `v1.0` | Integración |
| 19 | `v1.1` | Arranque seguro |
| 20 | `v1.2` | Aplicación cooperativa |
| 21 | `v1.3` | Recuperación y watchdog |

Los nombres cortos de esta tabla son orientativos. En cada lección se registrará el tag completo.

### 9.10 Qué haremos con todos los commits

Dentro de cada lección mantendremos una tabla de commits:

| Commit | Tipo | ¿Se estudia en detalle? | Motivo |
| --- | --- | --- | --- |
| Implementación | Código | Sí | Introduce comportamiento o conceptos |
| Refactor | Código | Sí | Cambia estructura y dependencias |
| Test | Prueba | Sí | Introduce una forma de verificación |
| Documentación | Documental | Resumen o detalle según valor | Conserva decisiones |
| Merge | Integración | Se explica | Une una línea de trabajo |
| Revert/reapply | Historia | Se explica | Enseña cómo se corrigió el historial |

Así no ignoraremos el historial, pero tampoco repetiremos línea por línea un commit que solo actualiza una cifra ya explicada.

### 9.11 Ritmo recomendado

Cada ficha puede necesitar más de una sesión:

```text
sesión A:
contexto, diff y conceptos

sesión B:
código anotado y ejecución

sesión C:
ejercicios, pruebas y resumen
```

El ritmo correcto no se mide por número de commits por día. Se mide por la capacidad de:

- Predecir el comportamiento.
- Explicar el código.
- Modificarlo de forma controlada.
- Diagnosticar un error.
- Relacionarlo con el hardware.

### 9.12 Paso que sigue a esta lección

La secuencia prevista al cerrar la Lección 00 es:

1. Guardar sus cambios en la rama `lesson/00-project-overview`.
2. Revisar el renderizado en GitHub.
3. Integrarla en `main` cuando esté conforme.
4. Crear la rama:

   ```text
   lesson/01-initial-platformio-project
   ```

5. Crear `lessons/01-initial-platformio-project/README.md`.
6. Tomar como referencia `e509f93`.
7. Compilar y ejecutar el programa original antes de comentarlo.
8. Construir la explicación siguiendo la plantilla del apartado 7.

La pregunta principal de la Lección 01 es:

```text
¿cómo pasa un archivo main.cpp
a hacer parpadear físicamente el LED del Nano?
```

### 9.13 Qué no forma parte todavía del roadmap de estudio estable

El repositorio de producción propone trabajos futuros, como robustez de
medida, configuración de campo, alimentación, mecánica, nuevos ADC y LoRa.

No los convertiremos aún en lecciones históricas porque todavía no forman parte
de un tag estable posterior a `v1.3`.

Cuando exista una versión implementada y validada:

```text
nuevo hito de producción
→ nueva referencia
→ ampliación del roadmap educativo
```

Esto evita documentar como realizado algo que todavía es una intención.

### 9.14 Comprobación del apartado

Deberíamos poder:

1. Identificar la Lección 01 como el paso inmediatamente posterior.
2. Explicar por qué empieza en `e509f93`.
3. Enumerar el camino de commits hasta `v0.1`.
4. Distinguir las fases de producto, arquitectura, dependencias, pruebas, AVR e integración.
5. Ubicar cada tag estable dentro de una lección.
6. Explicar cómo se tratarán commits documentales, merges y reverts.
7. Justificar por qué el roadmap termina actualmente en `v1.3`.
8. Describir qué trabajo práctico cierra una ficha.

## 10. Comprobación de comprensión

Esta comprobación no busca memorizar nombres de funciones. Busca verificar que el mapa mental es coherente.

Conviene responder primero sin consultar el texto. Después se puede utilizar la guía de respuestas para detectar qué relación necesita otra lectura.

### 10.1 Nivel 1 — Vocabulario y componentes

1. ¿Qué diferencia física existe entre masa y peso?
2. ¿Por qué el proyecto se denomina indicador de nivel si mide fuerza?
3. ¿Qué es un transductor?
4. ¿Qué producen las galgas cuando se deforma la célula?
5. ¿Qué significan `E+`, `E−`, `A+` y `A−`?
6. ¿Qué dos funciones principales integra el HX711?
7. ¿Qué es una cuenta del ADC?
8. ¿Qué diferencia existe entre Arduino Nano y ATmega328P?
9. ¿Qué función cumple PlatformIO?
10. ¿Qué función cumplía la biblioteca de Bogde?
11. ¿Qué es la tara?
12. ¿Qué es el factor de calibración?
13. ¿Qué es la histéresis?
14. ¿Qué es un evento de botón?
15. ¿Qué diferencia existe entre flash, SRAM y EEPROM?
16. ¿Qué es un driver?
17. ¿Qué es una HAL?
18. ¿Qué es un superloop?
19. ¿Qué es un commit?
20. ¿Qué diferencia existe entre una rama y un tag?

### 10.2 Nivel 2 — Reconstruir el flujo

#### Ejercicio A — De la carga al LED

Ordena y explica:

```text
estado MEDIUM
lectura bruta
fuerza
tensión diferencial
masa calibrada
deformación
lectura neta
patrón de LED
cambio de resistencia
conversión ADC
```

#### Ejercicio B — Cálculo

Datos:

```text
lectura bruta = −104 318 cuentas
offset         = −172 702 cuentas
factor         = 45.589332 cuentas/g
```

Calcula:

1. Lectura neta.
2. Masa aproximada.
3. Unidad de cada resultado.

#### Ejercicio C — Histéresis

Supongamos:

```text
LOW → MEDIUM: 1 000 g o más
MEDIUM → LOW: menos de 980 g
```

Indica el estado resultante:

1. Estado anterior `LOW`, medida `990 g`.
2. Estado anterior `MEDIUM`, medida `990 g`.
3. Estado anterior `LOW`, medida `1 005 g`.
4. Estado anterior `MEDIUM`, medida `975 g`.

Explica por qué una misma medida puede producir decisiones distintas.

#### Ejercicio D — Pulsador activo en bajo

Explica el recorrido:

```text
dedo
→ contacto
→ tensión del pin
→ lectura lógica
→ antirrebote
→ evento
→ decisión de app
```

¿Por qué pulsar no equivale simplemente a ejecutar una función?

### 10.3 Nivel 3 — Razonamiento de arquitectura

1. ¿Por qué el driver HX711 no debería conocer `VERY_LOW`?
2. ¿Por qué `button` no debería iniciar por sí mismo la calibración?
3. ¿Por qué `scale` recibe cuentas y entrega masa?
4. ¿Por qué un módulo de LED puede representar varios estados con el mismo LED?
5. ¿Por qué la aplicación necesita coordinar módulos que ya funcionan individualmente?
6. ¿Qué ventaja aportó `v0.2` sin añadir una función visible?
7. ¿Por qué se creó una HAL antes de implementar todos los periféricos AVR?
8. ¿Por qué una prueba con un fake no valida el montaje mecánico?
9. ¿Por qué eliminar `delay()` de Arduino no convierte automáticamente una operación en no bloqueante?
10. ¿Por qué PlatformIO sigue siendo útil después de eliminar Arduino Core?

### 10.4 Nivel 4 — Diagnóstico

Para cada síntoma, indica primero la etapa que comprobarías y qué dato observarías.

#### Caso 1

Al añadir masa, las cuentas cambian en sentido negativo.

Preguntas:

- ¿Es necesariamente un fallo?
- ¿Qué conexiones y parámetro revisarías?

#### Caso 2

La lectura vuelve correctamente a `0 g` después de quitar la carga, pero `1 500 g` conocidos se muestran como `1 250 g`.

Preguntas:

- ¿Parece un problema de tara o de escala?
- ¿Qué cálculo revisarías?

#### Caso 3

La masa mostrada es estable, pero el LED cambia rápidamente cerca de un límite.

Preguntas:

- ¿Qué etapa ya parece correcta?
- ¿Qué mecanismo lógico revisarías?

#### Caso 4

Al reiniciar con contenido, el dispositivo indica `0 g`.

Preguntas:

- ¿Puede estar funcionando correctamente el mecanismo de tara?
- ¿Qué política de producto es peligrosa?
- ¿Qué hito corrigió el problema?

#### Caso 5

Todas las pruebas nativas pasan, pero la lectura real varía al tocar el cable.

Preguntas:

- ¿Contradice esto las pruebas?
- ¿Qué partes físicas revisarías?

### 10.5 Nivel 5 — Historia del proyecto

Relaciona el hito con su problema principal:

| Hito | Problema |
| --- | --- |
| `v0.1-minimal-functional` | A. Arranque inseguro con contenido |
| `v0.2-structured-bogde` | B. Dependencia directa de Arduino |
| `v0.3-persistent-calibration` | C. Demostrar el producto |
| `v0.4-very-low-warning` | D. Dependencia de Bogde |
| `v0.5-custom-hx711-driver` | E. Código monolítico |
| `v0.6-project-hal` | F. Calibración que requiere recompilar o se pierde |
| `v0.7-native-unit-tests` | G. No distinguir un nivel crítico |
| `v0.16-direct-avr-entrypoint` | H. Necesidad de verificar lógica sin hardware |
| `v1.0-functional-prototype` | I. Core Arduino todavía controla el punto de entrada |
| `v1.1-safe-startup-tare` | J. Cerrar el primer prototipo completo |
| `v1.2-non-blocking-application` | K. Pausas de varios segundos durante muestreo |

### 10.6 Prácticas recomendadas antes de la Lección 01

No requieren escribir todavía el firmware completo.

#### Práctica 1 — Dibujar el sistema

Dibuja cinco bloques:

```text
recipiente
célula
HX711
ATmega328P
LED
```

Une los bloques e indica qué magnitud viaja por cada unión.

#### Práctica 2 — Clasificar responsabilidades

Clasifica estas decisiones:

- Generar un pulso SCK.
- Restar el offset.
- Decidir `MEDIUM`.
- Detectar una pulsación estable.
- Guardar un registro.
- Mostrar un error.
- Configurar `D5` como salida.

Categorías:

```text
driver
scale
button
level_indicator
storage
app
HAL
```

#### Práctica 3 — Explicación oral

Sin utilizar vocabulario técnico innecesario, explica a otra persona:

```text
por qué una pieza metálica deformada
puede terminar encendiendo un LED
```

Después repite la explicación utilizando los términos:

```text
galga
puente
tensión diferencial
ADC
tara
factor
histéresis
estado
```

La primera explicación comprueba la intuición. La segunda comprueba el modelo técnico.

### 10.7 Guía de respuestas

#### Respuestas del nivel 1

1. La masa es cantidad de materia; el peso es la fuerza gravitatoria `F = m·g`.
2. La fuerza se convierte en masa y esa masa se clasifica en estados asociados al nivel.
3. Un dispositivo que transforma una magnitud física en otra representación.
4. Cambios pequeños de resistencia que desequilibran el puente.
5. Excitación positiva/negativa y señal diferencial positiva/negativa.
6. Amplificación y conversión analógico-digital.
7. Un código numérico producido por la conversión; no es todavía un gramo.
8. El Nano es la placa; el ATmega328P es el microcontrolador que ejecuta el programa.
9. Configura y coordina compilación, dependencias, carga y entornos.
10. Implementaba el protocolo del HX711 mediante una API C++.
11. Elegir qué lectura se considera cero.
12. Relación entre cambio de cuentas y masa.
13. Usar límites de entrada y salida diferentes para evitar oscilación.
14. Una acción lógica producida una vez después de validar la señal física.
15. Programa, datos de ejecución y datos persistentes, respectivamente.
16. Software que controla un dispositivo mediante su protocolo.
17. Interfaz que separa lógica superior de detalles de plataforma.
18. Bucle principal que actualiza cooperativamente el sistema.
19. Estado guardado del repositorio con identidad y relación histórica.
20. La rama se mueve al añadir commits; el tag identifica establemente un commit.

#### Respuesta del ejercicio A

```text
fuerza
→ deformación
→ cambio de resistencia
→ tensión diferencial
→ conversión ADC
→ lectura bruta
→ lectura neta
→ masa calibrada
→ estado MEDIUM
→ patrón de LED
```

#### Respuesta del ejercicio B

```text
lectura neta =
−104 318 − (−172 702)
= 68 384 cuentas

masa =
68 384 / 45.589332
≈ 1 500 g
```

#### Respuesta del ejercicio C

1. `LOW`.
2. `MEDIUM`.
3. `MEDIUM`.
4. `LOW`.

Entre `980 g` y `1 000 g` se conserva el estado anterior.

#### Orientación del nivel 3

1. Porque el driver solo debe conocer el protocolo del HX711.
2. Porque el significado del evento depende del estado global.
3. Porque encapsula tara y calibración.
4. Porque el tiempo permite patrones distintos sobre una misma salida.
5. Porque el comportamiento del producto surge de su secuencia y sus políticas.
6. Redujo acoplamiento y preparó cambios verificables.
7. Para crear primero una frontera estable y sustituir después la implementación.
8. Porque controla software, no fuerza, ruido ni montaje.
9. Una función de espera propia puede seguir deteniendo el flujo hasta terminar.
10. Porque sigue gestionando construcción, entornos, dependencias y carga.

#### Orientación del nivel 4

- **Caso 1:** puede ser solo polaridad. Revisar `A+`/`A−` y signo del factor.
- **Caso 2:** la tara parece correcta; revisar el factor de calibración.
- **Caso 3:** la medida parece correcta; revisar histéresis y estado anterior.
- **Caso 4:** el mecanismo puede tarar correctamente en un momento incorrecto; lo corrige `v1.1-safe-startup-tare`.
- **Caso 5:** no existe contradicción; revisar cableado, conexión, apantallamiento, esfuerzos mecánicos y alimentación.

#### Respuesta del nivel 5

```text
v0.1  → C
v0.2  → E
v0.3  → F
v0.4  → G
v0.5  → D
v0.6  → B
v0.7  → H
v0.16 → I
v1.0  → J
v1.1  → A
v1.2  → K
```

### 10.8 Criterio para continuar

El criterio para comenzar la Lección 01 consiste en poder explicar, sin
memorizar frases:

- Qué problema resuelve el producto.
- Qué hace cada bloque físico.
- Cómo se transforma la medida.
- Por qué existen módulos.
- Cómo evolucionó el proyecto.
- Cómo estudiaremos el historial.
- Qué referencia viene a continuación.

No es necesario saber programar ya el driver, la HAL o la USART. Esas capacidades se construirán en su etapa.

La pregunta que abre la Lección 01 es:

```text
¿cómo se convierte el pequeño programa del commit e509f93
en instrucciones que ejecuta el ATmega328P
y en un LED que parpadea físicamente?
```

La lección desarrollada está disponible en
[`../01-initial-platformio-project/README.md`](../01-initial-platformio-project/README.md).
