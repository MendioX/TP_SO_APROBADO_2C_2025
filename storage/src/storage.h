#ifndef STORAGE_H
#define STORAGE_H


#include <utils/utils.h>

#include <sys/types.h>
#include <sys/stat.h>
#include <unistd.h>
#include <stdbool.h>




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

void iniciar_superbloque();


void* atender_peticiones(void* fd_cliente_conectado);
void inicializar_file_system();

void crear_punto_de_montaje();
void crear_physical_blocks_path();
void crear_files_path();
void verificar_dir(char* path);
bool existe_dir(const char* path);
void* hilo_server();


#endif