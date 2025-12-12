#include "querys.h"

char* IP_MASTER = NULL;
char* PUERTO_MASTER = NULL;
char* LOG_LEVEL= NULL;


int fd_sv_master = NULL ;


void iniciar_config(){

	t_config* storage_config = config_create(string_from_format("configs/%s.cfg", archivo_config));
	
	if(storage_config == NULL){
		perror("Error al cargar el config");
		exit(EXIT_FAILURE);
	}


	PUERTO_MASTER = config_get_string_value(storage_config,"PUERTO_MASTER");
	IP_MASTER = config_get_string_value(storage_config,"IP_MASTER");
	LOG_LEVEL = config_get_string_value(storage_config,"LOG_LEVEL");


}






void * hilo_query(){


	fd_sv_master = crear_conexion(IP_MASTER,PUERTO_MASTER);

	if (fd_sv_master == NULL)
	{
		log_error(query_log,"## Query Finalizada - Fallo la conexion a Master");

	}else{

		log_info(query_log, "## Conexión al Master exitosa. IP: %s , Puerto: %s ", IP_MASTER , PUERTO_MASTER);

	}


		struct MyStructureMessage* msg = crear_mensaje();

		msg->modulo_name = QUERY;
		msg->request = HANDSHAKE;
		msg->response = OK;
		msg->text = "SOY UN QUERY";
		msg->query_name = strdup(archivo_query);
		msg->query_prioridad = prioridad;

		// request

		enviar_struct(msg,fd_sv_master);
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
				
				log_info(query_log, "## Lectura realizada: File <File:%s>, contenido: <%s>", msg_recibido->INFOWorkerStorage.tag , msg_recibido->text);
			}
						

			if (msg_recibido->request == END_QUERY)
			{
				
				close(fd_sv_master);
				log_info(query_log, "## Query Finalizada - END");
				return NULL;
			}



			if (msg_recibido->request == ERROR_WORKER)
			{
				
				close(fd_sv_master);
				log_info(query_log, "## Query Finalizada - DESCONEXION DE WORKER");
				return NULL;
			}
		
		
			break;
	

		}
	}
		


}