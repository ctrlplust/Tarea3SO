# Tarea 3 – Simulador de asignación de archivos (Sistemas Operativos, UDP)

Integrantes: Tomas Núñez - Benjamín Zúñiga · Video: Lo ideal ingresar con el correo de la u (https://drive.google.com/file/d/16YFyWLYhzaFGtZw1alD2EbBRTMNnw7h9/view?usp=sharing)

Simula la asignación **contigua**, **enlazada** e **indexada** de archivos en un disco dividido en bloques.

## Compilar y ejecutar

```bash
make            # g++ -Wall -Wextra -std=c++17 main.cpp -o simulador -lpthread
./simulador
make test       # pruebas automáticas de los 3 mecanismos
make rapido     # misma simulación con "segundos" de 50 ms (para probar)
```

## Parámetros (por teclado, validados)

| Parámetro | Rango / Valores válidos |
|---|---|
| Tamaño del disco | 1–4096 MB |
| Tamaño de bloque | 1 KB – mitad del disco (mínimo 2 bloques) |
| Mecanismo | `1` o `contigua`, `2` o `enlazada`, `3` o `indexada` (insensible a mayúsculas) |
| Tamaño mínimo / máximo de archivo | en KB, mín ≤ máx ≤ disco |

Las entradas inválidas (texto no reconocido, negativos, fuera de rango) se vuelven a pedir.

## Funcionamiento

- Cada 2 s se crea un archivo de tamaño aleatorio dentro del rango (evento `CREADO` resaltado en verde).
- Desde los 30 s, cada 5 s se elimina un archivo al azar (`ELIMINADO` en rojo) y se accede a un byte al azar de otro archivo (`ACCESO` en azul), mostrando bloque lógico, bloque físico y cantidad de accesos.
- Cada 5 s se muestra el estado (`ESTADO`): bloques libres, huecos, mayor hueco, fragmentación externa y, cuando el disco tiene ≤ 128 bloques, un mapa visual del disco (`#` ocupado, `.` libre).
- La simulación termina cuando un archivo no cabe (o con `Ctrl+C`) y muestra las estadísticas finales, incluyendo fragmentación externa y fragmentación interna.

## Ejemplo de salida

```text
Disco: 128 bloques de 8192 bytes, mecanismo indexada, puntero = 4 bytes, 2048 punteros por bloque índice
Crea un archivo cada 2 s; desde los 30 s elimina y accede cada 5 s. Ctrl+C para terminar.

[t=   2s] CREADO   #1 (27.5 KB) -> índice(s) [0] datos [1,2,3,4]
...
[t=  30s] ELIMINADO #6 libera 5 bloques
[t=  30s] ACCESO   #12 byte 13230 -> bloque lógico 1, bloque físico 66, 2 acceso(s)
[t=  30s] ESTADO   libres 45/128, huecos 2, mayor hueco 40, fragmentación externa 0.0% [############################.....#######################################################........................................]
...
[t=  62s] NO se pudo crear archivo #31 (39.2 KB, necesita 6 bloques; libres 3, mayor hueco 3)

===== Estadísticas finales =====
Motivo de término:      sin espacio libre suficiente
Tiempo simulado:        62 s
Mecanismo:              indexada
Bloques:                125/128 usados (97.7%), 3 libres
  Bloques índice:       23
Archivos:               30 creados, 7 eliminados, 23 en disco
Fragmentación externa:  final 0.0%, promedio 0.0%, máxima 0.0% (1 huecos, mayor 3 bloques)
Fragmentación interna:  71402 bytes (69.7 KB, 6.8% del disco)
Accesos simulados:      7, promedio 2.00 accesos por localización
```

## Archivos

- `disco.hpp`: el disco y los 3 mecanismos (crear, eliminar, acceder, fragmentación).
- `main.cpp`: la entrada de parámetros, el bucle de tiempo, visualización y estadísticas.
- `test.cpp`: pruebas con `assert`.

## Decisiones de diseño

- **Representación del disco:** `dueno[b]` guarda el id del archivo que ocupa el bloque `b` (-1 = libre), y `siguiente[b]` guarda el puntero de la enlazada. El directorio (`map<id, Archivo>`) guarda los bloques de cada archivo en orden lógico.
- **Puntero = 4 bytes.**
- **Contigua:** first-fit. Acceso = `inicio + offset/bloque`, con **1 acceso**. Si hay bloques libres pero ningún hueco suficiente, termina por fragmentación externa.
- **Enlazada:** cada bloque guarda `bloque − 4` bytes de datos (los 4 bytes restantes son el puntero al siguiente). Para llegar al bloque lógico `i` hay que recorrer la cadena, lo que cuesta **i + 1 accesos**.
- **Indexada:** un bloque índice guarda `k = bloque/4` punteros. Si el archivo necesita más de `k` bloques, los índices se encadenan: cada índice usa `k−1` punteros a datos y 1 al siguiente índice. Acceso = (índices recorridos) + 1 bloque de datos. Los bloques índice ocupan espacio del disco.
- **Fragmentación externa:** `1 − mayor hueco / total libre`. Solo afecta a la contigua: en la enlazada y la indexada cualquier bloque libre sirve, así que vale 0 %.
- **Fragmentación interna:** espacio no utilizado dentro de los bloques de datos asignados (`bloques_datos * bloque_útil − bytes_archivo`), donde `bloque_útil` es `bloque − 4` en enlazada y `bloque` en contigua/indexada.
- **Tiempo:** un solo hilo con `sleep_for(1 s)` por tick; no hacen falta hilos porque los eventos son secuenciales.
