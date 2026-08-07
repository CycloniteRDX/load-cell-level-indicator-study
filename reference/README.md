# Índice de referencia

Esta carpeta funciona como índice transversal de los conceptos de C, C++, AVR
y arquitectura embebida estudiados en el proyecto.

Las explicaciones completas permanecen dentro de las lecciones en las que cada
concepto aparece dentro de un contexto real. Este índice permite localizarlas
sin duplicar el contenido ni mantener un segundo manual separado.

## Cómo utilizar este índice

1. Localiza el concepto que quieres repasar.
2. Abre la lección principal para leer su explicación.
3. Consulta los ejemplos enlazados dentro de `annotated-source/`.
4. Utiliza el commit o tag indicado por la lección si necesitas compilar el
   firmware original.

## Conceptos y lecciones

| Concepto | Lección principal | Ejemplos en la fuente anotada |
| --- | --- | --- |
| Sintaxis básica, variables, funciones y flujo de ejecución | [Lecciones 01 y 02](../lessons/01-initial-platformio-project/README.md) | [`main.cpp`](../lessons/01-initial-platformio-project/annotated-source/main.cpp) |
| Cabeceras, unidades de traducción, `static`, linkage y módulos | [Lección 03](../lessons/03-modular-architecture/README.md) | [`app.h`](../lessons/03-modular-architecture/annotated-source/app.h) y [`app.cpp`](../lessons/03-modular-architecture/annotated-source/app.cpp) |
| Máquinas de estados, calibración y persistencia | [Lección 04](../lessons/04-persistent-calibration/README.md) | [`app.cpp`](../lessons/04-persistent-calibration/annotated-source/app.cpp) y [`calibration_storage.cpp`](../lessons/04-persistent-calibration/annotated-source/calibration_storage.cpp) |
| Histéresis, estados visuales y tiempo no bloqueante | [Lección 05](../lessons/05-very-low-warning/README.md) | [`level_indicator.cpp`](../lessons/05-very-low-warning/annotated-source/level_indicator.cpp) y [`operation_indicator.cpp`](../lessons/05-very-low-warning/annotated-source/operation_indicator.cpp) |
| Punteros, códigos de error, máscaras de bits y drivers | [Lección 06](../lessons/06-custom-hx711-driver/README.md) | [`hx711_driver.h`](../lessons/06-custom-hx711-driver/annotated-source/hx711_driver.h) y [`hx711_driver.c`](../lessons/06-custom-hx711-driver/annotated-source/hx711_driver.c) |
| HAL e interoperabilidad entre C y C++ | [Lección 07](../lessons/07-hardware-abstraction/README.md) | [`hal_gpio.h`](../lessons/07-hardware-abstraction/annotated-source/hal_gpio.h) y [`hx711_platform.c`](../lessons/07-hardware-abstraction/annotated-source/hx711_platform.c) |
| Tests nativos, fakes y aislamiento de dependencias | [Lecciones 08 y 11](../lessons/08-native-unit-tests/README.md) | [Test de `button`](../lessons/08-native-unit-tests/annotated-source/test/test_button/test_main.cpp) y [test de `scale`](../lessons/11-native-scale-tests/annotated-source/test/test_scale/test_main.cpp) |
| GPIO, registros AVR y máscaras | [Lección 09](../lessons/09-avr-gpio/README.md) | [`hal_gpio_avr.c`](../lessons/09-avr-gpio/annotated-source/hal_gpio_avr.c) |
| Timer1, interrupciones, `volatile` y acceso atómico | [Lección 10](../lessons/10-avr-timebase/README.md) | [`hal_time_avr.c`](../lessons/10-avr-timebase/annotated-source/hal_time_avr.c) y [`hal_critical_avr.c`](../lessons/10-avr-timebase/annotated-source/hal_critical_avr.c) |
| Serialización, registros persistentes y CRC | [Lecciones 12 y 13](../lessons/12-storage-hal/README.md) | [`calibration_record.cpp`](../lessons/12-storage-hal/annotated-source/calibration_record.cpp) y [`hal_storage_avr.c`](../lessons/13-avr-eeprom/annotated-source/hal_storage_avr.c) |
| Consola, USART, interrupciones de recepción y ring buffer | [Lecciones 14 y 15](../lessons/14-console-abstraction/README.md) | [`console.c`](../lessons/14-console-abstraction/annotated-source/console.c) y [`hal_serial_avr.c`](../lessons/15-avr-uart/annotated-source/hal_serial_avr.c) |
| Esperas, dependencia de Arduino y comportamiento bloqueante | [Lección 16](../lessons/16-remove-arduino-delay/README.md) | [`hal_time_delay.c`](../lessons/16-remove-arduino-delay/annotated-source/hal_time_delay.c) |
| Runtime de C/C++, `main()` y arranque bare-metal | [Lección 17](../lessons/17-bare-metal-entrypoint/README.md) | [`main_avr.cpp`](../lessons/17-bare-metal-entrypoint/annotated-source/main_avr.cpp) |
| Tara persistente y arranque seguro | [Lección 19](../lessons/19-safe-startup-tare/README.md) | [`tare_record.cpp`](../lessons/19-safe-startup-tare/annotated-source/tare_record.cpp) y [`tare_storage.cpp`](../lessons/19-safe-startup-tare/annotated-source/tare_storage.cpp) |

## Criterio para añadir referencias

Se creará un documento independiente dentro de `reference/` solamente cuando
un concepto necesite una explicación transversal que no pueda localizarse
cómodamente mediante este índice.

Hasta entonces, la lección donde aparece el concepto por primera vez seguirá
siendo su explicación principal.