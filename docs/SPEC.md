# Especificación común del Mini Parser HTTP/1.1

Este documento define el contrato exacto que deben cumplir tanto la implementación en **C** (`c/`) como la implementación en **Rust** (`rust/`). El objetivo es garantizar una comparativa justa: ante la misma entrada de bytes, ambos parsers deben aceptar o rechazar bajo exactamente las mismas reglas.

## 1. Entrada
- Un buffer de bytes crudos (`const uint8_t *data, size_t len` en C; `&[u8]` en Rust).
- **No se asume** que el buffer termine en byte nulo (`\0`).

## 2. Formato aceptado (HTTP/1.1 simplificado)
Una petición válida consta de:
1. **Línea de petición (Request-Line):**
   ```text
   <MÉTODO> <RUTA> <VERSIÓN>\r\n
   ```
   - Separada por exactamente **un espacio** (`0x20`) entre campos.
   - **Método:** 1 a 16 caracteres ASCII en mayúsculas (`A-Z`, ej. `GET`, `POST`, `PUT`, `DELETE`, `HEAD`, `OPTIONS`, `PATCH`).
   - **Ruta:** 1 a 2048 caracteres ASCII imprimibles sin espacios ni caracteres de control (`0x21..=0x7E`), comenzando por `/` (o `*` para `OPTIONS`).
   - **Versión:** Debe ser exactamente `HTTP/1.1` o `HTTP/1.0`.
2. **Cabeceras (0 o más, hasta un máximo de 64):**
   ```text
   <Nombre>: <Valor>\r\n
   ```
   - Separadas por `:` (el primer `:` divide nombre y valor).
   - **Nombre:** 1 a 128 caracteres token ASCII imprimibles (sin espacios, sin `:`, sin caracteres de control).
   - **Valor:** 0 a 1024 caracteres ASCII imprimibles o espacios/tabuladores; se eliminan espacios/tabs iniciales y finales (*trim*).
3. **Fin de cabeceras:**
   - Obligatorio terminar con una línea vacía (`\r\n`, formando `\r\n\r\n` tras la última cabecera o tras la request-line si no hay cabeceras).
   - Cualquier byte posterior al `\r\n\r\n` (el *body*) se ignora en este mini parser, aunque se devuelve el número de bytes consumidos (`bytes_consumed`) si procede.

## 3. Reglas de rechazo (entradas inválidas)
Ambos parsers **deben devolver error** ante cualquiera de estos casos:
- Buffer vacío (`len == 0`) o puntero nulo (en C).
- Ausencia del terminador `\r\n\r\n` (petición truncada) o uso de `\n` suelto sin `\r`.
- Presencia de **bytes nulos (`\0`)** o caracteres de control no permitidos en la request-line o cabeceras.
- Bytes fuera de ASCII/UTF-8 válido en la sección de cabeceras.
- Espacios múltiples o ausentes en la request-line (ej. `GET  / HTTP/1.1` o `GET /`).
- Cabecera sin `:` o con nombre vacío (ej. `: valor`).
- Exceso de cabeceras (`> 64`) o campos que superen los límites definidos.

## 4. Salida esperada
- **En C:** `int http_parse_request(const uint8_t *buf, size_t len, http_request_t *out);`
  - Devuelve `0` en éxito (rellenando `out`, que debe liberarse con `http_request_free(&out)`).
  - Devuelve código negativo (`< 0`) en error, dejando la memoria limpia y sin fugas.
- **En Rust:** `pub fn parse_request(input: &[u8]) -> Result<HttpRequest<'_>, ParseError>`
  - Diseño *zero-copy*: `HttpRequest<'a>` contiene slices `&'a str` que apuntan directamente al buffer `input` (sin copias de strings al heap).
  - Devuelve `Ok(HttpRequest)` en éxito o `Err(ParseError)` tipado en error. Zero `unsafe`, zero `.unwrap()` sobre datos externos.
