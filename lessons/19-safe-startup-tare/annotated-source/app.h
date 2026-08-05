/*
 * COPIA DIDÁCTICA DE v0.10-native-scale-tests (sin cambios desde v0.6)
 *
 * Interfaz pública mínima de la aplicación. Arduino llama indirectamente a
 * estas dos funciones mediante setup() y loop(). Los detalles de calibración
 * permanecen privados en app.cpp.
 */

#ifndef APP_H
#define APP_H

/*
 * Initializes the complete application.
 */
void app_init(void);


/*
 * Executes one non-blocking application iteration.
 */
void app_update(void);

#endif
