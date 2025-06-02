#ifndef PAGINACION_H_
#define PAGINACION_H_


typedef struct {
    uint32_t pid;
    uint32_t nro_pag;
    t_entrada_tabla* sgte;
    uint32_t marco;
} t_entrada_tabla;

typedef struct {
    uint32_t nro_nivel;
    t_list* entradas;
} t_tabla;

extern t_list* tablas;

void inicializar_tablas();

#endif //PAGINACION_H_