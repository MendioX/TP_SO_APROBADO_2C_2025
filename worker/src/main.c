#include "main.h"

int main(int argc, char* argv[]) {
    saludar("worker");
	/*---------------------------------------------------PARTE 2-------------------------------------------------------------*/

	int conexion;
	char* ip;
	char* puerto;
	char* valor;

	t_log* logger;
	t_config* config;

	/* ---------------- LOGGING ---------------- */

    logger = log_create("log.log", "Worker", 1, LOG_LEVEL_DEBUG);

    config = config_create("worker.config");

	ip = config_get_string_value(config, "IP");
	puerto = config_get_string_value(config, "PUERTO");
	valor = config_get_string_value(config, "CLAVE");
	

	// Creamos una conexión hacia el servidor
	conexion = crear_conexion(ip, puerto);

	size_t bytes;

	int32_t handshake = 1;
	int32_t result;

	bytes = send(conexion, &handshake, sizeof(int32_t),0);
	bytes = recv(conexion, &result, sizeof(int32_t), MSG_WAITALL);

	if (result == 0){
		// Handshake OK
		log_info(logger, "Handshake OK");
	} else {
		// Hanshake ERROR
		log_info(logger, "Handshake ERROR");
	}


	// Enviamos al servidor el valor de CLAVE como mensaje

	enviar_mensaje(valor,conexion);

	// Armamos y enviamos el paquete
	//paquetin = paquete(conexion);

	//enviar_paquete();

	terminar_programa(conexion, logger, config);

	/*---------------------------------------------------PARTE 5-------------------------------------------------------------*/
	// Proximamente

    return 0;
}
