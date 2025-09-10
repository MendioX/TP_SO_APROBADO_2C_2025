#include "querys.h"

char* IP_MASTER = NULL;
char* PUERTO_MASTER = NULL;
char* LOG_LEVEL= NULL;


int fd_sv_master = NULL ;


void iniciar_config(){

	t_config* storage_config = config_create(string_from_format("../configs/%s.cfg", archivo_config));
	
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


		struct MyStructureMessage msg;

		msg.message_code = COD_1;
		msg.modulo_name = QUERY;
		msg.request = HANDSHAKE;
		msg.response = OK;
		msg.text = "MENSAJITO";

		// request

		enviar_struct(&msg,fd_sv_master);

	
		


}