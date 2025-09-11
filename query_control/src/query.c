#include <query.h>
char* IP_MASTER=NULL;
char* PUERTO_MASTER=NULL;
char* LOG_LEVEL=NULL;
t_log* query_log;
int fdsocket=0;


void inicializar_query(char* archivo_config, char* archivo_query, int prioridad){ //archivo_query es el PATH de archivo_config
    
	inicializar_log();
    inicializar_config(archivo_config);
    crear_conexion(IP_MASTER, PUERTO_MASTER);


}	

void inicializar_log(){

	query_log = log_create( "query.log", "QUERY_LOGGER", 1, LOG_LEVEL_INFO);
	if(query_log == NULL){
		perror("Error al cargar el log");
		exit(EXIT_FAILURE);
	}
}

void inicializar_config(char* archivo_config){

	t_config* query_config = config_create(archivo_config);
	
	if(query_config == NULL){
		perror("Error al cargar el config");
		exit(EXIT_FAILURE);
	}

    IP_MASTER= config_get_string_value(query_config, "IP_MASTER");

    PUERTO_MASTER= config_get_string_value(query_config,"PUERTO_MASTER");

    LOG_LEVEL = config_get_string_value(query_config,"LOG_LEVEL");


}

void enviarPath(char* archivo_query){
	
	int err;

	struct addrinfo hints, *server_info;

	memset(&hints, 0, sizeof(hints));
	hints.ai_family = AF_INET;
	hints.ai_socktype = SOCK_STREAM;

	err = getaddrinfo(IP_MASTER, PUERTO_MASTER, &hints, &server_info);

	fdsocket = socket(server_info->ai_family,
							server_info->ai_socktype,
							server_info->ai_protocol);
	freeaddrinfo(server_info);

	enviar_mensaje(archivo_query,fdsocket);

}
