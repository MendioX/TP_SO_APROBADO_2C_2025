#include <master.h>

char* PUERTO_ESCUCHA=NULL;
char* ALGORITMO_PLANIFICACION=NULL;
int TIEMPO_AGING=0;
char* LOG_LEVEL=NULL;
int fd_socket_servidor=0;
t_log* master_log;
int id_global_counter = 0;
t_dictionary* conexiones;
t_list* lista_workers;
t_queue* q_querys_ready;


void inicializar_master(char* master_config){
    
	inicializar_log();
    inicializar_config(master_config);
    fd_socket_servidor= iniciar_servidor(PUERTO_ESCUCHA,master_log,"SERVIDOR MASTER INICIADO");
	//recibirPATH(fd_socket_servidor);

}

void inicializar_log(){

	master_log = log_create( "master.log", "MASTER_LOGGER", 1, LOG_LEVEL_INFO);
	if(master_log == NULL){
		perror("Error al cargar el log");
		exit(EXIT_FAILURE);
	}
}

void inicializar_config(char* archivo){

	t_config* master_config = config_create(archivo);
	
	if(master_config == NULL){
		perror("Error al cargar el config");
		exit(EXIT_FAILURE);
	}

    PUERTO_ESCUCHA=config_get_string_value(master_config,"PUERTO_ESCUCHA");
    ALGORITMO_PLANIFICACION=config_get_string_value(master_config,"ALGORITMO_PLANIFICACION");
    TIEMPO_AGING=config_get_int_value(master_config,"TIEMPO_AGING");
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
								nueva_query->archivo_query = msj_recibido->parametrosQ.text; //ajustar struct para que le llegue el dato correcto
								nueva_query->id = id_global_counter;
								nueva_query->prioridad = msj_recibido->parametrosQ.prioridad; //ajustar struct para que le llegue el dato correcto

								queue_push(q_querys_ready, nueva_query);
								
							break;

							case WORKER:
								/* Agregamos el worker a la lista para que pueda ser planificado por el maaster */

									worker* nuevo = malloc(sizeof(worker));
									nuevo->fd = fd_nuevo_cliente;
									nuevo->libre = true;  // al inicio lo podés marcar como libre

										list_add(lista_workers, nuevo);

										//sem_post(&sem_master_ready);
								break;
							
							}


							

						break;
					
					}


			id_global_counter++;
			break;
		}
		}
}
