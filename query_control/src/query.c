#include <query.h>
char* IP_MASTER=NULL;
char* PUERTO_MASTER=NULL;
char* LOG_LEVEL=NULL;
t_log* query_log;
int fd_sv_master=0;


void inicializar_query(char* archivo_config, char* archivo_query, int prioridad){ //archivo_query es el PATH de archivo_config
    
	inicializar_log();
    inicializar_config(archivo_config);
    crear_conexion(IP_MASTER, PUERTO_MASTER);


}	

void inicializar_log(){

	query_log = log_create( "query.log", "QUERY_LOGGER", 1, LOG_LEVEL_INFO);
	if(query_log == NULL){
		perror("Error al cargar el log");
		exit(EXIT_FAILURE);
	}
}

void inicializar_config(char* archivo_config){

	t_config* query_config = config_create(archivo_config);
	
	if(query_config == NULL){
		perror("Error al cargar el config");
		exit(EXIT_FAILURE);
	}

    IP_MASTER= config_get_string_value(query_config, "IP_MASTER");

    PUERTO_MASTER= config_get_string_value(query_config,"PUERTO_MASTER");

    LOG_LEVEL = config_get_string_value(query_config,"LOG_LEVEL");


}

void* enviarPath(void* arg){
	
 	struct parametrosQuery* p = (struct parametrosQuery*) arg; 
    
	printf("Archivo: %s | Prioridad: %d\n", p->text, p->prioridad);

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
		msg.parametrosQ.text = p->text;
		msg.parametrosQ.prioridad=p->prioridad;
		// request

		enviar_struct(&msg,fd_sv_master);



		//response


		while (true){
	
	
		int cod_op = recibir_operacion(fd_sv_master);

		switch (cod_op) {
			case MENSAJE:
				log_info(query_log,"NO SE ACEPTAN MENSAJES, SOLO PAQUETES, REVISE SU ESTRUCTURA");
				break;
			case PAQUETE:

				log_info(query_log,"LLEGO UN PAQUETE");
				struct MyStructureMessage* msg_recibido = recibir_struct(fd_sv_master);

				log_info(query_log, 
				
					"%d\n%d\n%d\n%d\n%s\n", 
						msg_recibido->message_code,
						msg_recibido->modulo_name,
						msg_recibido->request,
						msg_recibido->response,
						msg_recibido->parametrosQ.text
				);

				if (msg_recibido->request == END_QUERY)
				{
					
					close(fd_sv_master);
					log_info(query_log, "FINALIZANDO CONSULTA - MATO HILO");
					return NULL;
				}
			
				break;
		

			}
		}
		
}
