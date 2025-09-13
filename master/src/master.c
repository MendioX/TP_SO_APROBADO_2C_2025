#include "master.h"


char* PUERTO_ESCUCHA = NULL;
char* ALGORITMO_PLANIFICACION = NULL;
int TIEMPO_AGING ;
char* LOG_LEVEL = NULL;

t_dictionary* conexiones;
t_list* lista_workers;
t_queue* q_querys_ready;

int id_global_counter = 0;

void iniciar_config(){

	// inicio diccionario queue y lista - levanto config
	conexiones = dictionary_create();

	lista_workers = list_create();

	q_querys_ready = queue_create();

	t_config* master_config = config_create(string_from_format("configs/%s.cfg", archivo_config));
	
	if(master_config == NULL){
		perror("Error al cargar el config");
		exit(EXIT_FAILURE);
	}


	PUERTO_ESCUCHA = config_get_string_value(master_config,"PUERTO_ESCUCHA");
    ALGORITMO_PLANIFICACION = config_get_string_value(master_config,"ALGORITMO_PLANIFICACION");
    TIEMPO_AGING = config_get_int_value(master_config,"TIEMPO_AGING");
    LOG_LEVEL = config_get_string_value(master_config,"LOG_LEVEL");

  
}



void * hilo_conexiones(){



while (true)
{
    int fd_nuevo_cliente  =   esperar_cliente(fd_sv_master,master_log,"Cliente conectado");
   
	

	int cod_op = recibir_operacion(fd_nuevo_cliente);

	struct MyStructureMessage* msj_recibido = recibir_struct(fd_nuevo_cliente);

	 switch (cod_op) {
        case MENSAJE:
			log_info(master_log,"NO SE ACEPTAN MENSAJES, SOLO PAQUETES, REVISE SU ESTRUCTURA");
		break;
		case PAQUETE:


				switch (msj_recibido->request)
				{
				case HANDSHAKE:


						log_info(master_log,"LLEGO UN PAQUETE");
						
		
						log_info(master_log, 
					
						"%d\n%d\n%d\n%d\n%s\n", 
						msj_recibido->message_code,
						msj_recibido->modulo_name,
						msj_recibido->request,
						msj_recibido->response,
						msj_recibido->text
					);
		

						conexion_t* nueva = malloc(sizeof(conexion_t));
						nueva->id = id_global_counter;
						nueva->fd = fd_nuevo_cliente;
						nueva->module_name = msj_recibido->modulo_name;
						nueva->active = true; 

						//DICCIONARIO PARA ALMACERAR CONEXIONES ACTIVAS DEL MASTER 
						char* clave = string_itoa(id_global_counter);
						dictionary_put(conexiones, clave, nueva);

						


						free(clave); 

						switch (msj_recibido->modulo_name)
						{
						case QUERY:
							/* encolamos la query en la esructura */

							query* nueva_query = malloc(sizeof(query));
							nueva_query->archivo_query = msj_recibido->text; //ajustar struct para que le llegue el dato correcto
							nueva_query->id = id_global_counter;
							nueva_query->prioridad = msj_recibido->text; //ajustar struct para que le llegue el dato correcto

							queue_push(q_querys_ready, nueva_query);
							
						break;

						case WORKER:
							/* Agregamos el worker a la lista para que pueda ser planificado por el maaster */

								worker* nuevo = malloc(sizeof(worker));
								nuevo->fd = fd_nuevo_cliente;
								nuevo->libre = true;  // al inicio lo podés marcar como libre

									list_add(lista_workers, nuevo);

									sem_post(&sem_master_ready);
							break;
						
						}


						

					break;
				
				}


		id_global_counter++;
		break;
	 }
	}
}




void * hilo_planificacion (){

	log_info(master_log, "Corriendo planificador");
	while (true)
	{
		/* code */
		
	}
	
	
}