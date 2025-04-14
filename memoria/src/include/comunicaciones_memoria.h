#ifndef COMUNICACIONES_H_
#define COMUNICACIONES_H_

t_proceso_memoria* recibir_proceso(int);
t_proceso_memoria* deserializar_proceso(t_buffer*);
t_pedido_instruccion* recibir_pedido_instruccion(int);
t_pedido_instruccion* deserializar_pedido_instruccion(t_buffer*);
void enviar_instruccion(t_instruccion_memoria*);

#endif //COMUNICACIONES_H_