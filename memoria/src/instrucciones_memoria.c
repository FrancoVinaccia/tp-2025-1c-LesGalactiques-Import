#include "include/gestor.h"

t_list* asignar_instrucciones(t_proceso_memoria* proceso) {
    t_list* lista_instrucciones = list_create();
    char path[256];
    strcpy(path, PATH_INSTRUCCIONES);
    strcat(path, proceso->path);
    // strcpy(path, "/home/utnso/scripts-pruebas/");
    // strcpy(path, "../../utils/tests/");
    // strcat(path, proceso->path);

    log_warning(LOGGER_MEMORIA, "Asignando instrucciones para el proceso %d desde el archivo: %s", proceso->pid, path);
    FILE* file = fopen(path, "r");
    if (file == NULL) {
        log_error(LOGGER_MEMORIA, "Error al abrir el archivo de pseudocodigo: %s", path);
        return NULL;
    }

    char line[100];
    while(fgets(line, sizeof(line), file) != NULL) {
        t_instruccion_memoria* inst = malloc(sizeof(t_instruccion_memoria));

        inst->nombre = calloc(1,100);
        inst->param1 = calloc(1,100);
        inst->param2 = calloc(1,100);

        //int elementos = sscanf(line, "%s %s %s", inst->nombre, inst->param1, inst->param2);

        sscanf(line, "%99s %99s %99s", inst->nombre, inst->param1, inst->param2); //MAGIA CHINA 
        log_warning(LOGGER_MEMORIA, "Instruccion leida: %s %s %s", inst->nombre, inst->param1, inst->param2);

        // if(elementos == 2) {
        //     inst->param2 = "";
        // } else if(elementos == 1) {
        //     inst->param1 = "";
        //     inst->param2 = "";
        // }

        list_add(lista_instrucciones, inst);
    }

    fclose(file);
    
    return lista_instrucciones;
}

t_instruccion_memoria* buscar_instruccion(t_pedido_instruccion* pedido) {
    for(int i=0; i < list_size(lista_procesos); i++) {
        t_proceso_memoria* proceso = list_get(lista_procesos, i);
        if(proceso->pid == pedido->pid) {
            return list_get(proceso->instrucciones, pedido->pc);
        }
    }
    return NULL;
}