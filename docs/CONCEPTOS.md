# Los 4 conceptos básicos de este proyecto

- Qué es un parser HTTTP/1.1: Cuando tu navegador entra en una web, envía texto plano con un formato muy estricto, (por ejemplo GET /hola HTTP/1.1\r\nHost: ejemplo.com\r\n\r\n)
Un parser es un trozo de código que lee esos bytes en crudo y los convierte en una estructura ordenada (método, ruta, cabeceras). Es un blanco clásico de ataques porque procesa datos que llegan directamente de internet sin filtrar.

- Qué es Fuzzing: En lugar de escribir 5 test a mano, un fuzzer es un programa que bombardea tu función con millones de entradas aleatorias y mutadas (cadenas vacías, caracteres raros, archivos cortados a la mitas, gigas de basura) intentando encontrar una combinación que haga explotar tu código.

- Qué es AdressSanitizer: En C, a veceste sales de un array por 1 byte y el programa no se cierra, simplemente lee la basura o corrompe la memoria en silencio, AdressSanitizer es un detector que inyecta al compilador (clang) para vigilar cada acceso a memoria: en cuanto C lee o escribe un solo byte fuera del sitio, ASan para el programa en seco y te dice exactamente en qué línea ocurrió el desbordamiento.

- Corrupción de memoria (C) vs. Error controlado (Rust): En C, pasarse de un límite provoca desbordamiento de buffer overflow (vulnerabilidad crítica que un atacante puede explotar). En Rust, si un dato viene mal formado devuelves un Err(...), y si tú como programador cometes un fallo de índice, Rust detiene el programa de forma segura (panic!) antes de tocar la memoria ajena.
