#include "worker.h"




char * modulo_config = NULL;

int id_worker = NULL;


int fd_master = NULL;
int fd_storage = NULL;

t_log* worker_log = NULL;

int main(int argc, char* argv[]) {
            //

            
            identificar_modulo(argc, argv, &modulo_config,1);

            char * aux_id_worker;
            identificar_modulo(argc, argv, &aux_id_worker,2); //Calculo que esta es para chequear si funciona todo ok

            id_worker = atoi(aux_id_worker);

            char nombre_log[64];
            char nombre_modulo[64];

            sprintf(nombre_log, "worker_%s.log", aux_id_worker);
            sprintf(nombre_modulo, "WORKER_%s ", aux_id_worker);

            inicializar_log( &worker_log , nombre_log, nombre_modulo);


            iniciar_config();

            fd_master = crear_conexion(IP_MASTER , PUERTO_MASTER);
            fd_storage = crear_conexion(IP_STORAGE,PUERTO_STORAGE);

            //Agrego en el msg que se conectó un worker
            struct MyStructureMessage msg;

            msg.message_code = COD_1;
            msg.modulo_name = WORKER;
            msg.request = HANDSHAKE;
            msg.response = OK;
            msg.text = "SOY UN WORKER";
    
            // request
            //Mando el mensaje a master y storage

            enviar_struct(&msg,fd_master);
            enviar_struct(&msg,fd_storage);
    

            
            pthread_t t_worker;
                /*Creo el hilo para el worker que va a ejecutarse. Le debo pasar el nombre del query
                El tema es que necesitamos el nombre que manda master, asi que debemos recibirlo primero. */

                // char *nombreQuery = recibirNombreQuery();

                /*Una vez tenemos el nombre, hay que mandarselo al hilo del worker que va a completar
                la petición. La funcion pthread_create usa como ultimo parametro el argumento
                que le vamos a pasar a la funcion que va a ejecutar. El tema es que lo pasa como un
                void*, por lo que tenemos que escribirlo como tal al enviarlo*/

                pthread_create(&t_worker, NULL, worker_main, NULL); //cambiar el ultimo NULL por (void*) nombreQuery

                pthread_detach(t_worker);	
                pthread_exit(NULL);
                
    return 0;
}
