#include "include/gestor.h"

void* memoria_usuario;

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

// Manejo WRITE y READ de la Memoria de Usuario
void inicializar_memoria_usuario() {
    memoria_usuario = malloc(TAM_MEMORIA);
    if(memoria_usuario == NULL) {
        log_error(LOGGER_MEMORIA, "Error al inicializar la memoria de usuario");
        exit(EXIT_FAILURE);
    }
    memset(memoria_sistema, 0, TAM_MEMORIA);
    log_info(LOGGER_MEMORIA, "Memoria de Usuario inicializada con tamanio: %d", TAM_MEMORIA);
}