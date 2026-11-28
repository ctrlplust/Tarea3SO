#pragma once
#include <algorithm>
#include <map>
#include <utility>
#include <vector>

enum class Metodo { Contigua, Enlazada, Indexada };
enum class Resultado { Ok, SinEspacio, Fragmentacion };

constexpr long long PUNTERO = 4; // bytes que ocupa un puntero a bloque

struct Archivo {
    int id = 0;
    long long bytes = 0;
    std::vector<int> datos;   // bloques de datos en orden lógico
    std::vector<int> indices; // bloques índice encadenados (solo indexada)
};

struct Acceso {
    long long bloqueLogico;
    int bloqueFisico;
    int accesos;
};

inline long long divArriba(long long a, long long b) { return (a + b - 1) / b; }

struct Disco {
    long long bloqueBytes;
    Metodo metodo;
    std::vector<int> dueno;          // id del archivo que ocupa cada bloque, -1 = libre
    std::vector<int> siguiente;      // enlazada: puntero guardado al final del bloque, -1 = fin
    std::map<int, Archivo> archivos; // directorio
    long long libres;

    Disco(long long nBloques, long long bytesPorBloque, Metodo m)
        : bloqueBytes(bytesPorBloque), metodo(m),
          dueno(nBloques, -1), siguiente(nBloques, -1), libres(nBloques) {}

    long long total() const { return (long long)dueno.size(); }
    long long punterosPorIndice() const { return bloqueBytes / PUNTERO; }

    // {bloques de datos, bloques índice} que necesita un archivo de `bytes`
    std::pair<long long, long long> necesarios(long long bytes) const {
        if (metodo == Metodo::Enlazada) // cada bloque pierde PUNTERO bytes para apuntar al siguiente
            return {divArriba(bytes, bloqueBytes - PUNTERO), 0};
        long long n = divArriba(bytes, bloqueBytes);
        if (metodo == Metodo::Contigua) return {n, 0};
        // indexada encadenada: cada índice guarda k-1 punteros a datos + 1 al siguiente índice; el último usa los k
        long long k = punterosPorIndice();
        return {n, n <= k ? 1 : divArriba(n - 1, k - 1)};
    }

    // huecos libres como pares {inicio, largo}
    std::vector<std::pair<int, int>> huecos() const {
        std::vector<std::pair<int, int>> h;
        for (int i = 0; i < total();) {
            if (dueno[i] != -1) { ++i; continue; }
            int j = i;
            while (j < total() && dueno[j] == -1) ++j;
            h.push_back({i, j - i});
            i = j;
        }
        return h;
    }

    int huecoMayor() const {
        int m = 0;
        for (const auto& p : huecos()) m = std::max(m, p.second);
        return m;
    }

    // Solo la contigua sufre fragmentación externa: en enlazada/indexada cualquier bloque libre sirve.
    double fragmentacionExterna() const {
        if (metodo != Metodo::Contigua || libres == 0) return 0.0;
        return 1.0 - (double)huecoMayor() / libres;
    }

    Resultado crear(int id, long long bytes) {
        auto [n, m] = necesarios(bytes);
        if (n + m > libres) return Resultado::SinEspacio;
        Archivo a;
        a.id = id;
        a.bytes = bytes;
        if (metodo == Metodo::Contigua) {
            int inicio = -1;
            for (const auto& [ini, largo] : huecos())
                if (largo >= n) { inicio = ini; break; } // first-fit
            if (inicio == -1) return Resultado::Fragmentacion;
            for (int i = 0; i < n; ++i) a.datos.push_back(inicio + i);
        } else {
            std::vector<int> elegidos; // primeros bloques libres, estén donde estén
            for (int i = 0; i < total() && (long long)elegidos.size() < n + m; ++i)
                if (dueno[i] == -1) elegidos.push_back(i);
            a.indices.assign(elegidos.begin(), elegidos.begin() + m);
            a.datos.assign(elegidos.begin() + m, elegidos.end());
        }
        for (int b : a.datos) dueno[b] = id;
        for (int b : a.indices) dueno[b] = id;
        if (metodo == Metodo::Enlazada)
            for (size_t i = 0; i + 1 < a.datos.size(); ++i) siguiente[a.datos[i]] = a.datos[i + 1];
        libres -= n + m;
        archivos[id] = std::move(a);
        return Resultado::Ok;
    }

    void eliminar(int id) {
        Archivo& a = archivos.at(id);
        for (auto* v : {&a.datos, &a.indices})
            for (int b : *v) { dueno[b] = -1; siguiente[b] = -1; ++libres; }
        archivos.erase(id);
    }

    // Ubica el byte `offset` del archivo y cuenta cuántos bloques hay que leer para llegar a él.
    Acceso acceder(int id, long long offset) const {
        const Archivo& a = archivos.at(id);
        if (metodo == Metodo::Contigua) {
            long long i = offset / bloqueBytes;
            return {i, a.datos[0] + (int)i, 1}; // acceso directo: inicio + i
        }
        if (metodo == Metodo::Enlazada) {
            long long i = offset / (bloqueBytes - PUNTERO);
            int b = a.datos[0];
            for (long long s = 0; s < i; ++s) b = siguiente[b]; // hay que leer cada bloque para saber cuál sigue
            return {i, b, (int)i + 1};
        }
        long long i = offset / bloqueBytes, k = punterosPorIndice(), resto = i, j = 0;
        int accesos = 1; // leer el primer bloque índice
        long long m = (long long)a.indices.size();
        while (j < m - 1 && resto >= k - 1) { resto -= k - 1; ++j; ++accesos; } // saltar al siguiente índice
        return {i, a.datos[j * (k - 1) + resto], accesos + 1}; // +1: leer el bloque de datos
    }
};
