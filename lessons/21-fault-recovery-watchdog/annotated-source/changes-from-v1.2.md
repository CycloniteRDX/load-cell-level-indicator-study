# Mapa de cambios entre `v1.2` y `v1.3`

## Flujo principal

```text
v1.2: detectar -> APP_STATE_FAULT

v1.3: detectar
      -> código estable
      -> política
      -> safe state
      -> recovery acotado o terminal
```

## `scale`

Antes, `scale_try_read_weight()` devolvía `bool`. Ahora devuelve tres estados.
También aparece `scale_recover()`, que cancela el recolector y llama
power-down/power-up sin esperar la siguiente conversión.

## `app`

El estado `FAULT` se divide en BACKOFF, WAIT_FOR_SCALE y TERMINAL. Se añaden:

- código activo;
- contexto startup/runtime;
- contador de intentos;
- tiempo de entrada a cada fase;
- ventana de health durante normal;
- destino seguro tras recovery.

La entrada al fallo cancela trabajo parcial y descarta entradas. La salida
exitosa reserva la iteración actual.

## Persistencia

Los loaders dejan de responder solo sí/no. Ausencia, corrupción y fallo real de
acceso reciben diagnósticos y políticas diferentes. El formato EEPROM no
cambia y no hay migración.

## Watchdog

El backend captura flags temprano y desactiva el watchdog heredado. Los entry
points lo habilitan después de `app_init()` y lo alimentan después de cada
`app_update()`.

## Validación deliberada

Dos builds adicionales insertan un bloqueo intencionado justo antes del feed.
El módulo de trigger exige una liberación previa de D4 y D8 para impedir un
ciclo de resets al mantenerlos pulsados.

## Pruebas

El inventario pasa de 12 a 13 suites y termina en 307 tests. Los tests nativos
fijan lógica; la validación física demuestra watchdog, `PD_SCK`, pull-up,
interrupciones transaccionales y ausencia de replay de entradas.

## Lo que no cambia

- protocolo HX711 básico;
- layouts de tara y calibración;
- política de no hacer tara automática;
- modelo cooperativo de muestreo;
- ausencia de heap y RTOS;
- umbrales y factor de referencia de compilación.
