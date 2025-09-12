#include <utils/hello.h>

//Definiciones de las funciones:---------------------------------------------------------------------------
int conectarW_M(t_config *configWorker, t_log *logWorker);
int conectarW_S(t_config *configWorker);
void recibirPath(int conexionW_M, t_log *logWorker);
t_log* iniciar_logger();

int main(int argc, char *argv[])
{
    saludar("worker");

    int conexionW_M, conexionW_S;
    t_config *configWorker;
    configWorker = config_create("worker.config");
    
    t_log *logWorker;
    logWorker = iniciar_logger();

    // Creo 2 conexiones (TIPO CLIENTE) y las conecto con storage y master. Guardo el socket de conex en las variables (Para despues poder intercambiar info)
    //conexionW_S = conectarW_S(configWorker); //Conecta Worker_Storage
    conexionW_M = conectarW_M(configWorker, logWorker); //Conecta Worker_Master
    
    recibirPath(conexionW_M, logWorker); //El path que manda el master

    return 0;
}

int conectarW_M(t_config *configWorker, t_log *logWorker){ // M de master (tipo CLIENTE)
    int err, sockett;
    struct addrinfo hints, *serverInfo;

    memset(&hints, 0, sizeof(hints));
    hints.ai_family = AF_INET;
    hints.ai_socktype = SOCK_STREAM;

    
    err = getaddrinfo(config_get_string_value(configWorker, "IP_MASTER"), config_get_string_value(configWorker, "PUERTO_MASTER"), &hints, &serverInfo);
    if (err != 0) printf("Error en getaddrinfo (Worker_Master)");

    sockett = socket(serverInfo->ai_family, serverInfo->ai_socktype, serverInfo->ai_protocol);

    err = connect(sockett, serverInfo->ai_addr, serverInfo->ai_addrlen);

    if (err != 0) printf ("Error en connect worker -> master :(");
    if (err == 0) log_info(logWorker, "CONEXION A MASTER EXITOSA");

    freeaddrinfo(serverInfo);
    
    return sockett;
}

int conectarW_S(t_config *configWorker){ // S de storage (tipo CLIENTE)
    int err, sockett;
    struct addrinfo hints, *serverInfo;

    memset(&hints, 0, sizeof(hints));
    hints.ai_family = AF_INET;
    hints.ai_socktype = SOCK_STREAM;

    
    err = getaddrinfo(config_get_string_value(configWorker,"IP_STORAGE"), config_get_string_value(configWorker,"PUERTO_STORAGE"), &hints, &serverInfo);
    if (err != 0) printf("Error en getaddrinfo (Worker_Storage)");

    sockett = socket(serverInfo->ai_family, serverInfo->ai_socktype, serverInfo->ai_protocol);

    err = connect(sockett, serverInfo->ai_addr, serverInfo->ai_addrlen);
    if (err != 0) printf ("Error en connect query -> Storage :(");
    

    // AGREGAR LOS LOGS POR SI GETADDR O SOCKET FALLAN.

    freeaddrinfo(serverInfo);

    return sockett;
}

void recibirPath(int conexionW_M, t_log *logWorker){
    //Recibo el path serializado
    t_buffer *buffer = malloc(sizeof(t_buffer));

    recv(conexionW_M, &buffer->size, sizeof(uint32_t), 0);
    buffer->stream = malloc(buffer->size);
    recv(conexionW_M, buffer->stream, buffer->size, 0);

    log_info(logWorker, "Me llego un path tamaño: %u", buffer->size);

    //Lo des_serializo aca (total es poco)
    uint32_t pathlength;
    char *path;
    void *stream = buffer->stream;

    memcpy(&pathlength,stream,sizeof(uint32_t));
    stream += sizeof(uint32_t);
    path = malloc(pathlength);
    memcpy(path, stream, pathlength);

    //Ya tenemos el path
    //LOGUEAR EL PATH OBTENIDO
    log_info(logWorker, "Me llego el path: %s", path);


    free(buffer->stream);
    free(buffer);
    free(path);
}

t_log* iniciar_logger(){
    t_log *logger;
    logger = log_create("logWorker.log", "logWorker", true, LOG_LEVEL_INFO);
    return logger;
}




