#ifndef COMUNICACIONES_H_
#define COMUNICACIONES_H_

void enviar_hanshake_io(int, op_code, char*);
t_pcb_io* recibir_pcb_io(int);
t_pcb_io* deserializar_pcb_io(t_buffer*);

#endif //COMUNICACIONES_H_