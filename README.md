# Tarea 3 – Simulador de asignación de archivos (Sistemas Operativos, UDP)

Integrantes: _(completar)_ · Video: _(link a Drive/YouTube)_

Simula la asignación **contigua**, **enlazada** e **indexada** de archivos en un disco dividido en bloques.

## Compilar y ejecutar

```bash
make            # g++ -Wall -Wextra -std=c++17 main.cpp -o simulador -lpthread
./simulador
make test       # pruebas automáticas de los 3 mecanismos
make rapido     # misma simulación con "segundos" de 50 ms (para probar)
```

## Parámetros (por teclado, validados)

| Parámetro | Rango |
|---|---|
| Tamaño del disco | 1–4096 MB |
| Tamaño de bloque | 1 KB – mitad del disco (mínimo 2 bloques) |
| Mecanismo | 1 = contigua, 2 = enlazada, 3 = indexada |
| Tamaño mínimo / máximo de archivo | en KB, mín ≤ máx ≤ disco |

Las entradas inválidas (texto, negativos, fuera de rango) se vuelven a pedir.

## Funcionamiento

- Cada 2 s se crea un archivo de tamaño aleatorio dentro del rango.
- Desde los 30 s, cada 5 s se elimina un archivo al azar y se accede a un byte al azar de otro archivo. Se muestran el bloque lógico, el bloque físico y la cantidad de accesos.
- Cada 5 s se muestra el estado: bloques libres, huecos, mayor hueco y fragmentación externa.
- La simulación termina cuando un archivo no cabe (o con Ctrl+C) y muestra las estadísticas finales.

## Archivos

- `disco.hpp`: el disco y los 3 mecanismos (crear, eliminar, acceder, fragmentación).
- `main.cpp`: la entrada de parámetros, el bucle de tiempo y las estadísticas.
- `test.cpp`: pruebas con `assert`.

## Decisiones de diseño

- **Representación del disco:** `dueno[b]` guarda el id del archivo que ocupa el bloque `b` (-1 = libre), y `siguiente[b]` guarda el puntero de la enlazada. El directorio (`map<id, Archivo>`) guarda los bloques de cada archivo en orden lógico.
- **Puntero = 4 bytes.**
- **Contigua:** first-fit. Acceso = `inicio + offset/bloque`, con **1 acceso**. Si hay bloques libres pero ningún hueco suficiente, termina por fragmentación externa.
- **Enlazada:** cada bloque guarda `bloque − 4` bytes de datos (los 4 bytes restantes son el puntero al siguiente). Para llegar al bloque lógico `i` hay que recorrer la cadena, lo que cuesta **i + 1 accesos**.
- **Indexada:** un bloque índice guarda `k = bloque/4` punteros. Si el archivo necesita más de `k` bloques, los índices se encadenan: cada índice usa `k−1` punteros a datos y 1 al siguiente índice. Acceso = (índices recorridos) + 1 bloque de datos. Los bloques índice ocupan espacio del disco.
- **Fragmentación externa** = `1 − mayor hueco / total libre`. Solo afecta a la contigua: en la enlazada y la indexada cualquier bloque libre sirve, así que vale 0 %.
- **Tiempo:** un solo hilo con `sleep_for(1 s)` por tick; no hacen falta hilos porque los eventos son secuenciales.
