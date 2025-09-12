#include "main.h"


int main(int argc, char* argv[]) {
    saludar("master");

t_log* logger;
t_config* config;
char* puerto_escucha;
char* log_level;


config = config_create("master.config");


puerto_escucha = config_get_string_value(config, "PUERTO_ESCUCHA");
log_level = config_get_string_value(config, "LOG_LEVEL");


logger = log_create("log.log", "master", 1, log_level);

int server_worker = iniciar_servidor(puerto_escucha);
log_info(logger, "Servidor listo para recibir al cliente worker");
int cliente_worker = esperar_cliente(server_worker);

	while (1) {
		int cod_op = recibir_operacion(cliente_worker);
		switch (cod_op) {
		case MENSAJE:
			recibir_mensaje(cliente_worker);
			break;
		case -1:
			log_error(logger, "el cliente se desconecto. Terminando servidor");
			return EXIT_FAILURE;
		default:
			log_warning(logger,"Operacion desconocida. No quieras meter la pata");
			break;
		}
	}  

int server_query_control = iniciar_servidor(puerto_escucha);
log_info(logger, "Servidor listo para recibir al cliente query control");
int cliente_query_control = esperar_cliente(server_query_control);

	while (1) {
		int cod_op = recibir_operacion(cliente_query_control);
		switch (cod_op) {
		case MENSAJE:
			recibir_mensaje(cliente_query_control);
			break;
		case -1:
			log_error(logger, "el cliente se desconecto. Terminando servidor");
			return EXIT_FAILURE;
		default:
			log_warning(logger,"Operacion desconocida. No quieras meter la pata");
			break;
		}
	}  


    return 0;
}

