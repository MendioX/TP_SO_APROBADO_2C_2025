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
    int query_asignada; // solo para tracking
} worker;


typedef enum {
    STATE_NEW,
    STATE_READY,
    STATE_EXEC,
    STATE_BLOCKED,
    STATE_EXIT
} query_state_t;

typedef struct{
    int id;
    int prioridad;
    char* archivo_query;
    query_state_t estado;
    int aging_counter;
} query;

extern t_list* lista_workers;
extern t_dictionary* conexiones;



// Colas globales
extern t_queue* q_ready;
extern t_queue* q_exec;  
extern t_queue* q_exit;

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


void planificar_fifo();

void planificar_prioridades();

void asignar_a_worker( query* q_element_exec);

void enviar_query_a_worker(int fd_worker, query* q_element_exec);

void update_master_structs(int query_id, int fd_worker);

#endif