#include <master.h>

char* PUERTO_ESCUCHA=NULL;
char* ALGORITMO_PLANIFICACION=NULL;
int TIEMPO_AGING=0;
char* LOG_LEVEL=NULL;
int fd_socket_servidor=0;
t_log* master_log;

void inicializar_master(){
    
	inicializar_log();
    inicializar_config();
    fd_socket_servidor= iniciar_servidor(PUERTO_ESCUCHA,master_log,"SERVIDOR MASTER INICIADO");
	recibirPATH(fd_socket_servidor);

}

void inicializar_log(){

	master_log = log_create( "master.log", "MASTER_LOGGER", 1, LOG_LEVEL_INFO);
	if(master_log == NULL){
		perror("Error al cargar el log");
		exit(EXIT_FAILURE);
	}
}

void inicializar_config(){

	t_config* master_config = config_create("master_config");
	
	if(master_config == NULL){
		perror("Error al cargar el config");
		exit(EXIT_FAILURE);
	}

    PUERTO_ESCUCHA=config_get_string_value(master_config,"PUERTO_ESCUCHA");
    ALGORITMO_PLANIFICACION=config_get_string_value(master_config,"ALGORITMO_PLANIFICACION");
    TIEMPO_AGING=config_get_int_value(master_config,"TIEMPO_AGING");
    LOG_LEVEL = config_get_string_value(master_config,"LOG_LEVEL");

	
}

void recibirPATH(int socket){
	
	recibir_mensaje(socket, "MENSAJE RECIBIDO: ");




}