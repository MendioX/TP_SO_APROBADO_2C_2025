#include "main.h"

int main(int argc, char* argv[]) {
    saludar("query_control");

	int conexion_master;
	char* ip_master;
	char* puerto_master;

	t_log* logger;
	t_config* config;

	/* ---------------- LOGGING ---------------- */

    logger = log_create("log.log", "query_control", 1, LOG_LEVEL_DEBUG);

	config = config_create("query_control.config");

	ip_master = config_get_string_value(config, "IP_MASTER");
	puerto_master = config_get_string_value(config, "PUERTO_MASTER");

	// Creamos una conexión hacia el servidor master
	conexion_master = crear_conexion(ip_master, puerto_master);

    char* path_archivo = "c://path";

	t_paquete* un_paquete;

	un_paquete = crear_paquete();

	agregar_a_paquete(un_paquete,path_archivo, sizeof(path_archivo));

	enviar_paquete(un_paquete,conexion_master);


    close(conexion_master);
    log_destroy(logger);
	config_destroy(config);

    return 0;
}

