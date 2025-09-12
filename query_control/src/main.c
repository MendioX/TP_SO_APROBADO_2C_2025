#include <utils/hello.h>

//Definiciones de las funciones:----------------------------------------------------------------------------
int conectarQ_M(t_config *configQuery, t_log *logQuery);
t_paqueteQuery* iniciarPaquete(char *path, char* prio);
t_buffer* serializarPaquete(t_paqueteQuery *paqueteQuery);
void enviarQuery(int socketConexion, t_buffer* buffer, t_log *logQuery);
t_log* iniciar_logger();

//Como voy a tener que pasar un paquete con Path y Prio, armo un struct que voy a tener que serializar
//Los agregué al hello.h


int main(int argc, char *argv[])
{
    saludar("query_control");

    int conexionQ_M;
    t_config *configQuery;

    // SE INICIA EL MODUlO: El query tiene 4 argumentos (en orden): [0]path base, [1]archivo config, [2]path del query, [3]prio
    t_log *logQuery;
    logQuery = iniciar_logger();

    configQuery = config_create("query.config"); //Para ejecutarlo debemos agregar el argumento query.config, o cambiar "query.config" por "query.config"
    // Conecto Query con Master y guardo el socket conexion en la variable (p/ dsp intercambiar info)
    conexionQ_M = conectarQ_M(configQuery, logQuery);


    //Con esto supongo que ya esta inicializado el query, hay q crear y serializar los paquetes que vamos a mandarle a master.
    t_paqueteQuery *paqueteQuery = iniciarPaquete("../query_control/query.config","HOLAWA (cambiar esto por argv[2]");
    t_buffer *buffer = serializarPaquete(paqueteQuery);

    //Envío el paquete
    enviarQuery(conexionQ_M, buffer, logQuery);

    //liberar todos los punteros, que serían: config, paqueteQuery, buffer, log.
    log_destroy(logQuery);
    config_destroy(configQuery);
    free(paqueteQuery);
    free(buffer->stream);
    free(buffer);
    return 0;
}


//Funcion para hacer un socket tipo cliente:
int conectarQ_M(t_config *configQuery, t_log *logQuery){
    int err, sockett;
    struct addrinfo hints, *serverInfo;

    memset(&hints, 0, sizeof(hints));
    hints.ai_family = AF_INET;
    hints.ai_socktype = SOCK_STREAM;

    err = getaddrinfo(config_get_string_value(configQuery, "IP_MASTER"), config_get_string_value(configQuery, "PUERTO_MASTER"), &hints, &serverInfo); //obtengo la info del modulo al que voy a conectar (MASTER)
    
    sockett = socket(serverInfo->ai_family, serverInfo->ai_socktype, serverInfo->ai_protocol);

    if (err != 0) printf("Error en getaddrinfo (QUERY)");

    //AGREGAR LOS LOGS SI SE CONECTA BIEN.

    err = connect(sockett, serverInfo->ai_addr, serverInfo->ai_addrlen);

    if (err != 0) printf ("Error en connect query -> master :(");
    if (err == 0) log_info(logQuery, "CONEXION A MASTER EXITOSA");


    freeaddrinfo(serverInfo);

    return sockett;
}

t_paqueteQuery* iniciarPaquete(char *path, char* prio){
    t_paqueteQuery *paqueteNuevo = malloc(sizeof(t_paqueteQuery));
    paqueteNuevo->path = path;
    paqueteNuevo->prio = prio;
    paqueteNuevo->pathlength = strlen(path) + 1;
    paqueteNuevo->priolength = strlen(prio) + 1;
    return paqueteNuevo;
}

t_buffer* serializarPaquete(t_paqueteQuery *paqueteQuery){
    t_buffer *buffer = malloc(sizeof(t_buffer));

    buffer->size = 2*sizeof(uint32_t) + paqueteQuery->pathlength + paqueteQuery->priolength;
    buffer->offset = 0;
    buffer->stream = malloc(buffer->size);

    memcpy(buffer->stream + buffer->offset, &paqueteQuery->pathlength, sizeof(uint32_t)); //El segundo parametro pide una dirección, por eso agrego &
    buffer->offset += sizeof(uint32_t); //Corro el offset la cantidad que escribí antes (sizeof uint32_t)
    memcpy(buffer->stream + buffer->offset, paqueteQuery->path, paqueteQuery->pathlength);
    buffer->offset += paqueteQuery->pathlength;
    memcpy(buffer->stream + buffer->offset, &paqueteQuery->priolength, sizeof(uint32_t));
    buffer->offset += sizeof(uint32_t);
    memcpy(buffer->stream + buffer->offset, paqueteQuery->prio, paqueteQuery->priolength);

    return buffer;
}

void enviarQuery(int socketConexion, t_buffer* buffer, t_log *logQuery){
    send(socketConexion, &buffer->size, sizeof(uint32_t), 0);
    send(socketConexion, buffer->stream, buffer->size, 0);
    
    if (send != -1) log_info(logQuery, "Envié un paquete :o anda a saber como llego");

    log_info(logQuery,"envié un stream de tamaño %u", buffer->size);
}

t_log* iniciar_logger(){
    t_log *logger;
    logger = log_create("logQuery.log", "logQuery", true, LOG_LEVEL_INFO);
    return logger;
}






