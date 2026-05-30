#include <iostream>
#include <vector>
#include <fstream>
#include <algorithm>
#include <mutex>
#include "httplib.h"    
#include "json.hpp"     
#include "instrumento.h" 

using namespace std;
using namespace httplib;

vector<Instrumento> instrumentos_db;
int proximo_id = 1;
mutex db_mutex;
const string archivo_datos = "instrumentos.dat";

// Guardar instrumentos
void guardar_instrumentos_con_lock_adquirido() {
    json j_array = json::array();
    for (const auto& i : instrumentos_db) {
        j_array.push_back(i);
    }

    ofstream archivo(archivo_datos);
    if (archivo.is_open()) {
        archivo << j_array.dump(4);
        archivo.close();
    }
    else {
        cerr << "Error al abrir " << archivo_datos << " para escritura." << endl;
    }
}

// Cargar instrumentos
void cargar_instrumentos() {
    lock_guard<mutex> lock(db_mutex);

    ifstream archivo(archivo_datos);
    if (archivo.is_open()) {
        try {
            json j_array_leido;
            archivo >> j_array_leido;
            if (j_array_leido.is_array()) {
                for (const auto& j_instrumento : j_array_leido) {
                    Instrumento i = j_instrumento.get<Instrumento>();
                    instrumentos_db.push_back(i);
                    if (i.id >= proximo_id) {
                        proximo_id = i.id + 1;
                    }
                }
            }
            cout << "Instrumentos cargados desde " << archivo_datos << endl;
        }
        catch (json::parse_error& e) {
            cerr << "Error al parsear JSON: " << e.what() << endl;
        }
        catch (json::type_error& e) {
            cerr << "Error de tipo JSON: " << e.what() << endl;
        }
        archivo.close();
    }
    else {
        cout << "No se encontró " << archivo_datos << ". Se iniciará con inventario vacío." << endl;
    }

    if (instrumentos_db.empty() && proximo_id < 1) {
        proximo_id = 1;
    }
    else if (!instrumentos_db.empty()) {
        int max_id = 0;
        for (const auto& i : instrumentos_db) {
            if (i.id > max_id) max_id = i.id;
        }
        if (proximo_id <= max_id) {
            proximo_id = max_id + 1;
        }
    }
}

int main(void) {
    Server svr;

    cargar_instrumentos();

    // Endpoint POST: Crear un nuevo instrumento
    svr.Post("/instrumento", [&](const Request& req, Response& res) {
        res.set_header("Access-Control-Allow-Origin", "*");
        res.set_header("Access-Control-Allow-Methods", "GET, POST, PUT, DELETE, OPTIONS");
        res.set_header("Access-Control-Allow-Headers", "Content-Type");

        try {
            json j_body = json::parse(req.body);
            Instrumento i_nuevo;

            // Validación básica de campos obligatorios
            if (!j_body.contains("instrumento") || !j_body.contains("marca") ||
                !j_body.contains("modelo") || !j_body.contains("precio") ||
                !j_body.contains("cantidad")) {
                res.status = 400;
                res.set_content("Faltan campos obligatorios: instrumento, marca, modelo, precio, cantidad", "text/plain; charset=utf-8");
                return;
            }
            from_json(j_body, i_nuevo);

            lock_guard<mutex> lock(db_mutex);
            i_nuevo.id = proximo_id++;
            instrumentos_db.push_back(i_nuevo);
            guardar_instrumentos_con_lock_adquirido();

            json j_respuesta = i_nuevo;
            res.set_content(j_respuesta.dump(4), "application/json; charset=utf-8");
            res.status = 201;
        }
        catch (json::parse_error& e) {
            res.status = 400;
            res.set_content("JSON mal formado: " + string(e.what()), "text/plain; charset=utf-8");
        }
        catch (json::type_error& e) {
            res.status = 400;
            res.set_content("Error en tipo de datos: " + string(e.what()), "text/plain; charset=utf-8");
        }
        catch (const exception& e) {
            res.status = 500;
            res.set_content("Error interno: " + string(e.what()), "text/plain; charset=utf-8");
        }
        });

    // Endpoint GET: Obtener todos los instrumentos
    svr.Get("/instrumentos", [&](const Request& req, Response& res) {
        res.set_header("Access-Control-Allow-Origin", "*");
        res.set_header("Access-Control-Allow-Methods", "GET, POST, PUT, DELETE, OPTIONS");
        res.set_header("Access-Control-Allow-Headers", "Content-Type");

        lock_guard<mutex> lock(db_mutex);
        json j_array_respuesta = instrumentos_db;
        res.set_content(j_array_respuesta.dump(4), "application/json; charset=utf-8");
        });
    // Endpoint GET: Obtener un instrumento específico por ID
    svr.Get(R"(/instrumento/(\d+))", [&](const Request& req, Response& res) {
        res.set_header("Access-Control-Allow-Origin", "*");
        res.set_header("Access-Control-Allow-Methods", "GET, POST, PUT, DELETE, OPTIONS");
        res.set_header("Access-Control-Allow-Headers", "Content-Type");

        int id_instrumento = stoi(req.matches[1].str());

        lock_guard<mutex> lock(db_mutex);
        auto it = find_if(instrumentos_db.begin(), instrumentos_db.end(),
            [id_instrumento](const Instrumento& i) { return i.id == id_instrumento; });

        if (it != instrumentos_db.end()) {
            json j_instrumento_respuesta = *it;
            res.set_content(j_instrumento_respuesta.dump(4), "application/json; charset=utf-8");
        }
        else {
            res.status = 404;
            res.set_content("Instrumento no encontrado", "text/plain; charset=utf-8");
        }
        });

    // Endpoint PUT: Actualizar un instrumento existente por ID
    svr.Put(R"(/instrumento/(\d+))", [&](const Request& req, Response& res) {
        res.set_header("Access-Control-Allow-Origin", "*");
        res.set_header("Access-Control-Allow-Methods", "GET, POST, PUT, DELETE, OPTIONS");
        res.set_header("Access-Control-Allow-Headers", "Content-Type");

        int id_instrumento = stoi(req.matches[1].str());

        try {
            json j_actualizacion = json::parse(req.body);

            lock_guard<mutex> lock(db_mutex);
            auto it = find_if(instrumentos_db.begin(), instrumentos_db.end(),
                [id_instrumento](const Instrumento& i) { return i.id == id_instrumento; });

            if (it != instrumentos_db.end()) {
                if (j_actualizacion.contains("instrumento")) it->instrumento = j_actualizacion["instrumento"].get<string>();
                if (j_actualizacion.contains("marca")) it->marca = j_actualizacion["marca"].get<string>();
                if (j_actualizacion.contains("modelo")) it->modelo = j_actualizacion["modelo"].get<string>();
                if (j_actualizacion.contains("precio")) it->precio = j_actualizacion["precio"].get<double>();
                if (j_actualizacion.contains("cantidad")) it->cantidad = j_actualizacion["cantidad"].get<int>();

                guardar_instrumentos_con_lock_adquirido();

                json j_respuesta = *it;
                res.set_content(j_respuesta.dump(4), "application/json; charset=utf-8");
            }
            else {
                res.status = 404;
                res.set_content("Instrumento no encontrado", "text/plain; charset=utf-8");
            }
        }
        catch (json::parse_error& e) {
            res.status = 400;
            res.set_content("JSON mal formado: " + string(e.what()), "text/plain; charset=utf-8");
        }
        catch (json::type_error& e) {
            res.status = 400;
            res.set_content("Error en tipo de datos: " + string(e.what()), "text/plain; charset=utf-8");
        }
        catch (const exception& e) {
            res.status = 500;
            res.set_content("Error interno: " + string(e.what()), "text/plain; charset=utf-8");
        }
        });

    // Endpoint DELETE: Eliminar un instrumento por ID
    svr.Delete(R"(/instrumento/(\d+))", [&](const Request& req, Response& res) {
        res.set_header("Access-Control-Allow-Origin", "*");
        res.set_header("Access-Control-Allow-Methods", "GET, POST, PUT, DELETE, OPTIONS");
        res.set_header("Access-Control-Allow-Headers", "Content-Type");

        int id_instrumento = stoi(req.matches[1].str());

        lock_guard<mutex> lock(db_mutex);
        auto it = find_if(instrumentos_db.begin(), instrumentos_db.end(),
            [id_instrumento](const Instrumento& i) { return i.id == id_instrumento; });

        if (it != instrumentos_db.end()) {
            instrumentos_db.erase(it);
            guardar_instrumentos_con_lock_adquirido();
            res.status = 204; // No Content
        }
        else {
            res.status = 404;
            res.set_content("Instrumento no encontrado", "text/plain; charset=utf-8");
        }
        });

    // Endpoint OPTIONS: soporte CORS
    svr.Options(R"(.*)", [](const Request& req, Response& res) {
        res.set_header("Access-Control-Allow-Origin", "*");
        res.set_header("Access-Control-Allow-Methods", "GET, POST, PUT, DELETE, OPTIONS");
        res.set_header("Access-Control-Allow-Headers", "Content-Type");
        res.status = 204;
        });

    cout << "Servidor CRUD de instrumentos iniciando en http://localhost:8080" << endl;
    svr.listen("0.0.0.0", 8080);

    return 0;
}
