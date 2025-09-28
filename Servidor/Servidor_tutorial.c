#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <arpa/inet.h>
#include <sys/socket.h>
#include <pthread.h>


#define PORT 7200           // Puerto donde escucha el servidor       
#define BUFFER_SIZE 1024    // Tamaño del buffer de datos
#define MAX_CLIENT_QUEUE 10 // Máximo de conexiones en cola
#define NUM_THREADS 10      // Numero de Hilos maximo que se podra crear


/*Funciones */

int open_socket(); 
void bind_to_port(int, int); 
void thread_creation(); 
void* worker(void* arg);

// Socket global para que lo usen todos los hilos
int listener;

int main()
{
	// 1. Crear Socket
	
	listener = open_socket(); // Socket que escuchara a los clientes

	if (listener == -1)
	{
		printf("Error en listener \n"); 
		exit(EXIT_FAILURE);
	}

	// 2. Enlazar al puerto

	bind_to_port(listener, PORT); 

	// Crear cola de maximo numero de clientes
	if (listen(listener, MAX_CLIENT_QUEUE) == -1)
	{
		printf("Numero de clientes en cola ha llegado a su maximo \n"); 
		close(listener); 
		exit(EXIT_FAILURE); 
	}

	printf("Socket asociado al puerto %d \n", PORT);


	// Crear hilos del pool
	thread_creation();



	close(listener);
	return 0;
}



	
int open_socket()
{
	int s = socket(AF_INET, SOCK_STREAM, 0); // AF_INET: IPv4, SOCK_STREAM: TCP, 0: protocolo por defecto
	
	if (s == -1)
	{
		printf("Error al abrir socket \n"); 
		return s;
	}
}


void bind_to_port(int socket, int port)
{
	struct sockaddr_in server_addr;     // Dirección del servidor

	server_addr.sin_family = AF_INET;           // Familia IPv4
	server_addr.sin_port = htons(port);         // Puerto (convertido a network byte order)
	server_addr.sin_addr.s_addr = INADDR_ANY;   // Aceptar cualquier IP

	// Reutilizar socket en caso de que haya finalizado

	int reuse = 1; 
	if (setsockopt(socket, SOL_SOCKET, SO_REUSEADDR, (char*)&reuse, sizeof(int)) == -1)
	{
		perror("No es posible reusar el sockets \n"); 
	}
	
	// Bind
	if (bind(socket, (struct sockaddr*)&server_addr, sizeof(server_addr)) < 0)  // Socket,  Direccion de memoria de estructura, tamano de estructura
	{
		perror("Error en bind");
		close(socket); // Ver si quitar esta linea o dejarla
		exit(EXIT_FAILURE);
	}
}

void thread_creation()
{
	// Creacion de un par de hilos
	pthread_t threads[NUM_THREADS]; // Array de identificadores de hilos
	int thread_args[NUM_THREADS];	// Array de argumentos para cada hilo (numero int como ID)
	int rc;							// Variable para código de retorno de pthread_create

	// Creacion de hilos

	for (int j = 0; j < NUM_THREADS; j++)
	{
		thread_args[j] = j; // Asigna ID único al hilo

		/*

		Crea el hilo :
			 - &threads[j]: dirección donde guardar el ID del hilo
			 - NULL: atributos por defecto del hilo
			 - worker: función que ejecutará el hilo
			 - &thread_args[j]: argumento que recibe el hilo (su número de ID)
		*/

		rc = pthread_create(&threads[j], NULL, worker, (void*)&thread_args[j]);

		// Si pthread_create retorna != 0, hubo error
		if (rc)
		{
			printf("Error creando hilo %d, código: %d\n", j, rc);
			exit(-1);
		}
	}

	// Los hilos nunca terminan, así que el programa principal se queda bloqueado
	for (int j = 0; j < NUM_THREADS; j++) 
	{
		pthread_join(threads[j], NULL);
	}

		printf("Todos los hilos han terminado\n");
}


// Fucion que ejecuta cada Hilo
void* worker(void* arg) 
{       
	
	// Función que ejecutará cada hilo
	int thread_id = *(int*)arg; // Convierte el argumento void* a int*
	printf("Hilo %d ejecutándose\n", thread_id);

	// Bucle principal del servidor
	while (1)
	{
		// Estructura para guardar informacion del cliente
		struct sockaddr_in client_addr;     // Dirección del cliente
		unsigned int address_size = sizeof(client_addr); // Tamano de direccion del cliente

		// 3. Accept
		int connect = accept(listener, (struct sockaddr*)&client_addr, &address_size);

		if (connect == -1)
		{
			perror("Error aceptando conexión");

		}

		printf("Cliente conectado \n");


		// 4. Comienza interaccion del cliente con el servidor. 
		char buffer[BUFFER_SIZE];
		int bytes = recv(connect, buffer, BUFFER_SIZE, 0); // recibe datos enviados por el cliente y los guarda en buffer
		if (bytes > 0) {
			buffer[bytes] = '\0';
			printf("Cliente dice: %s\n", buffer); // Se imprime en el servidor lo que el cliente mando
			send(connect, "Mensaje recibido\n", 17, 0);
		}

		close(connect); // Cerrar conexión cuando termines
		printf("Hilo %d terminó con cliente\n", thread_id);
	}

	pthread_exit(NULL);         // Termina el hilo exitosamente
}