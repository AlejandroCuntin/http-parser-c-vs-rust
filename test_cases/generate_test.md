# Qué hace este script

1. Localiza las carpetas `valid/` y `edge_cases/` junto al propio script

2. Define en bytes puros (b"...") los 5 casos válidos y los 12 casos límite/ataque para que no se pierdan ni los \r\n ni los bytes raros (\x00, \xff)

3. Vuelca cada caso a un archivo `.http` individual usando `.write_bytes(data)` para que tanto el programa en C como el de Rust lean exactamente los mismos bytes del disco.

