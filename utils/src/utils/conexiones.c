#include <utils/conexiones.h>

int iniciar_servidor(char* puerto, t_log* un_log, char* msj_servidor){

	int socket_servidor;

	struct addrinfo hints, *servinfo;

	memset(&hints, 0, sizeof(hints));
	hints.ai_family = AF_UNSPEC; 
	hints.ai_socktype = SOCK_STREAM;
	hints.ai_flags = AI_PASSIVE;

	getaddrinfo(NULL, puerto, &hints, &servinfo);

	socket_servidor = socket(servinfo->ai_family,
                        servinfo->ai_socktype,
                        servinfo->ai_protocol);

	// Asociamos el socket a un puerto
      bind(socket_servidor, servinfo->ai_addr, servinfo->ai_addrlen);
	// Escuchamos las conexiones entrantes
      listen(socket_servidor, SOMAXCONN);

	freeaddrinfo(servinfo);
	log_info(un_log, "SERVER: %s", msj_servidor);//pasamos el mensaje por parametro

	return socket_servidor;

}

int esperar_cliente(int socket_servidor, t_log* un_log, char* msj) //Agregar log para pasarlo por parametro 
{
	// Aceptamos un nuevo cliente
	int socket_cliente = accept(socket_servidor, NULL, NULL);
	log_info(un_log, "Se conecto un cliente: %s!", msj);

	return socket_cliente;
}



int crear_conexion(char *ip, char* puerto)
{
	struct addrinfo hints;
	struct addrinfo *server_info;

	memset(&hints, 0, sizeof(hints));
	hints.ai_family = AF_INET;
	hints.ai_socktype = SOCK_STREAM;
	hints.ai_flags = AI_PASSIVE;

	getaddrinfo(ip, puerto, &hints, &server_info);

	// Ahora vamos a crear el socket.
	int socket_cliente = socket(server_info->ai_family,
                         server_info->ai_socktype,
                         server_info->ai_protocol);
	// Ahora que tenemos el socket, vamos a conectarlo
	while (true)
	{
		if(connect( socket_cliente, server_info->ai_addr, server_info->ai_addrlen) == 0){
        freeaddrinfo(server_info);
		return socket_cliente;	

		} 
	}
	
	
}

void enviar_mensaje(char* mensaje, int socket_cliente)
{
	t_paquete* paquete = malloc(sizeof(t_paquete));

	paquete->codigo_operacion = MENSAJE;
	paquete->buffer = malloc(sizeof(t_buffer));
	paquete->buffer->size = strlen(mensaje) + 1;
	paquete->buffer->stream = malloc(paquete->buffer->size);
	memcpy(paquete->buffer->stream, mensaje, paquete->buffer->size);

	int bytes = paquete->buffer->size + 2*sizeof(int);

	void* a_enviar = serializar_paquete(paquete, bytes);

	//send(socket_cliente, a_enviar, bytes, 0);

	if (send(socket_cliente, a_enviar, bytes, 0) == -1) {
    perror("Error al enviar mensaje");
	}
	free(a_enviar);
	eliminar_paquete(paquete);
}

void* recibir_mensaje(int socket_cliente, t_log* logger)
{
	int size;
    char* buffer = recibir_buffer(&size, socket_cliente);
    // NO cerrar el socket aquí
    log_info(logger, "Me llego el mensaje: %s", buffer);
    return buffer;

}

t_paquete* crear_paquete(void)
{
	t_paquete* paquete = malloc(sizeof(t_paquete));
	paquete->codigo_operacion = PAQUETE;
	crear_buffer(paquete);
	return paquete;
}



void agregar_a_paquete(t_paquete* paquete, void* valor, int tamanio)
{
	paquete->buffer->stream = realloc(paquete->buffer->stream, paquete->buffer->size + tamanio + sizeof(int));

	memcpy(paquete->buffer->stream + paquete->buffer->size, &tamanio, sizeof(int));
	memcpy(paquete->buffer->stream + paquete->buffer->size + sizeof(int), valor, tamanio);
	paquete->buffer->size += tamanio + sizeof(int);
}



void enviar_paquete(t_paquete* paquete, int socket_cliente)
{
	int bytes = paquete->buffer->size + 2*sizeof(int);
	void* a_enviar = serializar_paquete(paquete, bytes);

	send(socket_cliente, a_enviar, bytes, 0);

	free(a_enviar);
}

void* serializar_paquete(t_paquete* paquete, int bytes)
{
	void * magic = malloc(bytes);
	int desplazamiento = 0;

	memcpy(magic + desplazamiento, &(paquete->codigo_operacion), sizeof(int));
	desplazamiento+= sizeof(int);
	memcpy(magic + desplazamiento, &(paquete->buffer->size), sizeof(int));
	desplazamiento+= sizeof(int);
	memcpy(magic + desplazamiento, paquete->buffer->stream, paquete->buffer->size);
	desplazamiento+= paquete->buffer->size;

	return magic;
}

void eliminar_paquete(t_paquete* paquete)
{
	free(paquete->buffer->stream);
	free(paquete->buffer);
	free(paquete);
}

void crear_buffer(t_paquete* paquete)
{
	paquete->buffer = malloc(sizeof(t_buffer));
	paquete->buffer->size = 0;
	paquete->buffer->stream = NULL;
}

void liberar_conexion(int socket_cliente)
{
	close(socket_cliente);
}

void* recibir_buffer(int* size, int socket_cliente)
{
	void * buffer;
	t_log* buffer_log = log_create("buffer.log", "BUFFER_LOG_CONEXIONES", 1, LOG_LEVEL_ERROR);

   // Recibe el tamaño primero
    if (recv(socket_cliente, size, sizeof(int), MSG_WAITALL) <= 0) {
        log_error(buffer_log, "Error al recibir tamaño del paquete.");
        return NULL; // Error, no se recibió el tamaño
    }

    // Valida el tamaño recibido
    if (*size <= 0) {
        log_error(buffer_log, "Tamaño de paquete inválido.");
        return NULL;
    }

    // Asigna memoria para el buffer completo
    buffer = malloc(*size);
    if (recv(socket_cliente, buffer, *size, MSG_WAITALL) <= 0) {
        log_error(buffer_log, "Error al recibir datos del paquete.");
        free(buffer);
        return NULL;
    }

	return buffer;
}




t_list* recibir_paquete(int socket_cliente)
{
	t_log* recibir_paquete_log = log_create("recibir_paquetes.log", "BUFFER_LOG_PAQUETES", 1, LOG_LEVEL_ERROR);
	int size;
	int desplazamiento = 0;
	void * buffer;
	t_list* valores = list_create();
	int tamanio;

	buffer = recibir_buffer(&size, socket_cliente);

	if (buffer == NULL) {
        // Error en recibir el buffer, retornar una lista vacía o manejar el error
        return valores;
    }


    // Verifica que el tamaño sea mayor que cero
    if (size <= 0) {
        free(buffer);
        return valores; // O maneja el error según corresponda
    }

	  while (desplazamiento < size) {
        // Verifica que podemos leer `tamanio` desde el buffer
        if (desplazamiento + sizeof(int) > size) {
            log_error(recibir_paquete_log, "Error: tamaño de desplazamiento fuera de límites");
            break;
        }

        memcpy(&tamanio, buffer + desplazamiento, sizeof(int));
        desplazamiento += sizeof(int);

        // Verifica que `tamanio` es válido antes de hacer `malloc`
        if (tamanio <= 0 || desplazamiento + tamanio > size) {
            log_error(recibir_paquete_log, "Error: tamaño de dato inválido o fuera de límites");
            break;
        }

        char* valor = malloc(tamanio);
        memcpy(valor, buffer + desplazamiento, tamanio);
        desplazamiento += tamanio;

        list_add(valores, valor);
    }
	free(buffer);
	return valores;
}

struct MyStructureMessage* recibir_struct(int socket_cliente) {
    
    t_list* valores = recibir_paquete(socket_cliente);

    struct MyStructureMessage* my_struct = malloc(sizeof(struct MyStructureMessage));

   

    int* message_len = list_remove(valores, 0);
    my_struct->message_code = *message_len;


    message_len = list_remove(valores, 0);
    my_struct->modulo_name = *message_len;

    message_len = list_remove(valores, 0);
    my_struct->request = *message_len;

    message_len = list_remove(valores, 0);
    my_struct->response = *message_len;

    
    //Extrae `text` de la lista
    int* text_len = list_remove(valores, 0);
    my_struct->parametrosQ.text = malloc(*text_len);
    memcpy(my_struct->parametrosQ.text, list_remove(valores, 0), *text_len);
            
     // Libera los elementos restantes de la lista
    list_destroy_and_destroy_elements(valores, free);

    return my_struct;
};




void enviar_struct(struct MyStructureMessage* my_struct, int socket_cliente) {
    t_paquete* paquete = crear_paquete();

    agregar_a_paquete(paquete, &(my_struct->message_code), sizeof(int));

    agregar_a_paquete(paquete, &(my_struct->modulo_name), sizeof(int));

    agregar_a_paquete(paquete, &(my_struct->request), sizeof(int));

    agregar_a_paquete(paquete, &(my_struct->response), sizeof(int));

    agregar_a_paquete(paquete,&(my_struct->parametrosQ.text),sizeof(int));

    agregar_a_paquete(paquete,&(my_struct->parametrosQ.prioridad),sizeof(int));

	// Agrega `text` al paquete
    int text_len = strlen(my_struct->parametrosQ.text) + 1;
    agregar_a_paquete(paquete, &text_len, sizeof(int));         // Enviar longitud de `text`
    agregar_a_paquete(paquete, my_struct->parametrosQ.text, text_len);      // Enviar `text`
    
    // Envía el paquete completo
    enviar_paquete(paquete, socket_cliente);

    // Libera la memoria del paquete
    eliminar_paquete(paquete);
}

int identificar_modulo(int argc, char *argv[] , char** param_name, int param_id) {
    if (argc <= param_id) {
        fprintf(stderr, "Uso: %s [identificador]\n", argv[param_id]);
        return EXIT_FAILURE;
    }

    // Liberar memoria si ya estaba asignado
    if (*param_name != NULL) {
        free(*param_name);
    }

    // Asignar nuevo ID (duplicando el string para seguridad)
    *param_name = strdup(argv[param_id]);
    if (*param_name == NULL) {
        perror("Error al asignar memoria para param_name");
        return EXIT_FAILURE;
    }

    printf("Modulo[%s] iniciada correctamente.\n", *param_name);
    return EXIT_SUCCESS;
}

int recibir_operacion(int socket_cliente)
{
	int cod_op;
	if(recv(socket_cliente, &cod_op, sizeof(int), MSG_WAITALL) > 0)
		return cod_op;
	else
	{
		close(socket_cliente);
		return -1;
	}
}