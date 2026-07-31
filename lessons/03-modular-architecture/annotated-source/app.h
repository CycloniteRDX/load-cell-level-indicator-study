/*
 * INTERFAZ PÚBLICA DEL MÓDULO DE APLICACIÓN
 *
 * Esta cabecera dice qué puede pedir otro archivo. Los detalles y el estado
 * interno se encuentran en app.cpp.
 */

/*
 * Guarda de inclusión. Si app.h llega dos veces a una misma unidad de
 * traducción, la segunda inclusión no vuelve a declarar su contenido.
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

/* Cierre de la condición iniciada por #ifndef APP_H. */
#endif
