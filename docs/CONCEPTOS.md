# Los 4 conceptos básicos de este proyecto

- Qué es un parser HTTTP/1.1: Cuando tu navegador entra en una web, envía texto plano con un formato muy estricto, (por ejemplo GET /hola HTTP/1.1\r\nHost: ejemplo.com\r\n\r\n)
Un parser es un trozo de código que lee esos bytes en crudo y los convierte en una estructura ordenada (método, ruta, cabeceras). Es un blanco clásico de ataques porque procesa datos que llegan directamente de internet sin filtrar.

- Qué es Fuzzing: En lugar de escribir 5 test a mano, un fuzzer es un programa que bombardea tu función con millones de entradas aleatorias y mutadas (cadenas vacías, caracteres raros, archivos cortados a la mitas, gigas de basura) intentando encontrar una combinación que haga explotar tu código.

