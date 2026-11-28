// Pruebas de los 3 mecanismos: `make test`
#include "disco.hpp"
#include <cassert>
#include <cstdio>

int main() {
    { // contigua: 10 bloques de 1 KB
        Disco d(10, 1024, Metodo::Contigua);
        assert(d.crear(1, 3072) == Resultado::Ok); // bloques 0-2
        assert(d.crear(2, 3072) == Resultado::Ok); // 3-5
        assert(d.crear(3, 3072) == Resultado::Ok); // 6-8
        Acceso a = d.acceder(2, 2048);
        assert(a.bloqueFisico == 5 && a.accesos == 1);
        d.eliminar(2); // libres: 3-5 y 9 -> 4 libres, hueco mayor 3
        assert(d.libres == 4 && d.huecoMayor() == 3);
        assert(d.fragmentacionExterna() > 0.24 && d.fragmentacionExterna() < 0.26);
        assert(d.crear(4, 4096) == Resultado::Fragmentacion); // hay 4 libres pero no seguidos
        assert(d.crear(5, 5000) == Resultado::SinEspacio);
    }
    { // enlazada: cada bloque guarda 1020 bytes de datos
        Disco d(10, 1024, Metodo::Enlazada);
        assert(d.crear(1, 1024) == Resultado::Ok); // 1024 > 1020 -> 2 bloques (0,1)
        assert(d.archivos.at(1).datos.size() == 2);
        assert(d.crear(2, 1000) == Resultado::Ok); // bloque 2
        d.eliminar(1);                             // libres 0,1,3..9
        assert(d.crear(3, 2041) == Resultado::Ok); // 3 bloques: 0,1,3 (salta el 2)
        Acceso a = d.acceder(3, 2040);
        assert(a.bloqueLogico == 2 && a.bloqueFisico == 3 && a.accesos == 3);
        assert(d.fragmentacionExterna() == 0.0);
    }
    { // indexada: bloques de 16 bytes -> 4 punteros por índice
        Disco d(20, 16, Metodo::Indexada);
        auto [n, m] = d.necesarios(160); // 10 datos, índices: 3+3+4 -> 3 índices
        assert(n == 10 && m == 3);
        assert(d.crear(1, 160) == Resultado::Ok);
        assert(d.libres == 7);
        assert(d.acceder(1, 0).accesos == 2);   // índice 0 + dato
        assert(d.acceder(1, 159).accesos == 4); // índices 0,1,2 + dato
        assert(d.acceder(1, 159).bloqueFisico == d.archivos.at(1).datos[9]);
        assert(d.necesarios(64).second == 1); // 4 datos caben en 1 índice
    }
    std::puts("OK: todas las pruebas pasaron");
}
