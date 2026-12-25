# Registro de Vulnerabilidades y Riesgos (C vs Rust)

Este documento recopila las vulnerabilidades reales, fallos de memoria y riesgos de seguridad que van apareciendo (o que tenemos que evitar activamente) mientras construimos el mini parser HTTP/1.1 en C y Rust.

---

## 1. Double Free + Fuga de memoria en bucles de liberación
- **Dónde apareció:** `c/http_parser.c` → `http_request_free()`.
- **El fallo:** Escribir `free(req->headers->name)` dentro de un bucle `for` en lugar de `free(req->headers[i].name)`.
- **Qué ocurre en C:** En la iteración `i = 0` libera el elemento `0`, y en `i = 1` vuelve a liberar exactamente el mismo puntero (**Double Free**, que corrompe el gestor de memoria del heap y puede ser explotable), mientras que `headers[1..n]` nunca se liberan (**Memory Leak**).
- **Cómo se previene en C:** Revisión cuidadosa, tests con múltiples cabeceras y herramientas externas (`AddressSanitizer`, `Valgrind`).
- **Cómo lo evita Rust:** No existe `free()` manual. El sistema de *ownership* y `Drop` libera cada recurso automáticamente una sola vez cuando sale de ámbito; además, nuestro diseño *zero-copy* ni siquiera reserva strings en el heap.

---

## 2. Buffer Over-Read en búsqueda de `\r\n` (off-by-one)
- **Dónde aparece:** `c/http_parser.c` → `find_crlf()`.
- **El riesgo:** Al buscar una secuencia de 2 bytes (`p[0] == '\r' && p[1] == '\n'`), si la condición del bucle fuera `while (p < end)` en vez de `while (p + 1 < end)`, en el último byte del buffer `p[1]` leería **1 byte fuera de la memoria reservada** (*Heap/Stack Buffer Over-Read*).
- **Qué ocurre en C:** El programa suele seguir ejecutándose en silencio leyendo memoria adyacente (similar en esencia a fallos famosos como *Heartbleed*, aunque a menor escala). Solo salta si compilamos con `AddressSanitizer`.
- **Cómo lo evita Rust:** Los slices (`&[u8]`) llevan su longitud asociada y métodos como `.windows(2)` o `.get(i)` comprueban límites automáticamente sin poder leer fuera del buffer.

---

## 3. Null-Byte Injection y uso de `<string.h>` sobre buffers crudos
- **Dónde aparece:** `test_cases/edge_cases/04_null_byte_in_path.http` y `05_null_byte_in_header.http`; decisión de diseño en `find_crlf()` y `copy_slice()`.
- **El riesgo:** En C, las cadenas terminan en `'\0'`. Si un parser usa funciones como `strlen()`, `strstr()` o `strcpy()` directamente sobre el buffer de red:
  1. Si el buffer **no** contiene `'\0'`, `strstr()` lee más allá del final del buffer (*Buffer Over-Read*).
  2. Si un atacante inyecta un `'\0'` en mitad de la ruta (`/admin\0/public`), el código que usa `string.h` solo ve `/admin` mientras otro componente con `len` ve la ruta completa.
- **Cómo se previene en C:** Trabajar siempre con puntero + longitud (`const uint8_t *buf, size_t len`), evitar `strstr`/`strlen` sobre datos crudos y rechazar explícitamente bytes `0x00`.
- **Cómo lo evita Rust:** Los strings (`&str`) y slices (`&[u8]`) **no** usan `'\0'` como terminador: siempre guardan su longitud exacta (`ptr + len`).

---

## 4. HTTP Request Smuggling / CRLF Injection (caracteres `\r` o `\n` sueltos)
- **Dónde aparece:** Separación de líneas en `find_crlf()` vs validación de campos en `http_parse_request()`.
- **El riesgo:** `find_crlf()` solo corta cuando encuentra el par exacto `\r\n`. Si un atacante mete un `\n` suelto o un `\r` suelto dentro de la ruta o de una cabecera (`GET /public\nGET /admin HTTP/1.1\r\n`), un proxy intermedio podría interpretarlo como salto de línea mientras el backend no, permitiendo colar una segunda petición oculta (*Request Smuggling*).
- **Cómo se previene (en ambos lenguajes):** No confiar solo en el divisor de líneas; validar estrictamente cada campo rechazando cualquier carácter de control (`< 0x20` o `0x7F`, salvo `\t` donde la especificación lo permita).

---

*(Se irá ampliando automáticamente conforme avancemos con `http_parse_request`, el fuzzing con libFuzzer y la versión en Rust.)*
