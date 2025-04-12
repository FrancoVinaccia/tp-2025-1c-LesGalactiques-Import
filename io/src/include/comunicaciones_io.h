#ifndef COMUNICACIONES_H_
#define COMUNICACIONES_H_

void enviar_hanshake_io(int, op_code, char*);
t_pcb_io* recibir_pcb_io(int);
t_pcb_io* deserializar_pcb_io(t_buffer*);
void enviar_respuesta_kernel(int, op_code, int);
void enviar_pcb_recien_levantado(int, op_code, t_pcb_io*);

#endif //COMUNICACIONES_H_