#include <utils/hello.h>

//Definiciones de las funciones:---------------------------------------------------------------------------
int conectarM_Q(t_config *configMaster, t_log *logMaster);
int conectarM_W(t_config *configMaster, t_log *logMaster);
t_paqueteQuery *recibirQuerys(int socketConexion, t_log *logMaster);
t_paqueteQuery *devolverQueryDesserializada(t_buffer *buffer);
void pathAWorker(int conexion, uint32_t pathlength, char* path, t_log *logMaster);
t_log* iniciar_logger();

int main(int argc, char* argv[]) {
    saludar("master");

    t_config *configMaster;
    t_paqueteQuery *queryRecibida;
    int conexionM_Q, conexionM_W;
    t_log *logMaster;
    logMaster = iniciar_logger();

    //para MASTER creo dos conexiones (TIPO SERVER) para Query y Worker

    configMaster = config_create ("master.config"); //Puntero al master.config para que las funciones encuentren el puerto al q deben conectarse
    conexionM_Q = conectarM_Q(configMaster, logMaster);
    queryRecibida = recibirQuerys(conexionM_Q, logMaster);

    conexionM_W = conectarM_W(configMaster, logMaster);
    pathAWorker(conexionM_W, queryRecibida->pathlength, queryRecibida->path, logMaster); //Le mando la long del path al worker y el path en si

    free(queryRecibida->path);
    free(queryRecibida->prio);
    free(queryRecibida);

    return 0;
}


int conectarM_Q(t_config *configMaster, t_log *logMaster){ //'Q' Porque es para el query
    int err;
    struct addrinfo hints, *server_info;
    memset(&hints, 0, sizeof(hints));
    hints.ai_family = AF_INET;
    hints.ai_socktype = SOCK_STREAM;
    hints.ai_flags = AI_PASSIVE;

    err = getaddrinfo(NULL, config_get_string_value(configMaster, "PUERTO_ESCUCHA"), &hints, &server_info);
    if (err != 0) printf("Error en getaddrinfo (Master_Query)");

    int sockett = socket(server_info->ai_family, server_info->ai_socktype, server_info->ai_protocol);

    // AGREGAR LOS LOGS SI CONECTARON BIEN

    

    err = setsockopt(sockett, SOL_SOCKET, SO_REUSEPORT, &(int){1}, sizeof(int));
    if (err != 0) printf("Error en setsockopt (Master_Query)");
    err = bind(sockett, server_info->ai_addr, server_info->ai_addrlen);
    if (err != 0) printf("Error en bind (Master_Query)");
    err = listen(sockett, SOMAXCONN);
    if (err != 0) printf("Error en listen (Master_Query)");


    int socketConexion = accept(sockett, NULL, NULL);
    if (socketConexion >= 0) log_info(logMaster, "SE CONECTO UN QUERY");



    freeaddrinfo(server_info);

    return socketConexion;
}

int conectarM_W(t_config *configMaster, t_log *logMaster){ //'W' Porque es para el Worker
    int err;
    struct addrinfo hints, *server_info;
    memset(&hints, 0, sizeof(hints));
    hints.ai_family = AF_INET;
    hints.ai_socktype = SOCK_STREAM;
    hints.ai_flags = AI_PASSIVE;

    err = getaddrinfo(NULL, config_get_string_value(configMaster, "PUERTO_ESCUCHA"), &hints, &server_info);
    if (err != 0) printf("Error en getaddrinfo (Master_Query)");

    int sockett = socket(server_info->ai_family, server_info->ai_socktype, server_info->ai_protocol);

    // AGREGAR LOS LOGS POR SI GETADDR O SOCKET FALLAN

    err = setsockopt(sockett, SOL_SOCKET, SO_REUSEPORT, &(int){1}, sizeof(int));
    if (err != 0) printf("Error en setsockopt (Master_Worker)");
    err = bind(sockett, server_info->ai_addr, server_info->ai_addrlen);
    if (err != 0) printf("Error en bind (Master_Worker)");
    err = listen(sockett, SOMAXCONN);
    if (err != 0) printf("Error en listen (Master_Worker)");


    int socketConexion = accept(sockett, NULL, NULL);
    if (socketConexion >= 0) log_info(logMaster, "SE CONECTO UN WORKER");


    freeaddrinfo(server_info);

    return socketConexion;
}

t_paqueteQuery *recibirQuerys(int socketConexion, t_log *logMaster){
    //Recibimos el buffer de la query
    t_buffer *buffer = malloc(sizeof(t_buffer));
    int err;
    err = recv(socketConexion, &buffer->size, sizeof(uint32_t), MSG_WAITALL);
    if (err >=1) log_info(logMaster,"Me llego un buffer de tamaño %u", buffer->size);
    buffer->stream = malloc(buffer->size);
    recv(socketConexion, buffer->stream, buffer->size, MSG_WAITALL);

    //Ahora tenemos toda la query en el stream de buffer, pero hay que des-serializarla (es ilegible)
    t_paqueteQuery *query; //Donde se va a guardar la info que vino desde el modulo query
    
    query = devolverQueryDesserializada(buffer);

    log_info(logMaster, "Del paquete recibí el path: %s y la prio: %s", query->path,query->prio);

    //Termino de usar la info, libero los punteros
    free(buffer->stream);
    free(buffer);

    return query;
}

t_paqueteQuery *devolverQueryDesserializada(t_buffer *buffer){
    t_paqueteQuery *query = malloc(sizeof(t_paqueteQuery));

    void *stream = buffer->stream;

    memcpy(&query->pathlength,stream,sizeof(uint32_t)); //query->pathlength en realidad es un uint_32, y memcpy necesita un puntero, asi que le agrego &
    stream += sizeof(uint32_t);
    query->path = malloc(query->pathlength);
    memcpy(query->path, stream, query->pathlength);
    stream += query->pathlength;

    memcpy(&query->priolength,stream,sizeof(uint32_t)); //Lo mismo que para ->pathlength
    stream += sizeof(uint32_t);
    query->prio = malloc(query->priolength);
    memcpy(query->prio, stream, query->priolength);

    return query;
}

void pathAWorker(int conexion, uint32_t pathlength, char* path, t_log *logMaster){
    //Serializo de nuevo el pedacito de buffer que recibio master y lo mando
    t_buffer *buffer = malloc(sizeof(t_buffer));

    buffer->size = sizeof(uint32_t) + pathlength;
    buffer->offset = 0;
    buffer->stream = malloc(buffer->size);

    memcpy(buffer->stream + buffer->offset, &pathlength, sizeof(uint32_t)); //El segundo parametro pide una dirección, por eso agrego &
    buffer->offset += sizeof(uint32_t); //Corro el offset la cantidad que escribí antes (sizeof uint32_t)
    memcpy(buffer->stream + buffer->offset, path, pathlength);

    send(conexion, &buffer->size, sizeof(uint32_t), 0);
    send(conexion, buffer->stream, buffer->size, 0);
    log_info(logMaster, "Envié un path de tamaño de bites: %u", buffer->size);

    free(buffer->stream);
    free(buffer);
}

t_log* iniciar_logger(){
    t_log *logger;
    logger = log_create("logMaster.log", "logMaster", true, LOG_LEVEL_INFO);
    return logger;
}



