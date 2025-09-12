#ifndef MASTER_H
#define MASTER_H


#include <utils/utils.h>

typedef struct {
    int id;
    int fd;
    MODULE_NAME module_name;
    bool active;  // o un enum si querés más prolijo
} conexion_t;



typedef struct {
    int fd;        // file descriptor del socket del worker
    bool libre;    // indica si está libre o no
} worker;


typedef struct{
    int id;
    int prioridad;
    char* archivo_query;

} query;

extern t_list* lista_workers;
extern t_dictionary* conexiones;
extern t_queue* q_querys_ready;

extern sem_t sem_master_ready;
extern t_log* master_log;
extern char* PUERTO_ESCUCHA;
extern char* ALGORITMO_PLANIFICACION;
extern int TIEMPO_AGING;
extern char* LOG_LEVEL;

extern char* archivo_config;

extern t_log* master_log ;
extern int fd_sv_master;
extern int id_global_counter;

void iniciar_config();


void * hilo_conexiones(); // este hilo atiende las nuevas conexiones, identifica al dispositivo y encola a los mismos

void * hilo_planificacion(); // hilo que se activa una vez que tenemos querys y workers conectados 
#endif