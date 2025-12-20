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
int id_global_counter_workers = 9000; // especulamos en que no van a correr 9000 querys durante la vida del sistema :)
int query_id_para_buscar; 

sem_t sem_query_ready;   // cuántas queries hay en ready
sem_t sem_worker_libre;  // cuántos workers libres hay
sem_t sem_worker_libre_desalojado; // signal solo para desalojo
pthread_mutex_t mutex_ready;
pthread_mutex_t mutex_workers;
pthread_mutex_t mutex_exec;
pthread_mutex_t mutex_exit;
pthread_mutex_t mutex_conexiones;
pthread_mutex_t mutex_plani_desalojo;
pthread_mutex_t mutex_interrupt;

// Agrega después de tus variables globales:
t_config* master_config_global = NULL;
t_config* network_config_global = NULL;


void iniciar_config(){
    signal(SIGINT, manejar_senal_terminacion);   // Ctrl+C
    signal(SIGTERM, manejar_senal_terminacion);  // kill command
    signal(SIGSEGV, manejar_senal_terminacion);  // Segmentation fault

	// inicio diccionario queue y lista - levanto config
	conexiones = dictionary_create();

	lista_workers = list_create();

	q_ready = queue_create();
	q_exec = queue_create();
	q_exit = queue_create();

	// t_config* master_config = config_create(string_from_format("configs/%s.cfg", archivo_config));
    //  t_config *network_config = config_create("configs/network.cfg");
      char * config_path = string_from_format("configs/%s.cfg", archivo_config);
     char * network_path = strdup("configs/network.cfg");
     master_config_global = config_create(config_path);
     network_config_global = config_create(network_path);

    free(config_path);
    free(network_path);

    //t_config *master_config = config_create(string_from_format("/home/utnso/tp-2025-2c-KernelPanic/master/configs/master1.cfg", archivo_config));

	
	if(master_config_global == NULL){
		perror("Error al cargar el config");
		exit(EXIT_FAILURE);
	}

    if(network_config_global == NULL){
		perror("Error al cargar el config RED");
		exit(EXIT_FAILURE);
	}


	PUERTO_ESCUCHA = (char*)config_get_string_value(network_config_global,"PUERTO_ESCUCHA");
    ALGORITMO_PLANIFICACION = (char*)config_get_string_value(master_config_global,"ALGORITMO_PLANIFICACION");
    TIEMPO_AGING = config_get_int_value(master_config_global,"TIEMPO_AGING");
    LOG_LEVEL = (char*)config_get_string_value(master_config_global,"LOG_LEVEL");

        if (!PUERTO_ESCUCHA || !ALGORITMO_PLANIFICACION || !LOG_LEVEL) {
        perror("❌ Error: valores de configuración nulos");
        exit(EXIT_FAILURE);
    }

        // config_destroy(master_config);
        // config_destroy(network_config);
  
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


						// log_info(master_log,"LLEGO UN PAQUETE");
						
		
                            // log_info(master_log, 
                        
                            // "%d\n%d\n%d\n%d\n%s\n%s\n%d\n", 
                            // msj_recibido->message_code,
                            // msj_recibido->modulo_name,
                            // msj_recibido->request,
                            // msj_recibido->response,
                            // msj_recibido->text,
                            // msj_recibido->query_name,
                            // msj_recibido->query_prioridad
                            // );
            

						conexion_t* nueva = malloc(sizeof(conexion_t));
						nueva->id =  msj_recibido->modulo_name == QUERY ? (id_global_counter) : (id_global_counter_workers);
                        nueva->worker_id = msj_recibido->modulo_name == WORKER ? msj_recibido->worker_id : -1;
						nueva->fd = fd_nuevo_cliente;
						nueva->module_name = msj_recibido->modulo_name;
						nueva->active = true; 

						//DICCIONARIO PARA ALMACERAR CONEXIONES ACTIVAS DEL MASTER 
						char* clave = msj_recibido->modulo_name == QUERY ? string_itoa(id_global_counter) : string_itoa(id_global_counter_workers);
						dictionary_put(conexiones, clave, nueva);


						free(clave); 

								switch (msj_recibido->modulo_name){
									
								case QUERY:
									/* encolamos la query en la esructura */

									query* nueva_query = malloc(sizeof(query));
                                    // free(nueva_query->archivo_query);
									nueva_query->archivo_query = strdup(msj_recibido->query_name); //ajustar struct para que le llegue el dato correcto
									nueva_query->id = id_global_counter;
									nueva_query->prioridad = msj_recibido->query_prioridad; //ajustar struct para que le llegue el dato correcto
									nueva_query->aging_counter = 0;
									nueva_query->pc = 0;
									nueva_query->fd = fd_nuevo_cliente;
									nueva_query->estado = STATE_READY;
									queue_push(q_ready, nueva_query);

									sem_post(&sem_query_ready); 

                                    log_info(master_log,"## Se conecta un Query Control para ejecutar la Query <%s> con prioridad <%d> - Id asignado: <%d>. Nivel multiprocesamiento <%d>",nueva_query->archivo_query,msj_recibido->query_prioridad,id_global_counter, list_size(lista_workers));
									id_global_counter++;
								break;

								case WORKER:
									/* Agregamos el worker a la lista para que pueda ser planificado por el maaster */

										worker* nuevo = malloc(sizeof(worker));
										nuevo->fd = fd_nuevo_cliente;
										nuevo->libre = true;  // al inicio lo podés marcar como libre
                                        nuevo->worker_id = msj_recibido->worker_id;
                                        nuevo->conexion_id = id_global_counter_workers;
                                        nuevo->desalojar = false;
											list_add(lista_workers, nuevo);

											sem_post(&sem_worker_libre);
											sem_post(&sem_master_ready);
                                            log_info(master_log,"## Se conecta el Worker <%d> - Cantidad total de Workers: <%d>",msj_recibido->worker_id , list_size(lista_workers));
										id_global_counter_workers++;	
									break;
								
								}


						
                        //  log_status_queues();
					break;


				}


		break;
	 }

     destruir_struct(msj_recibido);
	}
}




void * hilo_planificacion (){

	log_info(master_log, "Corriendo planificador");
	
		if ( strcmp(ALGORITMO_PLANIFICACION, "FIFO") == 0)
		{
			log_info(master_log, "INICIANDO FIFO");
			planificar_fifo();
		} else if ( strcmp(ALGORITMO_PLANIFICACION, "PRIORIDADES") == 0){

			
			//EJECUTAMOS EL OTRO ALGORITMO

            if(TIEMPO_AGING != 0){
            log_info(master_log, "INICIANDO PRIORIDADES CON AGING");
			pthread_t thread_aging;
			pthread_create(&thread_aging, NULL, hilo_aging, NULL);
			pthread_detach(thread_aging); 
            } else{
                 log_info(master_log, "INICIANDO PRIORIDADES SIN AGING");
            }
			planificar_prioridades();
		} else {

			log_info(master_log, "No se pudo iniciar planificador.. :(");

		}

		
	
	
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

        asignar_a_worker_fifo(q_element);
    }
}



void planificar_prioridades() {

    while (true) {
        // Espera hasta que haya al menos una query lista

        sem_wait(&sem_query_ready);
         log_info(master_log,"entró planificador ->sem_query_ready");
        pthread_mutex_lock(&mutex_plani_desalojo);
        // Tomamos la query de mayor prioridad en READY
        pthread_mutex_lock(&mutex_ready);
        query* q_ready_elem = obtener_query_mayor_prioridad(q_ready); //retorna sin quitarla
        pthread_mutex_unlock(&mutex_ready);

        if (!q_ready_elem){
            pthread_mutex_unlock(&mutex_plani_desalojo);
            continue; // por si no se recupero nada, no deberia pasar

        }

        // Buscamos un worker libre
        pthread_mutex_lock(&mutex_workers);
        worker* worker_element = list_find(lista_workers, _esta_libre);
        pthread_mutex_unlock(&mutex_workers);

        if (worker_element != NULL) {
			sem_wait(&sem_worker_libre);
            //  Hay un worker libre → la ejecutamos directamente
            asignar_a_worker_libre(worker_element,q_ready_elem);
			// asignar_a_worker(q_ready_elem);
             log_info(master_log,"worker_element id=%d , libre=%d",worker_element->worker_id , worker_element->libre );
            q_ready_elem->estado = STATE_EXEC;
            mover_query_a_exec(q_ready_elem); // movemos de ready a exec

                // worker_element->libre = false;
                // worker_element->query_asignada = q_ready_elem->id;
			// log_status_queues();

        } else {
            
            pthread_mutex_lock(&mutex_exec);
            query* q_exec_menor = obtener_query_menor_prioridad(q_exec);
            pthread_mutex_unlock(&mutex_exec);
            log_info(master_log,"No hay workers libres → evaluar desalojo");
            if (q_exec_menor != NULL && q_exec_menor->prioridad > q_ready_elem->prioridad) {
                // 🔁 Desalojo: mover q_exec_menor a READY, ejecutar q_ready_elem
                log_info(master_log, "Desalojando query %d (prioridad %d) por query %d (prioridad %d)",
                         q_exec_menor->id, q_exec_menor->prioridad,
                         q_ready_elem->id, q_ready_elem->prioridad);

              
               

                pthread_mutex_lock(&mutex_workers);
                worker* worker_desalojo = find_worker_by_query(q_exec_menor->id);
                worker_desalojo->desalojar = true;
                pthread_mutex_unlock(&mutex_workers);

                desalojar_worker(worker_desalojo->fd); //mandamos el interrupt al worker

                sem_wait(&sem_worker_libre_desalojado);
                 q_ready_elem->estado = STATE_EXEC;
                 mover_query_a_exec(q_ready_elem); // enviamos la de ready a EXEC
                
                  pthread_mutex_lock(&mutex_workers);
                 
                  if (worker_desalojo->libre == true)
                     {
                    // log_status_queues();
                    worker_desalojo->desalojar = false;
                    worker_desalojo->libre = false;
                    worker_desalojo->query_asignada = q_ready_elem->id;
                     enviar_query_a_worker(worker_desalojo, q_ready_elem); 
                     }else{

                    log_info(master_log,"SE INTENTO EJECUTAR enviar_query_a_worker y el WORKER NO ESTABA LIBRE");
                           }
                pthread_mutex_unlock(&mutex_workers);

            query* q_mover = NULL;

            /* === Sacar la query de EXEC === */
            pthread_mutex_lock(&mutex_exec);

            int size = queue_size(q_exec);
            for (int i = 0; i < size; i++) {
                query* q = queue_pop(q_exec);

                if (q->id == q_exec_menor->id) {
                    q_mover = q;   // la retenemos
                } else {
                    queue_push(q_exec, q);
                }
            }

            pthread_mutex_unlock(&mutex_exec);

            if (!q_mover) {
                log_warning(master_log,
                    "Planificador: no se encontró Query ID=%d en EXEC para mover a READY",
                    q_exec_menor->id);
                return;
            }

            /* === Actualizar estado === */
            q_mover->estado = STATE_READY;

            /* === Mover a READY === */
            pthread_mutex_lock(&mutex_ready);
            queue_push(q_ready, q_mover);
            pthread_mutex_unlock(&mutex_ready);

            log_info(master_log,
                "Planificador: Query <%d> movida de EXEC a READY (prioridad=%d, PC=%d)",
                q_mover->id, q_mover->prioridad, q_mover->pc);

                       

            } else {

              
                // 🚫 No tiene más prioridad → vuelve a READY // deprecado al trabajar con una copia no es necesario pushear el elemento a la queue
                    // pthread_mutex_lock(&mutex_ready);
                    // queue_push(q_ready, q_ready_elem);
                    // pthread_mutex_unlock(&mutex_ready);
				
            }
        }
    pthread_mutex_unlock(&mutex_plani_desalojo);
    //  log_status_queues();
    }
}


void asignar_a_worker_libre(worker* worker_libre , query* q_element_exec){

		pthread_mutex_lock(&mutex_workers);

		// Marcar el worker como ocupado
			worker_libre->libre = false;
			worker_libre->query_asignada = q_element_exec->id;
            worker_libre->desalojar = false;
		pthread_mutex_unlock(&mutex_workers);

    log_info(master_log, "Asignando query-id %d al worker FD=%d", 
             q_element_exec->id, worker_libre->fd);

    // 🚀 Enviar la query al worker vía socket

     enviar_query_a_worker(worker_libre, q_element_exec);

}


void asignar_a_worker_desalojo(worker* worker_a_desalojar , query* q_element_exec){

}


void asignar_a_worker_fifo(query* q_element_exec){

	pthread_mutex_lock(&mutex_workers);


    worker* worker_element = list_find(lista_workers, _esta_libre);

    if (worker_element == NULL) {
        // Esto no debería pasar porque usamos semáforo sem_worker_libre
        log_error(master_log, "No se encontró worker libre, algo está mal -  Query <%d>", q_element_exec->id);  
        pthread_mutex_unlock(&mutex_workers);
        return;
		} else {

			// Marcar el worker como ocupado
			worker_element->libre = false;
			worker_element->query_asignada = q_element_exec->id;
            
		}


    
	pthread_mutex_unlock(&mutex_workers);

    log_info(master_log, "Asignando query-id %d al worker FD=%d", 
             q_element_exec->id, worker_element->fd);

    // 🚀 Enviar la query al worker vía socket

     enviar_query_a_worker(worker_element, q_element_exec);

    // No posteamos sem_worker_libre aquí, porque el worker aún está ocupado.
    // Lo haremos cuando el worker nos avise que terminó.

}


void enviar_query_a_worker(worker* worker_element, query* q_element_exec){

    log_info(master_log, "## Se envía la Query <%d> (<%d>) al Worker <%d>", q_element_exec->id , q_element_exec->prioridad, worker_element->worker_id);

	struct MyStructureMessage* msg = crear_mensaje();

		msg->message_code = COD_1;
		msg->modulo_name = MASTER;
		msg->request = INIT_QUERY;
		msg->response = OK;
        free(msg->text);
		msg->text = strdup("Dispatch de Query");
        free(msg->query_name);
		msg->query_name = strdup(q_element_exec->archivo_query); // aca va el path de la query
        msg->query_pc = q_element_exec->pc;
        msg->query_id = q_element_exec->id;
		enviar_struct(msg,worker_element->fd);

        destruir_struct(msg);

		// worker* worker_copy = malloc(sizeof(worker));
		// *worker_copy = *worker_element; // copia por valor toda la estructura
        // log_info(master_log,"worker_element FD=%d ", worker_element->fd );
        // log_info(master_log,"worker_copy FD=%d ", worker_copy->fd );
	
		pthread_t thread_id_server;
		pthread_create(&thread_id_server, NULL, hilo_response_worker, worker_element);
		pthread_detach(thread_id_server);

		

}

// no implementado aún
/*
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

				worker* w = NULL;

				for (int i = 0; i < list_size(lista_workers); i++) {
					worker* elem = list_get(lista_workers, i);
					if (elem->fd == fd_worker) {
						w = elem;
						break;
					}
				}

			if (w != NULL) {
				w->libre = true;
				w->query_asignada = -1;
			}
			

			pthread_mutex_unlock(&mutex_workers);

        // Liberamos un worker para que planificar_fifo pueda seguir
        sem_post(&sem_worker_libre);

		}
		
	
}
 */

void* hilo_aging() {  
    while (1) {
        usleep(TIEMPO_AGING * 1000); // o usleep(TIEMPO_AGING * 1000) si es en ms
        aumentar_prioridades();
    }
    return NULL;
}

void aumentar_prioridades(){
    pthread_mutex_lock(&mutex_plani_desalojo);
	 pthread_mutex_lock(&mutex_ready);

    t_list* lista_ready = q_ready->elements; // referencia, no copia
    if(list_size(lista_ready) > 0){           //hay al menos un elemento en la lista
    for (int i = 0; i < list_size(lista_ready); i++) {
        query* q = list_get(lista_ready, i);
        if (q->prioridad > 0){
            log_info(master_log,"##<QUERY_ID = %d> Cambio de prioridad: <PRIORIDAD_ANTERIOR = %d> - <PRIORIDAD_NUEVA = %d>",q->id,q->prioridad,(q->prioridad - 1));
            q->prioridad -= 1;
             }
    }
     log_info(master_log, "Se aplicó aging a las queries en READY");
     sem_post(&sem_query_ready);
    }
    pthread_mutex_unlock(&mutex_ready);
    pthread_mutex_unlock(&mutex_plani_desalojo);
    
   
    // log_status_queues();
}

void* hilo_response_worker(void* arg){

    

	 worker* w = (worker*)arg;
    log_info(master_log,"ESPERANDO RESPONSE WORKER ... FD = %d", w->fd);
	while (true)
	{
		int cod_op = recibir_operacion(w->fd);

		

		switch (cod_op) {

			case DESCONEXION:

			log_info(master_log,"SE HA PERDIDO LA CONEXION CON EL WORKER");
			// update structs por desconexion del worker
				
			update_by_disconnect_worker(w->query_asignada); // manejamos la situacion con la query asignanda en ese momento.
			
              if(TIEMPO_AGING == 0 && strcmp(ALGORITMO_PLANIFICACION, "PRIORIDADES") == 0){
                    sem_post(&sem_query_ready);
                }
            //  free(w);
            return NULL;
            break;
			case MENSAJE:
				log_info(master_log,"NO SE ACEPTAN MENSAJES, SOLO PAQUETES, REVISE SU ESTRUCTURA");
			break;
			case PAQUETE:

                struct MyStructureMessage* msj_recibido = recibir_struct(w->fd);
				switch (msj_recibido->request)
				{
				case END_QUERY:
					/* Codigo para finalizar QUERY */
                    log_info(master_log,"EJECUTANDO - update_by_end PARA WORKER %d", w->worker_id);
                    update_by_end(w->query_asignada , msj_recibido->query_pc ,w->worker_id ,msj_recibido->text);
                    destruir_struct(msj_recibido);
					//  free(w);
                      if(TIEMPO_AGING == 0 && strcmp(ALGORITMO_PLANIFICACION, "PRIORIDADES") == 0){
                            sem_post(&sem_query_ready);
                        }
					return NULL;


				case DATA_READ:
					/* Codigo para DATA_READ, leer data y reenviarla al query_control correspondiente*/

                    update_by_data_read(w->query_asignada , msj_recibido->text,  msj_recibido->INFOWorkerStorage.tag , msj_recibido->query_name);
                    log_info(master_log,"## Se envía un mensaje de lectura de la Query <%d> en el Worker <%d> al Query Control",w->query_asignada,w->worker_id);

				break;

				case INTERRUPT:
				// recuperamos el PC, el ID de QUERY , la sacamos de la Q de exec y la movemos a Ready
				// hacer post a sem ready, marcar worker como libre.
                    if (w->desalojar == true)
                    {
    
                    update_by_interrupt(w->query_asignada, msj_recibido->query_pc , w->worker_id );
               
                    // sem_post(&sem_worker_libre_desalojado);
                    // sem_post(&sem_worker_libre);
                    destruir_struct(msj_recibido);
                    //  free(w);
                  
                    return NULL;  
                }
                 log_info(master_log,"ME LLEGO UN INTERRUPT FALOPA - OJO ");
				break;

				
				
				default:
				break;

				}

                destruir_struct(msj_recibido);

			break;
		}


	}
	
	

}




query* obtener_query_mayor_prioridad(t_queue* q_ready) {
    if (queue_is_empty(q_ready)) return NULL;

    t_list* lista = q_ready->elements;
    int mejor_idx = 0;
    query* mejor = list_get(lista, 0);

    for (int i = 1; i < list_size(lista); i++) {
        query* q = list_get(lista, i);
        if (q->prioridad < mejor->prioridad) {  // < porque 0 es la mejor prioridad
            mejor = q;
            mejor_idx = i;
        }
    }

    // return list_remove(lista, mejor_idx);  // la quita de ready
    return mejor;
}




query* obtener_query_menor_prioridad(t_queue* q_exec) {
    if (queue_is_empty(q_exec)) return NULL;

    t_list* lista = q_exec->elements;
    query* peor = list_get(lista, 0);
    int peor_idx = 0;

    for (int i = 1; i < list_size(lista); i++) {
        query* q = list_get(lista, i);
        if (q->prioridad > peor->prioridad) {  // > porque mayor número = menos prioridad
            peor = q;
            peor_idx = i;
        }
    }

    return peor;  // solo la obtiene, no la remueve
}



bool _esta_libre(void* elem) {
				return ((worker*)elem)->libre == true;
			}

bool _buscar_por_query_id(void* elem) {
    return ((worker*)elem)->query_asignada == query_id_para_buscar;
}

worker* find_worker_by_query(int query_id) {
    query_id_para_buscar = query_id;   // seteo la variable
    return list_find(lista_workers, _buscar_por_query_id);
}

void update_by_disconnect_worker(int id_query) {
 
 pthread_mutex_lock(&mutex_conexiones);
 pthread_mutex_lock(&mutex_workers);

    worker* w_encontrado = NULL;
    int index = -1;

    // Buscar el worker asociado a la query
    for (int i = 0; i < list_size(lista_workers); i++) {
        worker* w = list_get(lista_workers, i);

        if (w->query_asignada == id_query) {
            w_encontrado = w;
            index = i;
            break;
        }
    }

    if (w_encontrado == NULL) {
        log_error(master_log,
            "No se encontró worker asociado a la query <%d> durante desconexión.",
            id_query);
        pthread_mutex_unlock(&mutex_workers);
         pthread_mutex_unlock(&mutex_conexiones);
        return;
    }

    // Hacer copia para log si hace falta
    worker w_copia = *w_encontrado;

    log_info(master_log,
        "Worker <%d> (fd=%d) se desconectó mientras ejecutaba query <%d>.",
        w_copia.worker_id, w_copia.fd, w_copia.query_asignada);

    // 1. Eliminarlo de lista_workers
    list_remove(lista_workers, index);

    log_info(master_log,
        "Worker <%d> eliminado de lista_workers. Workers activos: %d",
        w_copia.worker_id, list_size(lista_workers));

    pthread_mutex_unlock(&mutex_workers);



     // 2. Eliminarlo del dictionary de conexiones
    char* clave = string_itoa(w_copia.conexion_id);

    if (dictionary_has_key(conexiones, clave)) {
        
        conexion_t* c = dictionary_remove(conexiones, clave);
        
        free(c);     // liberar memoria
        log_info(master_log,
            "Conexion del Worker <%d> eliminada del diccionario 'conexiones'.",
            w_copia.worker_id);
    } else {
        log_error(master_log,
            "Clave <%s> no encontrada en diccionario 'conexiones' para worker <%d>.",
            clave, w_copia.worker_id);
    }

    free(clave);


     // 3. Mover la query desde la cola EXEC a la cola EXIT
    pthread_mutex_lock(&mutex_exec);
    t_list* lista_exec_temp = list_create();

    query* query_desconectada = NULL;

    // Pasar temporalmente las queries de EXEC a lista_exec
    while (!queue_is_empty(q_exec)) {
        query* q = queue_pop(q_exec);
        if (q == NULL) continue;
        if (q->id == id_query) {
            query_desconectada = q;
        } else {
            list_add(lista_exec_temp, q);
        }
    }

    // Restaurar el contenido de EXEC
    for (int i = 0; i < list_size(lista_exec_temp); i++) {
        queue_push(q_exec, list_get(lista_exec_temp, i));
    }

    list_destroy(lista_exec_temp);
    pthread_mutex_unlock(&mutex_exec);

    // Si encontramos la query, la movemos a EXIT (deberia encontrarse siempre la Query)
    if (query_desconectada != NULL) {
        query_desconectada->estado = STATE_EXIT;

        pthread_mutex_lock(&mutex_exit);
        queue_push(q_exit, query_desconectada);
        pthread_mutex_unlock(&mutex_exit);


		struct MyStructureMessage* msg = crear_mensaje();

		msg->message_code = COD_1;
		msg->modulo_name = MASTER;
		msg->request = ERROR_WORKER;
		msg->response = OK;
        free(msg->text);
		msg->text = strdup("Se finalizo la query por Desconexion del WORKER");
		// msg->query_prioridad = q_element_exec->prioridad;
		enviar_struct(msg,query_desconectada->fd);
        destruir_struct(msg);

        // elimino la query del registro de conexiones
        clave = string_itoa(query_desconectada->id);
        
        conexion_t* c = dictionary_remove(conexiones, clave);
        pthread_mutex_unlock(&mutex_conexiones);
        free(c);     // liberar memoria
        



        log_info(master_log, "Query %d movida a cola EXIT por desconexion.", id_query);
        log_info(master_log, "## Se desconecta el Worker <%d> - Se finaliza la Query <%d> - Cantidad total de Workers: <%d>",w_copia.worker_id , id_query , list_size(lista_workers));
    } else {
        log_warning(master_log, "Query %d no encontrada en EXEC al intentar moverla a EXIT.", id_query);
    }
}


void update_by_end(int id_query , int pc_update, int worker_id ,char* motivo){
    pthread_mutex_lock(&mutex_conexiones);
    pthread_mutex_lock(&mutex_exec);
    query* q_found = NULL;
    int size = queue_size(q_exec);

    // Buscar la query en EXEC
    for (int i = 0; i < size; i++) {
        query* q = queue_pop(q_exec);
        if (q->id == id_query) {
            q_found = q;
        } else {
            queue_push(q_exec, q); // la devolvemos si no es la que buscamos
        }
    }
    pthread_mutex_unlock(&mutex_exec);

    if (!q_found) {
        log_warning(master_log, " update_by_end -> No se encontró la query con ID=%d en EXEC.", id_query);
        return;
    }

    // Mover la query a EXIT
    pthread_mutex_lock(&mutex_exit);
    q_found->estado = STATE_EXIT;
    q_found->pc = pc_update;
    queue_push(q_exit, q_found);
    pthread_mutex_unlock(&mutex_exit);

    // Marcar el worker que la ejecutaba como libre
    pthread_mutex_lock(&mutex_workers);
    for (int i = 0; i < list_size(lista_workers); i++) {
        worker* w = list_get(lista_workers, i);
        if (w->worker_id == worker_id) {
            w->libre = true;
            w->query_asignada = -1;
             log_info(master_log,"## Se terminó la Query <%d> en el Worker <%d>",q_found->id,w->worker_id);

             if (w->desalojar == true)
                    {
                        sem_post(&sem_worker_libre_desalojado);
                    }else{
                        w->desalojar = false;
                        sem_post(&sem_worker_libre); // aviso que liberamos worker
                    }
                    
            break;
        }
    }
    
    
    
    pthread_mutex_unlock(&mutex_workers);

    

    // Enviar mensaje al QUERY correspondiente informando finalización
    char * key = string_itoa(id_query);
    conexion_t* conn = dictionary_remove(conexiones, key);
    free(key);
    pthread_mutex_unlock(&mutex_conexiones);

    if (conn) {
        struct MyStructureMessage* msg = crear_mensaje();
        msg->message_code = COD_1;
        msg->modulo_name = MASTER;
        msg->request = END_QUERY;
        msg->response = OK;
        free(msg->text);
        msg->text = strdup(motivo);
        free(msg->query_name);
        msg->query_name = strdup(q_found->archivo_query);
        enviar_struct(msg, conn->fd);
        destruir_struct(msg);
        close(conn->fd);
    }
    // log_status_queues();
}

// void update_by_interrupt (int id_query , int pc_update , int id_worker){
    
//  log_info(master_log,"En update_by_interrupt");
//      pthread_mutex_lock(&mutex_exec);
//     query* q_found = NULL;
//     int size = queue_size(q_exec);

//     // Sacamos la query ejecutándose
//     for (int i = 0; i < size; i++) {
//         query* q = queue_pop(q_exec);
//         if (q->id == id_query) {
//             q_found = q;
//         } else {
//             queue_push(q_exec, q);
//         }
//     }
   
   
//     pthread_mutex_unlock(&mutex_exec);
//      log_status_queues();
//     if (!q_found) {
//         log_warning(master_log, "No se encontró query ID=%d en EXEC para interrupción.", id_query);
//         return;
//     }
    
//     // Actualizamos su PC y estado
//     q_found->pc = pc_update;
//     q_found->estado = STATE_READY;


//     // Liberar el worker correspondiente
//     pthread_mutex_lock(&mutex_workers);
//     for (int i = 0; i < list_size(lista_workers); i++) {
//         worker* w = list_get(lista_workers, i);
//         // if (w->query_asignada == id_query ) {
//         if (w->worker_id == id_worker ) {
//             w->libre = true;
//             w->query_asignada = -1;
//              if (w->desalojar == true)
//                     {
//                         sem_post(&sem_worker_libre_desalojado);
//                     }else{
//                         sem_post(&sem_worker_libre); // aviso que liberamos worker
//                     }

//             log_info(master_log,"## Se desaloja la Query <%d> (<%d>) del Worker <%d> - Motivo: <PRIORIDAD>", q_found->id , q_found->prioridad , w->worker_id);
//             break;
//         }
//     }
//     pthread_mutex_unlock(&mutex_workers);

//     // Mover la query a READY
//     pthread_mutex_lock(&mutex_ready);
//     queue_push(q_ready, q_found);
//     pthread_mutex_unlock(&mutex_ready);

//     log_info(master_log, "Query ID=%d desalojada, movida a READY (PC=%d).", id_query, pc_update);
//     // log_status_queues() ;

// }


void update_by_interrupt (int id_query , int pc_update , int id_worker){
    
    log_info(master_log,"En update_by_interrupt");

    query* q_found = NULL;

    /* === Buscar la query en EXEC SIN modificar la cola === */
    pthread_mutex_lock(&mutex_exec);

    int size = queue_size(q_exec);
    for (int i = 0; i < size; i++) {
        query* q = queue_pop(q_exec);

        if (q->id == id_query) {
            q_found = q;
            q_found->pc = pc_update;   // SOLO actualizamos PC
        }

        queue_push(q_exec, q); // siempre se vuelve a pushear
    }

    pthread_mutex_unlock(&mutex_exec);

    if (!q_found) {
        log_warning(master_log,
            "No se encontró query ID=%d en EXEC para interrupción.", id_query);
        return;
    }

    /* === Liberar el worker correspondiente === */
    pthread_mutex_lock(&mutex_workers);

    for (int i = 0; i < list_size(lista_workers); i++) {
        worker* w = list_get(lista_workers, i);

        if (w->worker_id == id_worker) {
            w->libre = true;
            w->query_asignada = -1;

            if (w->desalojar) {
                sem_post(&sem_worker_libre_desalojado);
                log_info(master_log,"sem_post(&sem_worker_libre_desalojado)");
            } 
                else {
                    // sem_post(&sem_worker_libre);
                    log_info(master_log, "## INTERRUPT ERROR - WORKER(%d) - DESALOJO(%d)",   w->worker_id  , w->desalojar);
                }

            log_info(master_log,
                "## INTERRUPT recibido - Query <%d> PC actualizado a <%d> - Worker <%d> liberado",
                id_query, pc_update, id_worker);

            break;
        }
    }

    pthread_mutex_unlock(&mutex_workers);
}


void update_by_data_read (int id_query , char* data , char*  tag, char* file){

    char * key = string_itoa(id_query);
    pthread_mutex_lock(&mutex_conexiones);
    conexion_t* conn = dictionary_get(conexiones, key);
    pthread_mutex_unlock(&mutex_conexiones);

    if (!conn) {
        log_warning(master_log, "No se encontró conexión para ID_QUERY=%d al intentar enviar data.", id_query);
        free(key);
        return;
    }

    struct MyStructureMessage* msg = crear_mensaje();
    msg->message_code = COD_1;
    msg->modulo_name = MASTER;
    msg->request = DATA_READ;
    msg->response = OK;
    free(msg->INFOWorkerStorage.tag);
    msg->INFOWorkerStorage.tag = strdup(tag);
    free(msg->text);
    msg->text = strdup(data);
    free( msg->query_name);
    msg->query_name = strdup(file);

    enviar_struct(msg, conn->fd);
    destruir_struct(msg);
     free(key);

    log_info(master_log, "Se envió DATA_READ a QUERY ID=%d (FD=%d).", id_query, conn->fd);
}





// void* hilo_monitor_conexiones(void* _) {
//     while (true) {
//         sleep(2); // chequea cada 2 segundos

//         pthread_mutex_lock(&mutex_conexiones);

//         t_list* keys = dictionary_keys(conexiones);

//         for (int i = 0; i < list_size(keys); i++) {
//             char* key = list_get(keys, i);
//             char* key_copia = strdup(key);
//             conexion_t* conn = dictionary_get(conexiones, key_copia);
//             if (conn == NULL || !conn->active){
//                  free(key_copia);
//                  continue;
//             } 

//             // 🔥 Solo procesamos los módulos QUERY
//                 // if (conn->module_name != QUERY)
//                 //     continue;

//                 bool monitorear = false;

//                 if (conn->module_name == QUERY) {
//                     monitorear = true;
//                 }
//                 else if (conn->module_name == WORKER) {
//                     pthread_mutex_lock(&mutex_workers);
//                     worker* w = buscar_worker_por_id(conn->worker_id);
//                     if (w != NULL && w->libre) {

//                         char buffer_w;
//                         int resultado_w = recv(conn->fd, &buffer_w, 1, MSG_PEEK | MSG_DONTWAIT);
                        
//                         if (resultado_w == 0) {

//                                 worker* w_encontrado = NULL;
//                                     int index = -1;

//                                     // Buscar el worker asociado a la query
//                                     for (int i = 0; i < list_size(lista_workers); i++) {
//                                         worker* w = list_get(lista_workers, i);

//                                         if (w->worker_id == conn->worker_id) {
//                                             w_encontrado = w;
//                                             index = i;
//                                             break;
//                                         }
//                                     }

//                                     // Hacer copia para log si hace falta
//                             worker w_copia = *w_encontrado;
//                             list_remove(lista_workers, index);


//                             log_info(master_log, "## Se desconecta el Worker <%d>  - Cantidad total de Workers: <%d>",w_copia.worker_id  , list_size(lista_workers));
                           
//                                     conn->active = false;
//                                     close(conn->fd);

//                                     dictionary_remove_and_destroy(conexiones, key_copia, free);
//                                       }
//                             else if (resultado_w < 0 && errno != EAGAIN && errno != EWOULDBLOCK) {
//                                 log_error(master_log, "Error al monitorear fd=%d: %s",
//                                         conn->fd, strerror(errno));
//                                           free(key_copia);
//                             }
                        
                         
//                     }else{
//                         free(key_copia);
//                     }
//                     pthread_mutex_unlock(&mutex_workers);
//                     continue;
                   
//                 }

//                 if (!monitorear)
//                      free(key_copia);
//                     continue;
//             if (conn->module_name != QUERY) 
//                  free(key_copia);
//                 continue;

//             char buffer;
//             int resultado = recv(conn->fd, &buffer, 1, MSG_PEEK | MSG_DONTWAIT);

//             if (resultado == 0) {
//                 // 🔴 Desconexión detectada
//                 log_warning(master_log,
//                             "Se detectó desconexión del módulo QUERY_CONTROL (fd=%d, id=%d)",
//                             conn->fd, conn->id);

//                 conn->active = false;
//                 close(conn->fd);

//                 // Acción para QUERY desconectado
//                 update_by_disconnect_query(conn->id);

//                 // Eliminar del diccionario
//                 dictionary_remove_and_destroy(conexiones, key_copia, free);
//             }
//             else if (resultado < 0 && errno != EAGAIN && errno != EWOULDBLOCK) {
//                 log_error(master_log, "Error al monitorear fd=%d: %s",
//                           conn->fd, strerror(errno));
//                            free(key_copia);
//             }
//         }

        
//          list_destroy(keys);
//         pthread_mutex_unlock(&mutex_conexiones);
//     }

//     return NULL;
// }



void* hilo_monitor_conexiones(void* _) {
    while (true) {
        sleep(2);

        pthread_mutex_lock(&mutex_conexiones);

        t_list* keys = dictionary_keys(conexiones);

        for (int i = 0; i < list_size(keys); i++) {
            char* key = list_get(keys, i);

            conexion_t* conn = dictionary_get(conexiones, key);
            if (conn == NULL || !conn->active)
                continue;

            bool desconectar = false;

            if (conn->module_name == WORKER) {

                pthread_mutex_lock(&mutex_workers);

                worker* w = buscar_worker_por_id(conn->worker_id);
                if (w != NULL && w->libre) {

                    char buffer;
                    int r = recv(conn->fd, &buffer, 1, MSG_PEEK | MSG_DONTWAIT);

                    if (r == 0) {
                        desconectar = true;

                        // eliminar worker
                        for (int j = 0; j < list_size(lista_workers); j++) {
                            worker* w_aux = list_get(lista_workers, j);
                            if (w_aux->worker_id == conn->worker_id) {
                                worker copia = *w_aux;
                                list_remove(lista_workers, j);

                                log_info(master_log,
                                    "## Se desconecta el Worker <%d> - Total: <%d>",
                                    copia.worker_id, list_size(lista_workers));
                                break;
                            }
                        }
                    }
                    else if (r < 0 && errno != EAGAIN && errno != EWOULDBLOCK) {
                        log_error(master_log, "Error fd=%d: %s",
                                  conn->fd, strerror(errno));
                    }
                }

                pthread_mutex_unlock(&mutex_workers);
            }

            else if (conn->module_name == QUERY) {

                char buffer;
                int r = recv(conn->fd, &buffer, 1, MSG_PEEK | MSG_DONTWAIT);

                if (r == 0) {
                    log_warning(master_log,
                        "Se desconectó QUERY (fd=%d, id=%d)",
                        conn->fd, conn->id);

                    update_by_disconnect_query(conn->id);
                    desconectar = true;
                }
                else if (r < 0 && errno != EAGAIN && errno != EWOULDBLOCK) {
                    log_error(master_log, "Error fd=%d: %s",
                              conn->fd, strerror(errno));
                }
            }

            if (desconectar) {
                conn->active = false;
                close(conn->fd);

                dictionary_remove_and_destroy(
                    conexiones,
                    key,
                    free   // libera conexion_t*
                );
            }
        }

        list_destroy(keys);
        pthread_mutex_unlock(&mutex_conexiones);
    }

    return NULL;
}


void update_by_disconnect_query(int id_query) {
    query* q_found = NULL;
    worker* w_found = NULL;

    // -----------------------------
    // 1. Buscar en READY
    // -----------------------------
    pthread_mutex_lock(&mutex_ready);
    for (int i = 0; i < list_size(q_ready->elements); i++) {
        query* q = list_get(q_ready->elements, i);
        if (q->id == id_query) {
            q_found = q;
            list_remove(q_ready->elements, i);
            sem_wait(&sem_query_ready);
            break;
        }
    }
    pthread_mutex_unlock(&mutex_ready);

    // -----------------------------
    // 2. Buscar en EXEC (si no estaba en READY)
    // -----------------------------

    bool in_exec = false;

    if (q_found == NULL) {
        pthread_mutex_lock(&mutex_exec);

        for (int i = 0; i < list_size(q_exec->elements); i++) {
            query* q = list_get(q_exec->elements, i);
            if (q->id == id_query) {
                q_found = q;
                list_remove(q_exec->elements, i);
                in_exec = true;
                break;
            }
        }

        pthread_mutex_unlock(&mutex_exec);
    }

    // -----------------------------
    // 3. Si tampoco estaba en EXEC, revisar EXIT (no hacemos nada)
    // -----------------------------
    if (q_found == NULL) {
        pthread_mutex_lock(&mutex_exit);

        for (int i = 0; i < list_size(q_exit->elements); i++) {
            query* q = list_get(q_exit->elements, i);
            if (q->id == id_query) {
                log_warning(master_log,
                    "Query <%d> ya estaba en EXIT por desconexión previa", id_query);
                pthread_mutex_unlock(&mutex_exit);
                return;
            }
        }

        pthread_mutex_unlock(&mutex_exit);
    }

    // -----------------------------
    // 4. Si estaba ejecutándose → desalojar worker
    // -----------------------------
    if (q_found != NULL && in_exec == true) {
        pthread_mutex_lock(&mutex_workers);

        for (int i = 0; i < list_size(lista_workers); i++) {
            worker* w = list_get(lista_workers, i);

            if (!w->libre && w->query_asignada == id_query) {
                w_found = w;

                // Enviar interrupción al worker
                

                struct MyStructureMessage* msg = crear_mensaje();

                msg->modulo_name = MASTER;
                msg->request = INTERRUPT_DISCONNECT_QUERY;
                msg->response = OK;
                free(msg->text);
                msg->text = strdup("DESCONEXION DE QUERY");
                enviar_struct(msg,w->fd);
                destruir_struct(msg);

                // marcar como libre
                w->libre = true;
                w->query_asignada = -1;

                // liberar slot en scheduler
                sem_post(&sem_worker_libre);

                log_info(master_log,
                    "## Se desaloja la Query <%d> (<%d>) del Worker <%d> - Motivo: <DESCONEXIÓN QUERY>",
                    q_found->id, q_found->prioridad, w->worker_id);

                break;
            }
        }

        pthread_mutex_unlock(&mutex_workers);
    }

    // -----------------------------
    // 5. Mover la Query a EXIT
    // -----------------------------
    pthread_mutex_lock(&mutex_exit);
    queue_push(q_exit, q_found);
    pthread_mutex_unlock(&mutex_exit);

    log_warning(master_log,
        "Query <%d> movida a EXIT por desconexión del módulo QUERY (motivo: cliente desconectado)",
        id_query);

    //  log_status_queues();
}





void log_status_queues() {
    pthread_mutex_lock(&mutex_ready);
    pthread_mutex_lock(&mutex_exec);
    pthread_mutex_lock(&mutex_exit);

    // --- READY ---
    char buffer_ready[256] = "READY [ ";
    for (int i = 0; i < list_size(q_ready->elements); i++) {
        query* q = list_get(q_ready->elements, i);
        char temp[32];
        sprintf(temp, "( ID:%d - PRIO:%d )", q->id, q->prioridad);
        strcat(buffer_ready, temp);
        if (i < list_size(q_ready->elements) - 1) strcat(buffer_ready, ", ");
    }
    strcat(buffer_ready, "]");

    // --- EXEC ---
    char buffer_exec[256] = "EXEC [ ";
    for (int i = 0; i < list_size(q_exec->elements); i++) {
        query* q = list_get(q_exec->elements, i);
        char temp[32];
        sprintf(temp, "( ID:%d - PRIO:%d )", q->id, q->prioridad);
        strcat(buffer_exec, temp);
        if (i < list_size(q_exec->elements) - 1) strcat(buffer_exec, ", ");
    }
    strcat(buffer_exec, "]");

    // --- EXIT ---
    char buffer_exit[256] = "EXIT [ ";
    for (int i = 0; i < list_size(q_exit->elements); i++) {
        query* q = list_get(q_exit->elements, i);
        char temp[32];
        sprintf(temp, "(ID:%d - PRIO:%d)", q->id, q->prioridad);
        strcat(buffer_exit, temp);
        if (i < list_size(q_exit->elements) - 1) strcat(buffer_exit, ", ");
    }
    strcat(buffer_exit, "]");


    log_info(master_log, "%s  | %s  | %s", buffer_ready, buffer_exec , buffer_exit);
        // log_info(master_log, "%s", buffer_exec);
        // log_info(master_log, "%s", buffer_exit);

    pthread_mutex_unlock(&mutex_exit);
    pthread_mutex_unlock(&mutex_exec);
    pthread_mutex_unlock(&mutex_ready);
}


void desalojar_worker(int fd_worker){


    	struct MyStructureMessage* msg = crear_mensaje();
		msg->message_code = COD_1;
		msg->modulo_name = MASTER;
		msg->request = INTERRUPT;
		msg->response = OK;
        free(msg->text);
		msg->text = strdup("Interrupcion de ejecucion de Query");
		enviar_struct(msg,fd_worker);
        destruir_struct(msg);

        log_info(master_log, " desalojar_worker - SE SOLICITO DESALOJO - fd_worker %d.", fd_worker);
}


void mover_query_a_exec(query* q) {
     pthread_mutex_lock(&mutex_exec);
    pthread_mutex_lock(&mutex_ready);
    t_list* lista = q_ready->elements;

    int idx = list_find_index(lista, q);
    if (idx != -1) {
        query* removida = list_remove(lista, idx);  // la saco de READY
        queue_push(q_exec, removida);               // la pongo en EXEC
    }
     pthread_mutex_unlock(&mutex_exec);
    pthread_mutex_unlock(&mutex_ready);
}

int list_find_index(t_list* list, void* element) {
    for (int i = 0; i < list_size(list); i++) {
        if (list_get(list, i) == element)
            return i;
    }
    return -1;
}


worker* buscar_worker_por_id(int id) {
    if (lista_workers == NULL)
        return NULL;

    for (int i = 0; i < list_size(lista_workers); i++) {
        worker* w = list_get(lista_workers, i);
        if (w != NULL && w->worker_id == id) {
            return w;
        }
    }
    return NULL;
}



void limpiar_todos_recursos() {
    // 1. Liberar strings globales (SI los copiaste con strdup)
            // if (PUERTO_ESCUCHA) {
            //     free(PUERTO_ESCUCHA);
            //     PUERTO_ESCUCHA = NULL;
            // }
            // if (ALGORITMO_PLANIFICACION) {
            //     free(ALGORITMO_PLANIFICACION);
            //     ALGORITMO_PLANIFICACION = NULL;
            // }
            // if (LOG_LEVEL) {
            //     free(LOG_LEVEL);
            //     LOG_LEVEL = NULL;
            // }
        
    // 2. Destruir configuraciones
    if (master_config_global) {
        config_destroy(master_config_global);
        master_config_global = NULL;
    }
    if (network_config_global) {
        config_destroy(network_config_global);
        network_config_global = NULL;
    }
    
    // 3. Liberar estructuras de datos (primero vaciarlas si contienen datos dinámicos)
    if (conexiones) {
        // IMPORTANTE: Si el diccionario tiene valores dinámicos, liberarlos primero
        // Ejemplo si guardas structs con malloc:
        // void* destroy_value(void* value) { free(value); return NULL; }
        // dictionary_iterator(conexiones, destroy_value);
        dictionary_destroy(conexiones);
        dictionary_destroy_and_destroy_elements(conexiones, free);
        conexiones = NULL;
    }
    
    if (lista_workers) {
        // Si lista_workers contiene elementos mallocados:
        // list_destroy_and_destroy_elements(lista_workers, free);
        list_destroy(lista_workers);
        lista_workers = NULL;
    }
    
    // 4. Vaciar y destruir colas
    if (q_ready) {
        while (!queue_is_empty(q_ready)) {
            void* elem = queue_pop(q_ready);
            // Si los elementos son dinámicos: free(elem);
        }
        queue_destroy(q_ready);
        q_ready = NULL;
    }
    
    if (q_exec) {
        while (!queue_is_empty(q_exec)) {
            void* elem = queue_pop(q_exec);
            // free(elem); si es necesario
        }
        queue_destroy(q_exec);
        q_exec = NULL;
    }
    
    if (q_exit) {
        while (!queue_is_empty(q_exit)) {
            void* elem = queue_pop(q_exit);
            // free(elem); si es necesario
        }
        queue_destroy(q_exit);
        q_exit = NULL;
    }
    
    // 5. Destruir semáforos y mutex
    sem_destroy(&sem_query_ready);
    sem_destroy(&sem_worker_libre);
    sem_destroy(&sem_worker_libre_desalojado);
    pthread_mutex_destroy(&mutex_ready);
    pthread_mutex_destroy(&mutex_workers);
    pthread_mutex_destroy(&mutex_exec);
    pthread_mutex_destroy(&mutex_exit);
    pthread_mutex_destroy(&mutex_conexiones);
    pthread_mutex_destroy(&mutex_plani_desalojo);
    
    // 6. Liberar logger si existe
    if (master_log) {
        log_destroy(master_log);
        master_log = NULL;
    }
    
    printf("\n✅ Recursos liberados correctamente\n");
}


void manejar_senal_terminacion(int signal_num) {
    printf("\n🔴 Señal %d recibida. Finalizando limpiamente...\n", signal_num);
    
    // Si usas logging:
    if (master_log) {
        log_info(master_log, "Se recibió señal %d. Liberando recursos...", signal_num);
    }
    
    limpiar_todos_recursos();
    exit(0);
}