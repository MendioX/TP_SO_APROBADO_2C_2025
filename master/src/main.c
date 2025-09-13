#include "main.h"

char* path;
t_log* logger;

int main(int argc, char* argv[]) {
    saludar("master");

	

	t_config* config;
	
	config = config_create("master.config");

	logger = log_create("log.log", "master", 1, LOG_LEVEL_DEBUG);

	int server_master = iniciar_servidor_master();

	log_info(logger, "Servidor listo para recibir al cliente query");

	int cliente_query = esperar_cliente(server_master);

	t_list* path;

    int cod_op = recibir_operacion(cliente_query);
	
	path = recibir_paquete(cliente_query);

	
	log_info(logger, "Me llegaron los siguientes valores:\n");
	
	list_iterate(path, (void*) iterator);
	
	int server_master_worker = iniciar_servidor_master();

	log_info(logger, "Servidor listo para recibir al cliente worker");

	int cliente_worker = esperar_cliente(server_master_worker);

	log_info(logger, "Cliente worker conectado, se le envia el path");

	t_paquete* un_paquete;

	un_paquete = crear_paquete();

	agregar_a_paquete(un_paquete,path, sizeof(path));

	enviar_paquete(un_paquete,cliente_worker);

	return EXIT_SUCCESS;
}

void iterator(char* value) {
	log_info(logger,"%s", value);
}




