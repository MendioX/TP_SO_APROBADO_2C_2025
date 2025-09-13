#include "main.h"


int main(int argc, char* argv[]) {
    saludar("storage");

	t_log* logger;
	t_config* config;
	

	config = config_create("storage.config");

	logger = log_create("log.log", "storage", 1, LOG_LEVEL_DEBUG);

	int server_storage = iniciar_servidor_storage();

	log_info(logger, "Servidor listo para recibir al cliente");

	int cliente_worker = esperar_cliente(server_storage);

	char* respuesta_tamanio = "999";


	t_list* lista;
	while (1) {
		int cod_op = recibir_operacion(cliente_worker);
		switch (cod_op) {
		case MENSAJE:
			recibir_mensaje(cliente_worker, logger);
			enviar_mensaje(respuesta_tamanio, cliente_worker); 
			break;
		case PAQUETE:
			lista = recibir_paquete(cliente_worker);
			log_info(logger, "Me llegaron los siguientes valores:\n");
			//list_iterate(lista, (void*) iterator);
			break;
		case -1:
			log_error(logger, "el cliente se desconecto. Terminando servidor");
			return EXIT_FAILURE;
		default:
			log_warning(logger,"Operacion desconocida. No quieras meter la pata");
			break;
		}
	}
	return EXIT_SUCCESS;
}
/*
void iterator(char* value) {
	log_info(logger,"%s", value);
}
*/