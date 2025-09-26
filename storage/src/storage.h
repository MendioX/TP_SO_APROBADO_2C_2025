#ifndef STORAGE_H
#define STORAGE_H


#include <utils/utils.h>

extern char* PUERTO_ESCUCHA;
extern bool FRESH_START;
extern char* PUNTO_MONTAJE;
extern int RETARDO_OPERACION;
extern int RETARDO_ACCESO_BLOQUE;
extern char* LOG_LEVEL;

extern t_log* storage_log ;
extern int fd_server;
extern char* archivo_config;


void iniciar_config();


void* atender_peticiones(void* fd_cliente_conectado);
void inicializar_archivos();

#endif