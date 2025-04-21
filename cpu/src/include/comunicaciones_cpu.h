#ifndef COMUNICACIONES_H_
#define COMUNICACIONES_H_

// RECIBIR PAQUETES
t_instruccion* recibir_instruccion(int);
t_instruccion* deserializar_instruccion(t_buffer*);

// ENVIO DE PAQUETES
void pedir_instruccion_memoria(uint32_t, int);
void devolver_control_a_kernel();

#endif //COMUNICACIONES_H_