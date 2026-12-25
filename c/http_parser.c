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
        return NULL;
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
        return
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