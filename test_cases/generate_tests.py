from pathlib import Path 

# Ruta de este script,la convertimos en ruta absoluta
BASE = Path(__file__).resolve().parent

#Construimos las rutas a las subcarpetas 
VALID_DIR = BASE / "valid"
EDGE_DIR = BASE / "edge_cases"

# Creamos carpetas por si no existieran aún. 

VALID_DIR.mkdir(parents=True, exist_ok=True)
EDGE_DIR.mkdir(parents=True, exist_ok=True)

# Diccionario de casos Válidos 

# Clave = nombre del archivo .htttp que vamos a crear
# Valor = bytes crudos 'b' indica bytes

VALID_CASES = {
    #Peticion GET mínima con una cabecera Host y terminador obligatorio \r\n\r\n.
    "01_simple_get.http": (
        b"GET / HTTP/1.1\r\n"
        b"Host: example.com\r\n"
        b"\r\n"
    ), 
    # GET con query string (?active=true) y 4 cabeceras reales.
    "02_get_with_headers.http": (
        b"GET /api/v1/users?active=true HTTP/1.1\r\n"
        b"Host: api.example.com\r\n"
        b"User-Agent: curl/8.0\r\n"
        b"Accept: application/json/r\n"
        b"Authorization: Bearer tok_123\r\n"
        b"\r\n" 
    ),

    #POST con cuerpo JSON después de \r\n\r\n: comprueba que el parser se detiene
    # al acabar las cabeceras y no falla porque haya un body detrás.
    "03_post_with_body.http": (
        b"POST /api/login HTTP/1.1\r\n"
        b"Host: example.com\r\n"
        b"Content-Type: application/json\r\n"
        b"Content-Length: 15\r\n"
        b"\r\n"
        b'{"user":"alex"}'
    ),

    #Petición válida con 0 cabeceras (solo Request-Line + línea vacía \r\n).
    "04_no_headers.http": (
        b"DELETE /items/42 HTTP/1.1\r\n"
        b"\r\n"
    ),

    #Prueba HTTP/1.0, espacios al principio/final de un valor (deben recortarse)
    # y una cabecera con valor vacíon ("Empty-Val:").
    "05_http10_and_trim.http": (
        b"GET /index.html HTTP/1.0\r\n"
        b"X-Custom: valor con espacios  \r\n"
        b"Empty-Val:\r\n"
        b"\r\n"
    ),
}