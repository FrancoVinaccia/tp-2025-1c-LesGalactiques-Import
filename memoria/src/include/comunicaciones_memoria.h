#ifndef COMUNICACIONES_H_
#define COMUNICACIONES_H_

t_proceso_memoria* recibir_proceso(int);
t_proceso_memoria* deserializar_proceso(t_buffer*);
t_pedido_instruccion* recibir_pedido_instruccion(int);
t_pedido_instruccion* deserializar_pedido_instruccion(t_buffer*);
t_pedido_marco* recibir_pedido_marco(int);
t_pedido_marco* deserializar_pedido_marco(t_buffer*);
t_pedido_contenido* recibir_pedido_contenido(int);
t_pedido_contenido* deserializar_pedido_contenido(t_buffer*);
void enviar_instruccion(int, t_instruccion_memoria*, op_code);
void enviar_handshake_memoria(int, op_code);

#endif //COMUNICACIONES_H_