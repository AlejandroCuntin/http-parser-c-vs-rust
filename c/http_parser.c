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