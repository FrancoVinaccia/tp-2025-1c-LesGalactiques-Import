#ifndef MANEJO_MEMORIA_H_
#define MANEJO_MEMORIA_H_

#include "paginacion.h" //Raroo

extern void* memoria_usuario;
extern t_list* frames_memoria;
extern int frames_libres;

typedef struct {
    uint32_t pid;
    uint32_t nro_pag;
    int inicio;
    int fin;
    bool ocupado;
} t_frame;

t_proceso_memoria* obtener_proceso_memoria(uint32_t);

bool hay_espacio_libre(int);
int liberar_espacio_memoria(t_proceso_memoria*, bool);
int eliminar_proceso(t_proceso_memoria*);
int asignar_marco(uint32_t, int);
void eliminar_tablas_multinivel(t_list*);

// Manejo pedidos CPU
uint32_t obtener_marco_por_direccion(t_pedido_marco*);
uint32_t obtener_marco_pagina(t_proceso_memoria*, uint32_t);
void* obtener_contenido_pagina(t_proceso_memoria*, uint32_t);

// Manejo WRITE y READ de la Memoria de Usuario
void inicializar_memoria_usuario();
void actualizar_contenido_pagina(t_tlb_a_actualizar*);

bool no_esta_en_lista(t_list*, uint32_t);

#endif //MANEJO_MEMORIA_H_