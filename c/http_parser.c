#include "http_parser.h"

#include <stdlib.h>
#include <string.h>

/*
    Esta función libera la memoria del struct http_request_t.
    El parser reservará memoria con malloc, y si un malloc falla a mitad de camino, tendremos que liberar lo que ya se reservó
    Si no tenemos `free` bien hechio, todo lo demás tendrá fugas.
*/
void http_request_free(http_request_t *req){

    size_t i;

    if (req == NULL){
        return;
    }

    /* Liberamos memoria de nuestra petición */
    free(req->method);
    free(req->path);
    free(req->version);

    /* Tenemos que comprobar que dentro de la petición si hay cabeceras, si las hay las borramos */
    if(req->headers != NULL){

        for(i = 0; i < req->header_count; i++){
            free(req->headers[i].name);
            free(req->headers[i].value);
        }

        free(req->headers);
    }
    
    /* Reestablecemos todo la petición a nulo */
    req->method = NULL;
    req->path = NULL;
    req->version = NULL;
    req->headers = NULL;
    req->header_count = 0;
    req->bytes_consumed = 0;

}


/* 
    Reservamos memoria en el heap y copia 'len' bytes terminándolos en '\0'
    De entrada le tenemos que pasar un entero sin signo de 8 bits 
    Y size_t es para saber que tan grande es lo que queremos copiar, en bytes

    Static significa que la función es privada de este archivo .c (no se ve desde fuera), como private en java

    len no es la longitud de toda la petición, sino de cuántos bytes mide un troco en concreto por ejemplo el GET len = 3

    Basicamente esta función recorta la petición en los parametros que tenemos en el struct para reservar la memoria correspondiente
*/
static char *copy_slice(const uint8_t *start, size_t len){

    /* Pide memoria dinámica en el heap para los len bytes + 1 byte extra para el terminador '\0' */
    char *copy = (char *) malloc(len + 1);

    /* Si nos qudamos sin memoria, malloc devuelve NULL.*/
    if(copy == NULL){
        return NULL;
    }

    if (len > 0 ){
        /* Copiamos los bytes exactos*/
        memcpy(copy, start, len);
    }

    /* Colocamos el caracter nulo al final para convertir esos bytes crudos en una cadena válida de C*/
    copy[len] = '\0';

    /* Devolvemos el puntero al heap (que luego deberá liberar http_request_free)*/
    return copy;
}


/* 
    Busca "\r\n" entre 'start' 'end', Devuelve puntero a '\r' o NULL si no está 
    'crlf' signifíca Carrige Return  \r + Line Feed \n. Es simplemente el "salto de línea de 2 bytes que obliga el protocolo HTTP/1.1 al final de cada línea"

    Como la petición llega toda pegada en un solo array de bytes, el parser no sabe de antemano, dónde acaba la primera línea ni dónde acaba cada cabeceraç
    */
static const uint8_t *find_crlf(const uint8_t *start, const uint8_t *end){
    const uint8_t *p = start;
    while(p + 1 < end){
        if(p[0] == '\r' && p[1] == '\n'){
            return p;
        }
        p++;
    }
    return NULL;
}

int http_parse_request(const uint8_t *buf, size_t len, http_request_t *out){
    if (buf == NULL || out == NULL){
        return HTTP_ERR_INVALID_ARG;
    }

    /* Inicializamos todo a 0/NULL para que http_request_free sea segura si algo fall*/

    memset(out, 0, sizeof(*out));

    if(len == 0){
        return HTTP_ERR_INCOMPLETE;
    }

    /* Como el buf apunta a la casilla 0 tenemos que sumarle la longitud total de la petición*/
    const uint8_t *end = buf + len;

    /* Una vez tenemos la longitud total de la petición buscamos \r\n*/
    const uint8_t *line_end = find_crlf(buf, end);

    /* Si no encuentra \r\n entonces devuelve error*/
    if(line_end == NULL){
        return HTTP_ERR_INCOMPLETE;
    }

    /* Separamos la Request-Line por los dos espacios: <MÉTODO> <RUTA> <VERSIÓN> */
    size_t line_len = (size_t)(line_end - buf);

    /* memchr(dónde_buscar, qué_byte_buscar, cuántos_bytes_mirar), tiene que busar en el buffer, en el byte vacío y tiene que mirar la longitud de la linea*/
    const uint8_t *sp1 = (const uint8_t *)memchr(buf, ' ', line_len);

    /* Si no hay espacio la petición está mal formada*/
    if(sp1 == NULL){
        return HTTP_ERR_BAD_REQUEST;
    }

    const uint8_t *path_start = sp1 + 1;

    size_t rest_len = (size_t)(line_end - path_start);

    const uint8_t *sp2 = (const uint8_t *)memchr(path_start, ' ', rest_len);

    /* Buscamos el segundo espacio desde path_start*/
    if(sp2 == NULL) {
        return HTTP_ERR_BAD_REQUEST;
    }

    const uint8_t *ver_start = sp2 + 1;

    size_t method_len = (size_t)(sp1 - buf); /* 3 - 0 = 3 ("GET")*/
    size_t path_len = (size_t)(sp2 - path_start); /* 7 - 4 = 3 ("/hi")*/
    size_t version_len = (size_t)(line_end - ver_start); /* 16 - 8 = 8 ("HTTP/1.1")*/

    /* Ya tenemos dónde empieza y cuánto mide cada uno de los 3 campos, sin haber copiado ni 1 byte todavía*/

    /*Validar MÉTODO: 1..16 letras mayúsculas ASCII (A-Z)*/
    if(method_len == 0){
        return HTTP_ERR_BAD_REQUEST;
    }

    if(method_len > HTTP_MAX_METHOD_LEN){
        return HTTP_ERR_TOO_LARGE;
    }
    
    for(size_t i = 0; i < method_len; i++){
        if(buf[i] < 'A' || buf[i] > 'Z'){
            return HTTP_ERR_BAD_REQUEST;
        }
    }

    /* Validar RUTA: 1..2048 ASCII imprimibles sin espacios (0x21..0x7E)*/

    if(path_len == 0){
        return HTTP_ERR_BAD_REQUEST;
    }

    if(path_len > HTTP_MAX_PATH_LEN){
        return HTTP_ERR_TOO_LARGE;
    }

    if(path_start[0] != '/' && !(path_len == 1 && path_start[0] == '*')){
        return HTTP_ERR_BAD_REQUEST;
    }

    for(size_t i = 0; i < path_len; i++){
        if(path_start[i] < 0x21 || path_start[i] > 0x7E){
            return HTTP_ERR_BAD_REQUEST;
        }
    }

    /*Validar VERSIÓN: exactamente "HTTP/1.1" o "HTTP/1.0"*/

    if(version_len != 8 || (memcmp(ver_start, "HTTP/1.1", 8) != 0 && memcmp (ver_start, "HTTP/1.0", 8) != 0)){
        return HTTP_ERR_BAD_REQUEST;
    }


    /* Ahora tenemos que guardar las copias en out*/

    out->method = copy_slice(buf, method_len);
    out->path = copy_slice(path_start, path_len);
    out->version = copy_slice(ver_start, version_len);

    if(out->method == NULL || out->path == NULL || out->version == NULL){
        http_request_free(out);
        return HTTP_ERR_NOMEM;
    }

    const uint8_t *pos = line_end + 2;
    
    out->bytes_consumed = (size_t)(pos - buf);
    return HTTP_OK;

}