#ifndef MASTER_H
#define MASTER_H


#include <utils/utils.h>
#include <errno.h>


typedef struct {
    int id;
    int worker_id;
    int fd;
    MODULE_NAME module_name;
    bool active;  // o un enum si querés más prolijo
} conexion_t;



typedef struct {
    int conexion_id;
    int worker_id;
    int fd;        // file descriptor del socket del worker
    bool libre;    // indica si está libre o no
    int query_asignada; // solo para tracking
    bool desalojar;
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
    int pc;
    int fd; // lo ponemos para saber a donde mandar el response cuando tengamos novedades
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
extern int id_global_counter_workers;

// Agrega después de tus variables globales:
extern t_config* master_config_global ;
extern t_config* network_config_global ;


void iniciar_config();


void * hilo_conexiones(); // este hilo atiende las nuevas conexiones, identifica al dispositivo y encola a los mismos

void * hilo_planificacion(); // hilo que se activa una vez que tenemos querys y workers conectados 

void * hilo_aging();

void* hilo_response_worker(void* arg);

void* hilo_monitor_conexiones(void* _);

void planificar_fifo();

void planificar_prioridades();

void asignar_a_worker_fifo( query* q_element_exec);

void asignar_a_worker_prio();

void asignar_a_worker_libre();

int list_find_index(t_list* list, void* element);

void enviar_query_a_worker(worker* worker_element, query* q_element_exec);

void update_master_structs(int query_id, int fd_worker);

void update_by_disconnect_query(int id_query);

void update_by_disconnect_worker(int id_query);

void update_by_end(int id_query ,  int pc_update , int worker_id , char* motivo);

void update_by_interrupt (int id_query , int pc_update ,int id_worker);

void update_by_data_read (int id_query,  char* data ,  char* tag, char* file);

void aumentar_prioridades();

void desalojar_worker(int fd_worker);

query* obtener_query_mayor_prioridad(t_queue* q_ready); 

query* obtener_query_menor_prioridad(t_queue* q_exec); 

worker* find_worker_by_query(int query_id);
void mover_query_a_exec(query* q);
bool _esta_libre(void* elem);
bool _buscar_por_query_id(void* elem);
worker* buscar_worker_por_id(int id);
void log_status_queues(); 
void limpiar_todos_recursos(); 
void manejar_senal_terminacion(int signal_num) ;
#endif