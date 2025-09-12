#include <stdio.h>
#include <stdlib.h>
#include <signal.h>
#include <unistd.h>
#include <sys/socket.h>
#include <netdb.h>
#include <string.h>
#include <commons/log.h>
#include <commons/config.h>
#include <commons/collections/list.h>
#include <assert.h>
#include <readline/readline.h>
#include <commons/string.h>
#include <pthread.h>
#include <commons/collections/queue.h>
typedef enum
{
    MENSAJE,
	PAQUETE,
	
}op_code;


typedef struct
{
	int size;
	void* stream;
} t_buffer;



typedef struct
{
	op_code codigo_operacion;
	t_buffer* buffer;
} t_paquete;



typedef enum
{   

    COD_1,
    COD_2,
    
}MESSAGE_CODE;


typedef enum
{   

    STORAGE,
    QUERY,
    MASTER,
    WORKER,
    
}MODULE_NAME;


typedef enum
{   
    HANDSHAKE,
    INIT_QUERY,
    RUN_QUERY,
    END_QUERY,
    
    
}REQUEST;



typedef enum
{   

  OK,
  ERROR,
    
}RESPONSE;

struct parametrosQuery{
    char* text;
    int prioridad;
};

struct MyStructureMessage {
    
    MESSAGE_CODE message_code;
    MODULE_NAME modulo_name;
    REQUEST request;
    RESPONSE response;
    struct parametrosQuery parametrosQ;
};



//Operaciones Servidor
int iniciar_servidor(char* puerto, t_log* un_log, char* msj_servidor);
int esperar_cliente(int socket_servidor, t_log* un_log, char* msj);

//Operaciones Cliente
int crear_conexion(char *ip, char* puerto);

void* recibir_mensaje(int socket_cliente, t_log* logger);
void enviar_mensaje(char* mensaje, int socket_cliente);
t_paquete* crear_paquete(void);
void agregar_a_paquete(t_paquete* paquete, void* valor, int tamanio);
void enviar_paquete(t_paquete* paquete, int socket_cliente);
void* serializar_paquete(t_paquete* paquete, int bytes);
void eliminar_paquete(t_paquete* paquete);
void crear_buffer(t_paquete* paquete);
void liberar_conexion(int socket_cliente);
void* recibir_buffer(int* size, int socket_cliente);
t_list* recibir_paquete(int socket_cliente);
int recibir_operacion(int socket_cliente);
int identificar_modulo(int argc, char *argv[] , char** param_name, int param_id);
void enviar_struct(struct MyStructureMessage* my_struct, int socket_cliente);
struct MyStructureMessage* recibir_struct(int socket_cliente);