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

    /* ---------------- ARCHIVOS DE CONFIGURACION ---------------- */

	config = config_create("query_control.config");

	ip_master = config_get_string_value(config, "IP_MASTER");
	puerto_master = config_get_string_value(config, "PUERTO_MASTER");

	

	// Creamos una conexión hacia el servidor master
	conexion_master = crear_conexion(ip, puerto);

	size_t bytes;

	int32_t handshake = 1;
	int32_t result;

	bytes = send(conexion_master, &handshake, sizeof(int32_t),0);
	bytes = recv(conexion_master, &result, sizeof(int32_t), MSG_WAITALL);

	if (result == 0){
		// Handshake OK
		log_info(logger, "Handshake OK con master");
	} else {
		// Hanshake ERROR
		log_info(logger, "Handshake ERROR con master");
	}

    char* path_archivo = "path";


	// Enviamos al servidor el valor de path_archivo como mensaje

	enviar_mensaje(path_archivo,conexion_master);

	terminar_programa(conexion, logger, config);

    /* Y por ultimo, hay que liberar lo que utilizamos (conexion, log y config) */
    close(conexion_master;
    log_destroy(logger);
	config_destroy(config);

    return 0;
}

