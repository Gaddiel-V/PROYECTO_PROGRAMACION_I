#ifndef INSTRUMENTO_H
#define INSTRUMENTO_H

#include <string>
#include "json.hpp"

using namespace std;
using json = nlohmann::ordered_json;

struct Instrumento {
    int id;
    string instrumento;
    string marca;
    string modelo;
    double precio;
    int cantidad;

    friend void to_json(json& j, const Instrumento& i) {
        j = json{
            {"id", i.id},
            {"instrumento", i.instrumento},
            {"marca", i.marca},
            {"modelo", i.modelo},
            {"precio", i.precio},
            {"cantidad", i.cantidad}
        };
    }

    friend void from_json(const json& j, Instrumento& i) {
        if (j.contains("id")) j.at("id").get_to(i.id);
        if (j.contains("instrumento")) j.at("instrumento").get_to(i.instrumento);
        if (j.contains("marca")) j.at("marca").get_to(i.marca);
        if (j.contains("modelo")) j.at("modelo").get_to(i.modelo);
        if (j.contains("precio")) j.at("precio").get_to(i.precio);
        if (j.contains("cantidad")) j.at("cantidad").get_to(i.cantidad);
    }
};

#endif
#pragma once
