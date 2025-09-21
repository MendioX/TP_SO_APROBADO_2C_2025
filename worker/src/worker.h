#ifndef WORKER_H
#define WORKER_H


#include <utils/utils.h>

extern char* modulo_config;

extern int id_worker;



extern char* IP_MASTER;
extern char* PUERTO_MASTER;
extern char* IP_STORAGE;
extern char* PUERTO_STORAGE;
extern int TAM_MEMORIA;
extern int RETARDO_MEMORIA;
extern char*  ALGORITMO_REEMPLAZO;
extern char* PATH_SCRIPTS;
extern char* LOG_LEVEL;


extern t_log* worker_log;
extern int fd_master, fd_storage;

void iniciar_config();


void * worker_main();
void queryControl(FILE* archivo,int pc);

#endif