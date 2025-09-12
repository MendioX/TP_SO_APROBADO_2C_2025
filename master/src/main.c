#include <utils/hello.h>
#include "main.h"
int main(int argc, char* argv[]) {
    saludar("master");
	t_log* logger ;
    logger = log_create("master.log", "Servidor", true, LOG_LEVEL_DEBUG);

	int server_master = iniciar_servidor();
	log_info(logger, "master listo para recibir al query_Control");
	int client_query_control = esperar_cliente(server_master);
	char* mensaje;
	
    t_list* lista;
	while (1) {
		int cod_op = recibir_operacion(client_query_control);
		switch (cod_op) {
		case MENSAJE:
				mensaje = recibir_mensaje(client_query_control);
				if(strcmp(mensaje,"hola como estas?")==0){
					enviar_mensaje("todo bien",client_query_control);
				}
				free(mensaje);
			break;
		case PAQUETE:
			lista = recibir_paquete(client_query_control);
			log_info(logger, "Me llegaron los siguientes valores:\n");
			list_iterate(lista, (void*) iterator);
			break;
		case -1:
			log_error(logger, "el cliente se desconecto. Terminando servidor");
			return EXIT_FAILURE;
		default:
			log_warning(logger,"Operacion desconocida");
			break;
		}
	}
    return EXIT_SUCCESS;
    
}
void iterator(char* value) {
	log_info(logger,"%s", value);
}
