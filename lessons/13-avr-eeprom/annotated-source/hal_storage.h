/*
 * COPIA DIDÁCTICA DE v0.12-direct-avr-eeprom
 *
 * Esta cabecera define la frontera común entre la política de persistencia y
 * el dispositivo físico. El contrato trabaja con rangos de bytes; no conoce
 * EEPROM, registros de calibración, float, CRC ni Arduino.
 *
 * size_t representa direcciones, longitudes y capacidades porque es el tipo
 * estándar capaz de describir el tamaño de cualquier objeto accesible en la
 * plataforma. uint8_t hace explícito que la unidad transferida es un byte.
 * extern "C" evita que un compilador C++ modifique los nombres de los símbolos
 * y permite que hal_storage_avr.c, escrito en C, implemente esta misma API
 * aunque calibration_storage.cpp sea una unidad C++.
 */
#ifndef HAL_STORAGE_H
#define HAL_STORAGE_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/*
 * Returns the number of addressable bytes provided
 * by the active non-volatile storage backend.
 */
size_t hal_storage_capacity(void);


/*
 * Reads length bytes beginning at address and copies
 * them into destination.
 *
 * Returns true when the complete operation succeeds.
 *
 * A zero-length operation succeeds without accessing
 * the storage backend.
 */
bool hal_storage_read(
    size_t address,
    uint8_t *destination,
    size_t length
);


/*
 * Writes length bytes from source beginning at address.
 *
 * Returns true when the complete operation succeeds.
 *
 * A zero-length operation succeeds without accessing
 * the storage backend.
 */
bool hal_storage_write(
    size_t address,
    const uint8_t *source,
    size_t length
);

#ifdef __cplusplus
}
#endif

#endif
