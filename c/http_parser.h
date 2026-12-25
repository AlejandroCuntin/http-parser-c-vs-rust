/* El header es el contrato público del parser. Quien lo incluya (el test runner, el fuzzer)
Solo necesita saber qué estructuras hay y qué funciones puede llamar. La implementación va aparte, en http_parser.c
*/

#ifndef HTTP_PARSER_H
#define HTTP_PARSER_H

#include <stddef.h> /* size_t */
#include <stdint.h> /* uint8_t */

/* Límites definidos en docs/SPEC.md */

#define HTTP_MAX_METHOD_LEN 16
#define HTTP_MAX_PATH_LEN 2048 /* máximo de bytes*/
#define HTTP_MAX_HEADERS 64 /* nos pasaremos de los 64 para ver que pasa */
#define HTTP_MAX_HEADER_NAME 128 
#define HTTP_MAX_HEADER_VALUE 1024 /* tamaño maximo de un header 1024 bytes*/

/* Códigos de retorno = 0 éxito, negativo = error */
#define HTTP_OK 0
#define HTTP_ERR_INVALID_ARG -1
#define HTTP_ERR_INCOMPLETE -2
#define HTTP_ERR_BAD_REQUEST -3
#define HTTTP_ERR_TOO_LARGE -4
#define HTTP_ERR_NOMEM -5


/*
    Creamos el struct de una cabecera, como por ejemplo Host: example.com
    Una petición tiene muchas cabeceras (hasta 64). Si el nombre y el valor fueran dos arrays separados
    tendriamos que acordarnos de que va con que. Con el struct cada cabecera es una unidad
*/

typedef struct {
    char *name;
    char *value;
} http_header_t;


/*
    la petición completa parseada:
    Es el resultado del parser. La función recibe bytes crudos y rellena este struct con el contenido ya organizado
*/

typedef struct {
    http_header_t *headers; /* Array de cabeceras*/
    size_t header_count; /* cuántas hay*/
    /* Un puntero no sabe cuántos elementos hay detrás. Sin el  contador, no podría recorrer el array ni liberarlo*/
    size_t bytes_consumed; /* cuántos bytes de la entrada se usaron*/
    char *method; /* "GET" por ejemplo*/
    char *path; /* "/api/users, es el camino"*/
    char *version; /* HTTP/1.1 */
} http_request_t;



/* 
    Le pasamos la dirección del primer byte de la entrada,  cuantos bytes tiene buf y dirección donde escribri el resultado
    Devuelve 0 = éxito o negativo = error.
    Es nuestro sustituto del Result de Rust

*/
int http_parse_request(const uint8_t *buf, size_t len, http_request_t *out);

/*
    Libera cada malloc del árbol de arriba, No devuelve nada. Es responsabilidad de quien llama.
    Es el trabaho que en Rust hace `Drop` automáticamente al salir del ámbito

*/
void http_request_free(http_request_t *req);

#endif /* HTTP_PARSER_H*/

