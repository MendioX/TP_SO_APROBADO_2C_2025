#include <utils/hello.h>
#include "main.h"
int main(int argc, char* argv[]) {
    t_log* logger;
    t_config* config; 
	int conexion;
    char* ip;
	char* puerto;
	

	logger = iniciar_logger();
	config = iniciar_config();

    ip = config_get_string_value(config,"IP"); // guardar los valores de config en mis variables
	puerto = config_get_string_value(config,"PUERTO");
	

    // Creamos una conexión hacia el servidor
	conexion = crear_conexion(ip, puerto);
	log_info(logger,"se establecio la conexion");
	char* mensaje = "hola como estas?";
	enviar_mensaje(mensaje,conexion);

	
	log_info(logger,"se mando el mensaje");
	char* mensajeRecibido = recibir_mensaje(conexion);
	log_info(logger,"se recibio la respuesta: %s",mensajeRecibido);
	terminar_programa(conexion, logger, config);
    
    return 0;
}

t_config* iniciar_config(void)
{
	t_config* nuevo_config = config_create("query_control.config");
	if(nuevo_config == NULL){
		perror("no se pudo crear el config");
		exit(EXIT_FAILURE);
	}
	return nuevo_config;
}

void terminar_programa(int conexion, t_log* logger, t_config* config)
{
	/* Y por ultimo, hay que liberar lo que utilizamos (conexion, log y config) 
	  con las funciones de las commons y del TP mencionadas en el enunciado */
	  log_destroy(logger);
	  config_destroy(config);
	  liberar_conexion(conexion);
}
t_log* iniciar_logger(void)
{
	t_log* nuevo_logger = log_create("query_control.log","CLIENTE_LOGGER",true,LOG_LEVEL_INFO);
	if(nuevo_logger == NULL){
		perror("no se pudo crear el log, no se pudo crear o encontrar el archivo");
		exit(EXIT_FAILURE);
	}
	return nuevo_logger;
}