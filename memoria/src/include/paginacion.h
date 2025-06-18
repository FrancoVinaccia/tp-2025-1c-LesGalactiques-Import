#ifndef PAGINACION_H_
#define PAGINACION_H_

typedef struct {
    uint32_t nivel;
    uint32_t nro_tabla;
    t_list* entradas;
} t_tabla;

typedef struct {
    uint32_t nro_pag;
    t_tabla* sgte;
    uint32_t marco;
} t_entrada_tabla;


extern t_list* tablas;

void asignar_tablas_proceso(t_proceso_memoria* proceso);

#endif //PAGINACION_H_