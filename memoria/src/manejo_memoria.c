#include "include/gestor.h"

bool hay_espacio_libre(uint32_t tamanio) {
    if (tamanio_disponible >= tamanio) {
        asignar_espacio(tamanio);
        return true;
    } else {
        return false;
    }
}

void asignar_espacio(uint32_t tamanio){
    tamanio_disponible -= tamanio;
}
