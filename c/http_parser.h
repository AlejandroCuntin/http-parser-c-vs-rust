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
#define HTTTP_ERR_TO_LARGE -4
#define HTTP_ERR_NOMEM -5

typedef struct {
    char *name;
    char *value;
} http_header_t;

typedef struct {
    http_header_t *headers;
    size_t header_count;
    size_t bytes_count;
    char *method;
    char *path;
    char *version;
} http_request_t;

int http_parse_request(const uint8_t *buf, size_t len, http_request_t *out);
void http_request_free(http_request_t *req);

#endif /* HTTP_PARSER_H*/