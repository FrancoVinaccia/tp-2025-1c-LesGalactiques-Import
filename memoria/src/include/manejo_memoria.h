#ifndef MANEJO_MEMORIA_H_
#define MANEJO_MEMORIA_H_

extern void* memoria_usuario;

bool hay_espacio_libre(int);
void asignar_espacio(int);
int liberar_espacio_memoria(t_proceso_memoria*);
void eliminar_proceso(t_proceso_memoria*);

// Manejo WRITE y READ de la Memoria de Usuario
void inicializar_memoria_usuario();

#endif //MANEJO_MEMORIA_H_