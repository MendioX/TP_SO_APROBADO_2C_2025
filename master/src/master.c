#include "master.h"


char* PUERTO_ESCUCHA = NULL;
char* ALGORITMO_PLANIFICACION = NULL;
int TIEMPO_AGING ;
char* LOG_LEVEL = NULL;

t_dictionary* conexiones;
t_list* lista_workers;

 
 t_queue* q_ready;
 t_queue* q_exec;  
 t_queue* q_exit;

int id_global_counter = 0;


sem_t sem_query_ready;   // cuántas queries hay en ready
sem_t sem_worker_libre;  // cuántos workers libres hay
pthread_mutex_t mutex_ready;
pthread_mutex_t mutex_workers;
pthread_mutex_t mutex_exec;pthread_mutex_t mutex_exec;pthread_mutex_t mutex_exec;
pthread_mutex_t mutex_exit;

void iniciar_config(){

	// inicio diccionario queue y lista - levanto config
	conexiones = dictionary_create();

	lista_workers = list_create();

	q_ready = queue_create();
	q_exec = queue_create();
	q_exit = queue_create();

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


				switch (msj_recibido->request){

				case HANDSHAKE:


						log_info(master_log,"LLEGO UN PAQUETE");
						
		
						log_info(master_log, 
					
						"%d\n%d\n%d\n%d\n%s\n%s\n%d\n", 
						msj_recibido->message_code,
						msj_recibido->modulo_name,
						msj_recibido->request,
						msj_recibido->response,
						msj_recibido->text,
						msj_recibido->query_name,
						msj_recibido->query_prioridad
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

								switch (msj_recibido->modulo_name){
									
								case QUERY:
									/* encolamos la query en la esructura */

									query* nueva_query = malloc(sizeof(query));
									nueva_query->archivo_query = strdup(msj_recibido->query_name); //ajustar struct para que le llegue el dato correcto
									nueva_query->id = id_global_counter;
									nueva_query->prioridad = msj_recibido->query_prioridad; //ajustar struct para que le llegue el dato correcto
									nueva_query->aging_counter = 0;
									nueva_query->estado = STATE_READY;
									queue_push(q_ready, nueva_query);

									sem_post(&sem_query_ready); 
									
								break;

								case WORKER:
									/* Agregamos el worker a la lista para que pueda ser planificado por el maaster */

										worker* nuevo = malloc(sizeof(worker));
										nuevo->fd = fd_nuevo_cliente;
										nuevo->libre = true;  // al inicio lo podés marcar como libre

											list_add(lista_workers, nuevo);

											sem_post(&sem_worker_libre);
											sem_post(&sem_master_ready);
											
									break;
								
								}


						id_global_counter++;

					break;

					case END_QUERY:

							if (msj_recibido->modulo_name == WORKER)
							{
								

								update_master_structs(msj_recibido->query_id , fd_nuevo_cliente);


							}
					

					break;



				}


		break;
	 }
	}
}




void * hilo_planificacion (){

	log_info(master_log, "Corriendo planificador");
	
		if ( strcmp(ALGORITMO_PLANIFICACION, "FIFO") == 0)
		{
			log_info(master_log, "INICIANDO FIFO");
			planificar_fifo();
		}
		if ( strcmp(ALGORITMO_PLANIFICACION, "PRIORIDADES") == 0){

			log_info(master_log, "INICIANDO PRIORIDADES CON AGING");
			//EJECUTAMOS EL OTRO ALGORITMO
		}

		log_info(master_log, "No se pudo iniciar planificador.. :(");

	
	
}




void planificar_fifo() {
    // while (hay_worker_libre() && !queue_is_empty(q_ready)) {
	while (true	){
		sem_wait(&sem_query_ready);   // espero que haya al menos 1 query
        sem_wait(&sem_worker_libre);  // espero que haya al menos 1 worker libre

        pthread_mutex_lock(&mutex_ready);
        query* q_element = queue_pop(q_ready);
        pthread_mutex_unlock(&mutex_ready);

        q_element->estado = STATE_EXEC;

        pthread_mutex_lock(&mutex_exec);
        queue_push(q_exec, q_element);
        pthread_mutex_unlock(&mutex_exec);

        asignar_a_worker(q_element);
    }
}



void planificar_prioridades(){
	// a desarrollar
} 


void asignar_a_worker(query* q_element_exec){

	pthread_mutex_lock(&mutex_workers);

    // Buscar el primer worker libre
    bool _esta_libre(void* elem) {
        return ((worker*)elem)->libre == true;
    }

    worker* worker_element = list_find(lista_workers, _esta_libre);

    if (worker_element == NULL) {
        // Esto no debería pasar porque usamos semáforo sem_worker_libre
        log_error(master_log, "No se encontró worker libre, algo está mal");
        pthread_mutex_unlock(&mutex_workers);
        return;
    }

    // Marcar el worker como ocupado
    worker_element->libre = false;
    worker_element->query_asignada = q_element_exec->id;

    pthread_mutex_unlock(&mutex_workers);

    log_info(master_log, "Asignando query-id %d al worker FD=%d", 
             q_element_exec->id, worker_element->fd);

    // 🚀 Enviar la query al worker vía socket

     enviar_query_a_worker(worker_element->fd, q_element_exec);

    // No posteamos sem_worker_libre aquí, porque el worker aún está ocupado.
    // Lo haremos cuando el worker nos avise que terminó.

}


void enviar_query_a_worker(int fd_worker, query* q_element_exec){

	struct MyStructureMessage* msg = crear_mensaje();

		msg->message_code = COD_1;
		msg->modulo_name = MASTER;
		msg->request = INIT_QUERY;
		msg->response = OK;
		msg->text = "Dispatch de Query";
		msg->query_name = strdup(q_element_exec->archivo_query); // aca va el path de la query
		// msg->query_prioridad = q_element_exec->prioridad;

		// request

		enviar_struct(msg,fd_worker);

}


void update_master_structs(int query_id, int fd_worker){
		
			// termina la query
	   log_info(master_log, "Query finalizada: query_id=%d (FD worker=%d)", 
             query_id, fd_worker);

		if (strcmp(ALGORITMO_PLANIFICACION, "FIFO") == 0)
		{

        pthread_mutex_lock(&mutex_exec);

        // Buscar la query en q_exec
        query* q_found = NULL;
        t_list* aux_list = list_create();

        while (!queue_is_empty(q_exec)) {
            query* q_aux = queue_pop(q_exec);

            if (q_aux->id == query_id) {
                q_found = q_aux;
                q_found->estado = STATE_EXIT;
            }

            // Los que no son la query terminada vuelven a exec
            if (q_aux->id != query_id)
                list_add(aux_list, q_aux);
        }

        // Restaurar la cola exec con los elementos restantes
        for (int i = 0; i < list_size(aux_list); i++)
            queue_push(q_exec, list_get(aux_list, i));

        list_destroy(aux_list);

        pthread_mutex_unlock(&mutex_exec);

        // Si encontramos la query, la pasamos a EXIT
        if (q_found != NULL) {
            pthread_mutex_lock(&mutex_exit);
            queue_push(q_exit, q_found);
            pthread_mutex_unlock(&mutex_exit);

            log_info(master_log, 
                "Query %d movida de EXEC a EXIT correctamente", q_found->id);
        } else {
            log_error(master_log, 
                "No se encontró la query %d en la cola EXEC", query_id);
        }

        // Actualizar estado del worker en la lista
			pthread_mutex_lock(&mutex_workers);

			/*worker* w = list_find(lista_workers, (void*) bool (worker* elem) {
				return elem->fd == fd_worker;
			});
			

			if (w != NULL) {
				w->libre = true;
				w->query_asignada = -1;
			}
			*/

			pthread_mutex_unlock(&mutex_workers);

        // Liberamos un worker para que planificar_fifo pueda seguir
        sem_post(&sem_worker_libre);

		}
		
	
}
