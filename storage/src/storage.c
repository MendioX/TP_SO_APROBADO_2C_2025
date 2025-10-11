#include "storage.h"

 char* PUERTO_ESCUCHA=NULL;
 bool FRESH_START=NULL;
 char* PUNTO_MONTAJE=NULL;
 int RETARDO_OPERACION;
 int RETARDO_ACCESO_BLOQUE;
 char* LOG_LEVEL=NULL;

void iniciar_config(){

	t_config* storage_config = config_create(string_from_format("/home/utnso/tp-2025-2c-KernelPanic/storage/configs/storage1.cfg", archivo_config));
	
	
	if(storage_config == NULL){
		perror("Error al cargar el config");
		exit(EXIT_FAILURE);
	}


	PUERTO_ESCUCHA = config_get_string_value(storage_config,"PUERTO_ESCUCHA");
	FRESH_START= (strcmp(config_get_string_value(storage_config,"FRESH_START"), "TRUE") == 0) ? true : false;
	RETARDO_OPERACION= config_get_int_value(storage_config,"RETARDO_OPERACION");
	RETARDO_ACCESO_BLOQUE=config_get_int_value(storage_config,"RETARDO_ACCESO_BLOQUE");
	PUNTO_MONTAJE=config_get_string_value(storage_config,"PUNTO_MONTAJE");
	LOG_LEVEL=config_get_string_value(storage_config,"LOG_LEVEL");

	printf("archivo de config levantado\n");


}

/*
void* atender_peticiones(void* fd_cliente_conectado){

	log_info(storage_log,"HILO DE ATENCION DE PETICIONES");

	int fd_cliente = *((int*)fd_cliente_conectado);  // convertís el puntero
    
	free(fd_cliente_conectado); 
	
	while (true)
	{
	
	
		int cod_op = recibir_operacion(fd_cliente);

    switch (cod_op) {
        case MENSAJE:
            log_info(storage_log,"NO SE ACEPTAN MENSAJES, SOLO PAQUETES, REVISE SU ESTRUCTURA");
            break;
        case PAQUETE:

		    log_info(storage_log,"LLEGO UN PAQUETE");
             struct MyStructureMessage* msg_recibido = recibir_struct(fd_cliente);

			 log_info(storage_log, 
			
				"%d\n%d\n%d\n%d\n%s\n%d\n%s\n%s", 
					msg_recibido->message_code,
					msg_recibido->modulo_name,
					msg_recibido->request,
					msg_recibido->response,
					msg_recibido->text,
					msg_recibido->INFOWorkerStorage.instruccion, //En el ejemplo lcomo solo hacer un recv (creo) le llega solo CREATE (con enum = 0) y la info de ese create (dos strings)
					msg_recibido->query_name, //Lo estoy usando para el nombre del file
					msg_recibido->INFOWorkerStorage.tag
			);

			if (msg_recibido->request == END_QUERY)
			{
				
				close(fd_cliente);
				log_info(storage_log, "FINALIZANDO CONSULTA - MATO HILO");
				return NULL;
			}
		
			break;
	

		}
	}
	
	

}
*/