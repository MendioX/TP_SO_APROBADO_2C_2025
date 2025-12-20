#include "querys.h"

char* IP_MASTER = NULL;
char* PUERTO_MASTER = NULL;
char* LOG_LEVEL= NULL;


int fd_sv_master = NULL ;

t_config* query_config = NULL;

void iniciar_config(){

	signal(SIGINT, manejar_senal_terminacion);   // Ctrl+C
    signal(SIGTERM, manejar_senal_terminacion);  // kill command
    signal(SIGSEGV, manejar_senal_terminacion);  // Segmentation fault

	char* config_path = string_from_format("configs/%s.cfg", archivo_config);
	// t_config* query_config = config_create(string_from_format("configs/%s.cfg", archivo_config));
	 query_config = config_create(config_path);

	  free(config_path);
	if(query_config == NULL){
		perror("Error al cargar el config");
		exit(EXIT_FAILURE);
	}


	PUERTO_MASTER = (char*)config_get_string_value(query_config,"PUERTO_MASTER");
	IP_MASTER = (char*)config_get_string_value(query_config,"IP_MASTER");
	LOG_LEVEL = (char*)config_get_string_value(query_config,"LOG_LEVEL");


}






void * hilo_query(){


	fd_sv_master = crear_conexion(IP_MASTER,PUERTO_MASTER);

	if (fd_sv_master == NULL)
	{
		log_error(query_log,"## Query Finalizada - Fallo la conexion a Master");
		return NULL;

	}else{

		log_info(query_log, "## Conexión al Master exitosa. IP: %s , Puerto: %s ", IP_MASTER , PUERTO_MASTER);

	}


		struct MyStructureMessage* msg = crear_mensaje();

		msg->modulo_name = QUERY;
		msg->request = HANDSHAKE;
		msg->response = OK;
		free(msg->text);
		msg->text = strdup("SOY UN QUERY");
		free(msg->query_name);
		msg->query_name = strdup(archivo_query);
		msg->query_prioridad = prioridad;

		// request

		enviar_struct(msg,fd_sv_master);
		destruir_struct(msg);
		log_info(query_log, "## Solicitud de ejecución de Query: %s, prioridad: %d", archivo_query, prioridad);

	

		//response


		while (true)
	{
	
	
		int cod_op = recibir_operacion(fd_sv_master);

    switch (cod_op) {

		case DESCONEXION:
			log_info(query_log,"FIN POR DESCONEXION DEL MASTER");
		return NULL;
        case MENSAJE:
            log_info(query_log,"NO SE ACEPTAN MENSAJES, SOLO PAQUETES, REVISE SU ESTRUCTURA");
            break;
        case PAQUETE:

		    log_info(query_log,"LLEGO UN PAQUETE");
             struct MyStructureMessage* msg_recibido = recibir_struct(fd_sv_master);

			//  log_info(query_log, 
			
			// 	"%d\n%d\n%d\n%d\n%s\n", 
			// 		msg_recibido->message_code,
			// 		msg_recibido->modulo_name,
			// 		msg_recibido->request,
			// 		msg_recibido->response,
			// 		msg_recibido->text
			// );

			if (msg_recibido->request == DATA_READ)
			{
				
				log_info(query_log, "## Lectura realizada: File <%s:%s>, contenido: <%s>", msg_recibido->INFOWorkerStorage.tag ,msg_recibido->query_name,msg_recibido->text);
			}
						

			if (msg_recibido->request == END_QUERY)
			{
				
				close(fd_sv_master);
				log_info(query_log, "## Query Finalizada - %s", msg_recibido->text);

				destruir_struct(msg_recibido);
				return NULL;
			}



			if (msg_recibido->request == ERROR_WORKER)
			{
				
				close(fd_sv_master);
				log_info(query_log, "## Query Finalizada - DESCONEXION DE WORKER");

				destruir_struct(msg_recibido);
				return NULL;
			}
		
			destruir_struct(msg_recibido);
			break;
	

		}
	}
		


}



void limpiar_todos_recursos() {
    // 1. Liberar strings globales (SI los copiaste con strdup)
		// if (PUERTO_MASTER) {
		// 	free(PUERTO_MASTER);
		// 	PUERTO_MASTER = NULL;
		// }
		// if (IP_MASTER) {
		// 	free(IP_MASTER);
		// 	IP_MASTER = NULL;
		// }
		// if (LOG_LEVEL) {
		// 	free(LOG_LEVEL);
		// 	LOG_LEVEL = NULL;
		// }
		
	  if (archivo_config) {
        free(archivo_config);
        archivo_config = NULL;
    }


	  if (archivo_query) {
        free(archivo_query);
        archivo_query = NULL;
    }
    

    // 2. Destruir configuraciones
    if (query_config) {
        config_destroy(query_config);
        query_config = NULL;
    }
 
  
    

    
    // 6. Liberar logger si existe
    if (query_log) {
        log_destroy(query_log);
        query_log = NULL;
    }
    
    printf("\n✅ Recursos liberados correctamente\n");
}


void manejar_senal_terminacion(int signal_num) {
    printf("\n🔴 Señal %d recibida. Finalizando limpiamente...\n", signal_num);
    
    // Si usas logging:
    if (query_log) {
        log_info(query_log, "Se recibió señal %d. Liberando recursos...", signal_num);
    }
    
    limpiar_todos_recursos();
    exit(0);
}