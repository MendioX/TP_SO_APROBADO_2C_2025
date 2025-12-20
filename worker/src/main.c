#include "worker.h"

memoriaInterna* MEMORIA;


char * modulo_config = NULL;

int id_worker ;


int fd_master ;
int fd_storage ;

t_log* worker_log = NULL;

int main(int argc, char* argv[]) {


            
    identificar_modulo(argc, argv, &modulo_config,1);

    char * aux_id_worker = NULL;
    identificar_modulo(argc, argv, &aux_id_worker,2);

    id_worker = atoi(aux_id_worker);
    

    char nombre_log[64];
    char nombre_modulo[64];

    sprintf(nombre_log, "worker_%s.log", aux_id_worker);
    sprintf(nombre_modulo, "WORKER_%s ", aux_id_worker);

    inicializar_log( &worker_log , nombre_log, nombre_modulo);
    free(aux_id_worker);

    iniciar_config();
    MEMORIA = malloc(sizeof(memoriaInterna)); //Se libera cuando termina QueryControl
    
    fd_storage = crear_conexion(IP_STORAGE,PUERTO_STORAGE);

    fd_master = crear_conexion(IP_MASTER , PUERTO_MASTER);
    

    struct MyStructureMessage* msg = crear_mensaje();

    msg->message_code = COD_1;
    msg->modulo_name = WORKER;
    msg->request = HANDSHAKE;
    msg->response = OK;
    free(msg->text);
    msg->text = string_duplicate("SOY UN WORKER");
    msg->worker_id = id_worker;

    // request
    enviar_struct(msg,fd_master);

    //Cuando hacen handshake con storage debe recibir un tamaño de página que va a utilizar la memoria interna.
    enviar_struct(msg,fd_storage);

    //MEMORIA->tamanioPagina = 16;
    int cod_op = recibir_operacion(fd_storage);
    if (cod_op == PAQUETE){
        struct MyStructureMessage* recibido =  recibir_struct(fd_storage);
        MEMORIA->tamanioPagina = recibido->INFOWorkerStorage.tamanio;

        log_info(worker_log, "TAMANIO PAG RECIBIDO EN HANDSHAKE = %d", recibido->INFOWorkerStorage.tamanio );
        destruir_struct(recibido);
    }

    pthread_t t_worker;
    
    inicializarMemoriaInterna();
    destruir_struct(msg);

    pthread_create(&t_worker, NULL, worker_main, NULL);

    pthread_detach(t_worker);	
    pthread_exit(NULL);
                
    return 0;
}
