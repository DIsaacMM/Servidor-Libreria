#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <arpa/inet.h>
#include <sys/socket.h>
#include <pthread.h>
#include <dirent.h>
#include <semaphore.h>
#include <time.h>

#define PORT 7200
#define BUFFER_SIZE 1024
#define MAX_CLIENT_QUEUE 10
#define NUM_THREADS 10

// Socket global
int listener;

// Semáforo binario para el log
sem_t log_sem;

// Estructura de un libro
typedef struct {
    char year[10];
    char author[100];
    char title[200];
} Book;

// Prototipos
int open_socket();
void bind_to_port(int, int);
void thread_creation();
void* worker(void* arg);
void write_log(const char* operation, const char* message);
void handle_request(int client_sock, char* request);
void list_titles(const char* category, char* result);
void list_authors(const char* category, char* result);
void search_author(const char* category, const char* author, char* result);



int main() 
{
    // 1. Crear Socket
    listener = open_socket(); // Socket que escuchara a los clientes
    if (listener == -1) 
    {
        perror("Error en listener");
        exit(EXIT_FAILURE);
    }

    // 2. Enlazar al puerto
    bind_to_port(listener, PORT);

    // Crear cola de maximo numero de clientes
    if (listen(listener, MAX_CLIENT_QUEUE) == -1) 
    {
        perror("Error en listen");
        close(listener);
        exit(EXIT_FAILURE);
    }

    printf("Servidor escuchando en puerto %d...\n", PORT);

    // Inicializar semáforo
    sem_init(&log_sem, 0, 1);

    // Crear hilos
    thread_creation();

    close(listener);
    sem_destroy(&log_sem);
    return 0;
}

// Crear socket
int open_socket() 
{
    int s = socket(AF_INET, SOCK_STREAM, 0);
    if (s == -1) 
    {
        perror("Error al abrir socket");
    }
    return s;
}

void bind_to_port(int socket, int port)
{
    struct sockaddr_in server_addr;     // Dirección del servidor

    server_addr.sin_family = AF_INET;           // Familia IPv4
    server_addr.sin_port = htons(port);         // Puerto (convertido a network byte order)
    server_addr.sin_addr.s_addr = INADDR_ANY;   // Aceptar cualquier IP

    // Reutilizar socket en caso de que haya finalizado
    int reuse = 1;
    if (setsockopt(socket,SOL_SOCKET,SO_REUSEADDR,(char*)&reuse,sizeof(int)) == -1)
    {
        perror("No es posible reusar el sockets \n");
    }

    // Bind
    if (bind(socket,(struct sockaddr*)&server_addr,sizeof(server_addr))<0)  // Socket,  Direccion de memoria de estructura, tamano de estructura
    {
        perror("Error en bind");
        close(socket); // Ver si quitar esta linea o dejarla
        exit(EXIT_FAILURE);
    }
}

// Crear pool de hilos
void thread_creation() 
{
    // Creacion de un par de hilos
    pthread_t threads[NUM_THREADS]; // Array de identificadores de hilos
    int thread_args[NUM_THREADS];	// Array de argumentos para cada hilo (numero int como ID)
    int rc;							// Variable para código de retorno de pthread_create

    // Creacion de hilos
    for (int j = 0; j < NUM_THREADS; j++) {
        thread_args[j] = j; // Asigna ID al hilo

        /*

            Crea el hilo :
                 - &threads[j]: dirección donde guardar el ID del hilo
                 - NULL: atributos por defecto del hilo
                 - worker: función que ejecutará el hilo
                 - &thread_args[j]: argumento que recibe el hilo (su número de ID)
        */

        rc = pthread_create(&threads[j], NULL, worker, (void*)&thread_args[j]);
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
void* worker(void* arg) {
    int thread_id = *(int*)arg; // Convierte el argumento void* a int*
    printf("Hilo %d listo para aceptar clientes...\n", thread_id);

    // Bucle principal del servidor
    while (1) {
        
        // Estructura para guardar informacion del cliente
        struct sockaddr_in client_addr; // Dirección del cliente
        unsigned int address_size = sizeof(client_addr); // Tamano direccion del cliente

        // 3. Accept
        int connect_sock = accept(listener, (struct sockaddr*)&client_addr, &address_size);

        if (connect_sock == -1) {
            perror("Error aceptando conexión");
            continue;
        }

        printf("Cliente conectado \n");

        // 4. Comienza interaccion del cliente con el servidor. 

        char buffer[BUFFER_SIZE];
        int bytes = recv(connect_sock, buffer, BUFFER_SIZE, 0); // recibe datos enviados por el cliente y los guarda en buffer
        
        if (bytes > 0) 
        {
            buffer[bytes] = '\0';
            printf("Client (%d): %s\n", thread_id, buffer); // Se imprime en el servidor lo que el cliente mando
            handle_request(connect_sock, buffer); // Se ejecuta la funcion para ejecutar la tarea solicitada
        }

        close(connect_sock); // Cerrar conexión cuando termines
        printf("Hilo %d terminó con cliente\n", thread_id);
    }
    pthread_exit(NULL);
}

// Manejar petición del cliente
void handle_request(int client_sock, char* request) 
{
    
    // Variables para almacenar los componentes de la solicitud
    char operation[50]; // Puede ser: list o search
    char category[50]; // Puede ser: titles o authors
    char genre[100]; // Puede ser: science fiction, horror o comedy

    char result[BUFFER_SIZE * 4] = ""; // Buffer grande para almacenar la respuesta
    
    int args = sscanf(request, "%s %s %s", operation, category, genre); //sscanf devuelve el número de argumentos leídos correctamente

    // Si hay menos de dos argumentos en request
    if (args <= 2) 
    {
        strcpy(result, "Error en la instruccion\n");
    }
    
    else if(args == 3)
    {
        // Revisa si la operacion es un list 
        if (strcmp(operation, "list") == 0 && args == 3) 
        {
            // Si es list titles "genre"
            if (strcmp(category, "titles") == 0)
            {
                list_titles(genre, result); // aquí author en realidad es categoría
            }
            
            // list authors "genre"
            else if (strcmp(category, "authors") == 0)
            {
                list_authors(genre, result); // aquí author en realidad es categoría
            }
            
        }
        // Revisa si la operacion es un search
        else if (strcmp(operation, "search") == 0 && args == 3) 
        {
            search_author(category, genre, result); // El nombre del autor debe tener Guion bajo y no espacios
        } 
    }
    // No se reconocio nada
    else 
    {
        strcpy(result, "Command not Recognized\n");
    }

    send(client_sock, result, strlen(result), 0);
    write_log(operation, result);
}

// Listar títulos
void list_titles(const char* genre, char* result) {
    // Intenta abrir el directorio con el nombre especificado en 'genre'
    DIR* dir = opendir(genre);

    // Si no se pudo abrir el directorio (no existe o error de permisos)
    if (!dir) {
        // Escribe un mensaje de error en el buffer 'result'
        sprintf(result, "'%s' genre not found\n", genre);
        return; // Termina la función
    }

    // Variable para leer cada entrada del directorio
    struct dirent* entry;

    // Itera sobre cada archivo/entrada en el directorio
    // readdir(dir) devuelve NULL cuando no hay más archivos
    while ((entry = readdir(dir)) != NULL) {
        // Verifica si el nombre del archivo contiene ".txt"
        if (strstr(entry->d_name, ".txt")) {
            // Busca el primer guión '-' en el nombre del archivo
            char* dash = strchr(entry->d_name, '-');

            // Si encontró un guión en el nombre
            if (dash) 
            {
                // Concatena al resultado la parte del nombre DESPUÉS del guión
                // dash + 1 apunta al carácter siguiente al guión
                strcat(result, dash + 1);

                // Agrega un salto de línea después de cada título
                strcat(result, "\n");
            }
        }
    }

    // Cierra el directorio para liberar recursos
    closedir(dir);
}

// Listar autores
void list_authors(const char* genre, char* result) {
    // Intenta abrir el directorio con el nombre especificado en 'genre'
    DIR* dir = opendir(genre);

    // Si no se pudo abrir el directorio (no existe o error de permisos)
    if (!dir) {
        // Escribe un mensaje de error en el buffer 'result'
        sprintf(result, "Categoría '%s' no encontrada\n", genre);
        return; // Termina la función
    }

    // Variable para leer cada entrada del directorio
    struct dirent* entry;

    // Itera sobre cada archivo/entrada en el directorio
    // readdir(dir) devuelve NULL cuando no hay más archivos
    while ((entry = readdir(dir)) != NULL) {
        // Verifica si el nombre del archivo contiene ".txt"
        if (strstr(entry->d_name, ".txt")) {
            // Busca el primer guión bajo '_' en el nombre del archivo
            char* underscore = strchr(entry->d_name, '_');
            // Busca el primer guión '-' en el nombre del archivo
            char* dash = strchr(entry->d_name, '-');

            // Si encontró ambos delimitadores (_ y -) en el nombre
            if (underscore && dash) {
                // Buffer temporal para almacenar el nombre del autor
                char author[100];

                // Copia la parte del nombre entre '_' y '-' (el autor)
                // underscore + 1: empieza después del '_'
                // dash - underscore - 1: longitud del autor (entre _ y -)
                strncpy(author, underscore + 1, dash - underscore - 1);

                // Asegura que la cadena termine correctamente con carácter nulo
                author[dash - underscore - 1] = '\0';

                // Concatena el nombre del autor al resultado final
                strcat(result, author);

                // Agrega un salto de línea después de cada autor
                strcat(result, "\n");
            }
        }
    }

    // Cierra el directorio para liberar recursos
    closedir(dir);
}

// Buscar libros por autor
// Buscar libros por autor en un género específico
void search_author(const char* author, const char* genre, char* result) {
    // Abrir el directorio del género especificado
    DIR* dir = opendir(genre);

    if (!dir) {
        sprintf(result, "Género '%s' no encontrado\n", genre);
        return;
    }

    int found = 0;
    struct dirent* entry;

    while ((entry = readdir(dir)) != NULL) {
        // Verificar que es archivo .txt
        if (strstr(entry->d_name, ".txt")) {
            // Extraer el autor del nombre del archivo
            char* underscore = strchr(entry->d_name, '_');
            char* dash = strchr(entry->d_name, '-');

            if (underscore && dash) {
                // Extraer el autor (parte entre '_' y '-')
                char file_author[100];
                strncpy(file_author, underscore + 1, dash - underscore - 1);
                file_author[dash - underscore - 1] = '\0';

                // Comparar con el autor buscado (búsqueda case-sensitive)
                if (strcmp(file_author, author) == 0) {
                    // Extraer el título (parte después del '-')
                    char* dot = strrchr(entry->d_name, '.');
                    if (dot) {
                        char title[100];
                        strncpy(title, dash + 1, dot - (dash + 1));
                        title[dot - (dash + 1)] = '\0';

                        // Agregar a resultados
                        strcat(result, title);
                        strcat(result, "\n");
                        found = 1;
                    }
                }
            }
        }
    }
    closedir(dir);

    if (!found) {
        sprintf(result, "No se encontraron libros del autor '%s' en el género '%s'\n", author, genre);
    }
}

// Escribir log
void write_log(const char* operation, const char* message) {
    // Adquirir el semáforo para acceso exclusivo al archivo de log
    // Esto previene condiciones de carrera cuando múltiples hilos escriben simultáneamente
    sem_wait(&log_sem);

    // Abrir el archivo de log en modo "append" (agregar al final)
    // "a" significa que el archivo se crea si no existe, y se escribe al final si existe
    FILE* log = fopen("requests.log", "a");

    // Verificar si el archivo se abrió correctamente
    if (log) {
        // Obtener la hora actual del sistema
        time_t now = time(NULL);

        // Convertir la hora a formato legible (string)
        // ctime() devuelve un string con formato: "Wed Jun 30 21:49:08 2021\n"
        char* t = ctime(&now);

        // Eliminar el salto de línea (\n) al final del string de tiempo
        t[strlen(t) - 1] = '\0';

        // Escribir en el archivo de log con formato:
        // [Fecha y hora] : [Operación] : [Mensaje]
        fprintf(log, "%s : %s : %s\n", t, operation, message);

        // Cerrar el archivo para liberar recursos y asegurar que los datos se escriban
        fclose(log);
    }
    // Si el archivo no se pudo abrir, no se escribe nada (podría agregarse manejo de error)

    // Liberar el semáforo para permitir que otros hilos accedan al archivo de log
    sem_post(&log_sem);
}
