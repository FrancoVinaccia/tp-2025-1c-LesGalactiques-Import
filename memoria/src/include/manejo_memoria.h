#ifndef MANEJO_MEMORIA_H_
#define MANEJO_MEMORIA_H_

extern void* memoria_usuario;

bool hay_espacio_libre(uint32_t);
void asignar_espacio(uint32_t);

// Manejo WRITE y READ de la Memoria de Usuario
void inicializar_memoria_usuario();

#endif //MANEJO_MEMORIA_H_