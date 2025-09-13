#include "main.h"

int main(int argc, char* argv[]) {
    saludar("worker");
	
	int conexion_storage;
	char* ip_storage;
	char* puerto_storage;
	int conexion_master;
	char* ip_master;
	char* puerto_master;

	t_log* logger;
	t_config* config;


	config = config_create("worker.config");

	logger = log_create("log.log", "worker", 1, LOG_LEVEL_DEBUG);


	ip_storage = config_get_string_value(config, "IP_STORAGE");
	puerto_storage = config_get_string_value(config, "PUERTO_STORAGE");

	ip_master = config_get_string_value(config, "IP_MASTER");
	puerto_master = config_get_string_value(config, "PUERTO_MASTER");


	conexion_master = crear_conexion(ip_master, puerto_master);

	log_info(logger, "conectado al master");

	recibir_mensaje(conexion_master, logger);

	conexion_storage = crear_conexion(ip_storage, puerto_storage);

	log_info(logger, "conectado al storage");

	char* valor = "tamanio";

	enviar_mensaje(valor, conexion_storage); 

	recibir_mensaje(conexion_storage, logger);


	close(conexion_storage);
	close(conexion_master);
	log_destroy(logger);
	config_destroy(config);

    return 0;
}
