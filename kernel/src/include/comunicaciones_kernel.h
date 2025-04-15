#ifndef COMUNICACIONES_H_
#define COMUNICACIONES_H_

char* deserializar_nombre_io(t_buffer*);
char* recibir_nombre_io(int);
void enviar_peticion_io(int , op_code , t_pcb_kernel* , int);
// TODO
void enviar_proceso_creado(t_pcb_kernel*, char*, int);

#endif //COMUNICACIONES_H_