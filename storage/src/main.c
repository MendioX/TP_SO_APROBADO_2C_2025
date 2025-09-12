#include <utils/hello.h>

//Definiciones de las funciones:---------------------------------------------------------------------------
int conectarS_W(t_config *configStorage);
t_log* iniciar_logger();


int main(int argc, char* argv[]) {
    saludar("storage");

    int conexionS_W;
    t_config *configStorage;
    t_log *logStorage;
    logStorage = iniciar_logger();

    configStorage = config_create("storage.config");
    //Creo una conexión con WORKER
    conexionS_W = conectarS_W(configStorage);

    return 0;
}

int conectarS_W(t_config *configStorage){ //Es un socket tipo SERVER
    int err;
    struct addrinfo hints, *server_info;
    memset(&hints, 0, sizeof(hints));
    hints.ai_family = AF_INET;
    hints.ai_socktype = SOCK_STREAM;
    hints.ai_flags = AI_PASSIVE;

    err = getaddrinfo(NULL, config_get_string_value(configStorage, "PUERTO_ESCUCHA"), &hints, &server_info);
    if (err != 0) printf("Error en getaddrinfo (Storage)");

    int sockett = socket(server_info->ai_family, server_info->ai_socktype, server_info->ai_protocol);

    // AGREGAR LOS LOGS POR SI GETADDR O SOCKET FALLAN---------------------------------------------------!!!



    //Conecto con el Worker

    err = setsockopt(sockett, SOL_SOCKET, SO_REUSEPORT, &(int){1}, sizeof(int));
    if (err != 0) printf("Error en setsockopt (Storage)");
    err = bind(sockett, server_info->ai_addr, server_info->ai_addrlen);
    if (err != 0) printf("Error en bind (Storage)");
    err = listen(sockett, SOMAXCONN);
    if (err != 0) printf("Error en listen (Storage)");

    int socketConexion = accept(sockett, NULL, NULL);

    freeaddrinfo(server_info); //Libero memoria

    return socketConexion;
}

t_log* iniciar_logger(){
    t_log *logger;
    logger = log_create("logStorage.log", "logStorage", true, LOG_LEVEL_INFO);
    return logger;
}




