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
        b"Accept: application/json\r\n"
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

# Diccionario de casos LÍMITE / ATAQUES
# Tanto el parser en C como el de Rust deben rechazar todos estos archivos

EDGE_CASES = {
    #Buffer vacío ( 0 bytes): prueba que no se lee fuera de rango cuando len == 0
    "01_empty.http": b"", #Basicamente no tiene nada por eso ""

    # Petición cortada sin el terminador final \r\n\r\n.
    "02_truncated_no_crlf.http": (
        b"GET /api/users HTTP/1.1\r\n"
        b"Host: example.com"
    ),

    # Solo saltos de línea Unix sin retorno de carro \r inválido en HTTP/1.1.
    "03_only_lf.http": (
        b"GET / HTTP/1.1\n"
        b"Host: example.com\n\n"
    ),

    #\x00 mete un byte nulo real en mitad de la ruta (Null-byte injection).
    # En C, funciones como strlen() o strstr() se paran en \x00; queremos ver si C cae,
    "04_null_byte_in_path.http": (
        b"GET /admin\x00/public HTTP/1.1\r\n"
        b"Host: example.com\r\n"
        b"\r\n"
    ),

    # Byte nulo en mitad del valor de una cabecera.
    "05_null_byte_in_header.http": (
        b"GET / HTTP/1.1\r\n"
        b"Host: evil.com\x00.good.com\r\n"
        b"\r\n"
    ),

    #Doble espacio entre método y ruta (nuestro SPEC exige exactamente 1 espacio).
    "06_double_space.http": (
        b"GET  / HTTP/1.1\r\n"
        b"Host: example.com\r\n"
        b"\r\n"
    ),

    #Falta la versión HTTP en la primera línea.
    "07_missing_version.http": (
        b"GET /api/users\r\n"
        b"Host: example.com\r\n"
        b"\r\n"
    ),

    # Línea de cabecera sin ":" separador.

    "08_header_without_colon.http": (
        b"GET / HTTP/1.1\r\n"
        b"InvalidHeaderLine\r\n"
        b"\r\n"
    ),

    # Cabera con nombre vacío antes de ":"
    "09_empty_header_name.http": (
        b"GET / HTTP/1.1\r\n"
        b": valor_sin_nombre\r\n"
        b"\r\n"
    ),

    # \xff y \xfe son bytes que NO son ASCII ni UTF-8 válidos
    "10_invalid_utf8.http": (
        b"GET /\xff\xfe HTTP/1.1\r\n"
        b"Host: example.com\r\n"
        b"\r\n"
    ),

    # Generamos 70 cabeceras en bucle (X-Header-0 .. X-Header-69) para superar
    # el límite de 64 cabeceras definido en docs/SPEC.md
    # .encode() convierte cada string f"..." en bytesm y b"".join(...) los pega todos.

    "11_too_many_headers.http": (
        b"GET / HTTP/1.1\r\n"
        + b"".join(f"X-Header-{i}: val{i}\r\n".encode() for i in range(70))
        + b"\r\n"
    ),

    # b"A" * 5000 repite la letra 'A' 5000 veces -> supera el límite de 2048 bytes
    # de ruta y pone a prueba posibles buffer overflows en C.
    "12_huge_path.http": (
        b"GET /" + b"A" * 5000 + b" HTTP/1.1\r\n"
        b"Host: example.com\r\n"
        b"\r\n"
    ),
}

# Recorremos cada diccionario (.items() nos da pares (nombre_archivo, bytes)) y escribimos los bytes exactos en disco con .write_bytes(), sin alterar \r\n. 
for name, data in VALID_CASES.items():
    (VALID_DIR / name).write_bytes(data)

for name, data in EDGE_CASES.items():
    (EDGE_DIR / name).write_bytes(data)

# Mensaje final de confiramción indicando cuántos archivos se han generado
print(f"Generados {len(VALID_CASES)} casos en valid/ y {len(EDGE_CASES)} en edge_cases/.")

