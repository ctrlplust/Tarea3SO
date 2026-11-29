#include "disco.hpp"
#include <cctype>
#include <chrono>
#include <csignal>
#include <cstdlib>
#include <iomanip>
#include <iostream>
#include <random>
#include <sstream>
#include <string>
#include <thread>

#ifndef TICK_MS
#define TICK_MS 1000 // un segundo real; `make rapido` lo baja para probar
#endif

using namespace std;

static volatile sig_atomic_t detener = 0;

static long long leerEntero(const string& msg, long long min, long long max) {
    while (true) {
        cout << msg << flush;
        string linea;
        if (!getline(cin, linea)) { cerr << "\nEntrada terminada.\n"; exit(1); }
        try {
            size_t pos;
            long long v = stoll(linea, &pos);
            if (linea.find_first_not_of(" \t\r", pos) == string::npos && v >= min && v <= max) return v;
        } catch (...) {
        }
        cout << "  Valor inválido: debe ser un entero entre " << min << " y " << max << ".\n";
    }
}

static Metodo leerMetodo(const string& msg) {
    while (true) {
        cout << msg << flush;
        string linea;
        if (!getline(cin, linea)) { cerr << "\nEntrada terminada.\n"; exit(1); }
        size_t ini = linea.find_first_not_of(" \t\r");
        size_t fin = linea.find_last_not_of(" \t\r");
        string s = (ini == string::npos) ? "" : linea.substr(ini, fin - ini + 1);
        for (char& c : s) c = (char)tolower((unsigned char)c);
        if (s == "1" || s == "contigua") return Metodo::Contigua;
        if (s == "2" || s == "enlazada") return Metodo::Enlazada;
        if (s == "3" || s == "indexada") return Metodo::Indexada;
        cout << "  Valor inválido: ingrese 1/contigua, 2/enlazada o 3/indexada.\n";
    }
}

static string listar(const vector<int>& v, const string& sep) {
    ostringstream s;
    size_t mostrar = min<size_t>(v.size(), 8);
    for (size_t i = 0; i < mostrar; ++i) s << (i ? sep : "") << v[i];
    if (v.size() > mostrar) s << sep << "... (" << v.size() << " en total)";
    return s.str();
}

static const char* nombre(Metodo m) {
    return m == Metodo::Contigua ? "contigua" : m == Metodo::Enlazada ? "enlazada" : "indexada";
}

int main() {
    cout << "=== Simulador de asignación de archivos ===\n";
    long long discoMB = leerEntero("Tamaño del disco (MB, 1-4096): ", 1, 4096);
    long long discoKB = discoMB * 1024;
    long long bloqueKB = leerEntero("Tamaño de bloque (KB, 1-" + to_string(discoKB / 2) + "): ", 1, discoKB / 2);
    Metodo metodo = leerMetodo("Mecanismo (1=contigua, 2=enlazada, 3=indexada): ");
    long long minKB = leerEntero("Tamaño mínimo de archivo (KB, 1-" + to_string(discoKB) + "): ", 1, discoKB);
    long long maxKB = leerEntero("Tamaño máximo de archivo (KB, " + to_string(minKB) + "-" + to_string(discoKB) + "): ", minKB, discoKB);

    Disco disco(discoKB / bloqueKB, bloqueKB * 1024, metodo);
    cout << "\nDisco: " << disco.total() << " bloques de " << disco.bloqueBytes << " bytes, mecanismo "
         << nombre(metodo) << ", puntero = " << PUNTERO << " bytes";
    if (metodo == Metodo::Indexada) cout << ", " << disco.punterosPorIndice() << " punteros por bloque índice";
    cout << "\nCrea un archivo cada 2 s; desde los 30 s elimina y accede cada 5 s. Ctrl+C para terminar.\n\n";

    mt19937 rng(random_device{}());
    uniform_int_distribution<long long> tamano(minKB * 1024, maxKB * 1024);
    auto archivoAlAzar = [&]() {
        auto it = disco.archivos.begin();
        advance(it, uniform_int_distribution<size_t>(0, disco.archivos.size() - 1)(rng));
        return it->first;
    };
    signal(SIGINT, [](int) { detener = 1; });

    int siguienteId = 1, creados = 0, eliminados = 0, nAccesos = 0, muestras = 0;
    long long sumaAccesos = 0, t = 0;
    double sumaFrag = 0, maxFrag = 0;
    string motivo = "interrumpida por el usuario (Ctrl+C)";
    cout << fixed << setprecision(1);

    while (!detener) {
        this_thread::sleep_for(chrono::milliseconds(TICK_MS));
        ++t;

        if (t % 2 == 0) {
            long long bytes = tamano(rng);
            auto [n, m] = disco.necesarios(bytes);
            Resultado r = disco.crear(siguienteId, bytes);
            if (r != Resultado::Ok) {
                motivo = r == Resultado::SinEspacio ? "sin espacio libre suficiente"
                                                    : "fragmentación externa (no hay hueco contiguo suficiente)";
                cout << "[t=" << setw(4) << t << "s] NO se pudo crear archivo #" << siguienteId << " ("
                     << bytes / 1024.0 << " KB, necesita " << n + m << " bloques; libres " << disco.libres
                     << ", mayor hueco " << disco.huecoMayor() << ")\n";
                break;
            }
            const Archivo& a = disco.archivos.at(siguienteId);
            cout << "[t=" << setw(4) << t << "s] \033[32mCREADO\033[0m   #" << siguienteId << " (" << bytes / 1024.0 << " KB) -> ";
            if (metodo == Metodo::Contigua)
                cout << n << " bloques contiguos [" << a.datos.front() << "-" << a.datos.back() << "]";
            else if (metodo == Metodo::Enlazada)
                cout << "cadena " << listar(a.datos, "->");
            else
                cout << "índice(s) [" << listar(a.indices, ",") << "] datos [" << listar(a.datos, ",") << "]";
            cout << "\n";
            ++siguienteId;
            ++creados;
        }

        if (t >= 30 && t % 5 == 0 && !disco.archivos.empty()) {
            int id = archivoAlAzar();
            const Archivo& a = disco.archivos.at(id);
            cout << "[t=" << setw(4) << t << "s] \033[31mELIMINADO\033[0m #" << id << " libera " << a.datos.size() + a.indices.size()
                 << " bloques\n";
            disco.eliminar(id);
            ++eliminados;
        }

        if (t >= 30 && t % 5 == 0 && !disco.archivos.empty()) {
            int id = archivoAlAzar();
            long long offset = uniform_int_distribution<long long>(0, disco.archivos.at(id).bytes - 1)(rng);
            Acceso ac = disco.acceder(id, offset);
            cout << "[t=" << setw(4) << t << "s] \033[34mACCESO\033[0m   #" << id << " byte " << offset << " -> bloque lógico "
                 << ac.bloqueLogico << ", bloque físico " << ac.bloqueFisico << ", " << ac.accesos << " acceso(s)\n";
            ++nAccesos;
            sumaAccesos += ac.accesos;
        }

        double frag = disco.fragmentacionExterna();
        sumaFrag += frag;
        maxFrag = max(maxFrag, frag);
        ++muestras;
        if (t % 5 == 0) {
            cout << "[t=" << setw(4) << t << "s] ESTADO   libres " << disco.libres << "/" << disco.total() << ", huecos "
                 << disco.huecos().size() << ", mayor hueco " << disco.huecoMayor() << ", fragmentación externa "
                 << frag * 100 << "%";
            if (disco.total() <= 128) {
                string mapa;
                mapa.reserve(disco.total());
                for (int d : disco.dueno) mapa += (d == -1 ? '.' : '#');
                cout << " [" << mapa << "]";
            }
            cout << "\n";
        }
    }

    long long indices = 0, punteros = 0, fragInterna = 0;
    long long bloqueUtil = metodo == Metodo::Enlazada ? disco.bloqueBytes - PUNTERO : disco.bloqueBytes;
    for (const auto& [id, a] : disco.archivos) {
        indices += a.indices.size();
        if (metodo == Metodo::Enlazada) punteros += a.datos.size() * PUNTERO;
        fragInterna += (long long)a.datos.size() * bloqueUtil - a.bytes;
    }
    long long usados = disco.total() - disco.libres;
    cout << "\n===== Estadísticas finales =====\n"
         << "Motivo de término:      " << motivo << "\n"
         << "Tiempo simulado:        " << t << " s\n"
         << "Mecanismo:              " << nombre(metodo) << "\n"
         << "Bloques:                " << usados << "/" << disco.total() << " usados ("
         << 100.0 * usados / disco.total() << "%), " << disco.libres << " libres\n";
    if (metodo == Metodo::Indexada) cout << "  Bloques índice:       " << indices << "\n";
    if (metodo == Metodo::Enlazada) cout << "  Bytes en punteros:    " << punteros << "\n";
    cout << "Archivos:               " << creados << " creados, " << eliminados << " eliminados, "
         << disco.archivos.size() << " en disco\n"
         << "Fragmentación externa:  final " << disco.fragmentacionExterna() * 100 << "%, promedio "
         << (muestras ? sumaFrag / muestras * 100 : 0) << "%, máxima " << maxFrag * 100 << "% ("
         << disco.huecos().size() << " huecos, mayor " << disco.huecoMayor() << " bloques)\n"
         << "Fragmentación interna:  " << fragInterna << " bytes (" << fragInterna / 1024.0 << " KB, "
         << 100.0 * fragInterna / (disco.total() * disco.bloqueBytes) << "% del disco)\n"
         << "Accesos simulados:      " << nAccesos << ", promedio " << setprecision(2)
         << (nAccesos ? (double)sumaAccesos / nAccesos : 0) << " accesos por localización\n";
}
