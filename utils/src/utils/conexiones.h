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

typedef enum
{
	MENSAJE,
	PAQUETE,
	HANDSHAKE,
	RPTA_HANDSHAKE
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