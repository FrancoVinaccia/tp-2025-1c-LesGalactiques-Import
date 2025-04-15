#ifndef COMUNICACIONES_H_
#define COMUNICACIONES_H_

char* deserializar_nombre_io(t_buffer*);
char* recibir_nombre_io(int);
void enviar_peticion_io(int , op_code , t_pcb_kernel* ,int);
void enviar_proceso_creado(uint32_t, int ,char*);
void enviar_proceso_cpu(int, t_pcb_kernel*);

#endif //COMUNICACIONES_H_