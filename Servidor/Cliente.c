#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <arpa/inet.h>

#define PORT 7200
#define BUFFER_SIZE 1024

int main(int argc, char* argv[]) {
    // Verificar número mínimo de argumentos (operación y categoría)
    if (argc < 3) {
        printf("Uso: %s <operacion> <categoria> [autor]\n", argv[0]);
        exit(1);
    }

    // Crear socket TCP (SOCK_STREAM) para IPv4 (AF_INET)
    int sock = socket(AF_INET, SOCK_STREAM, 0);
    if (sock == -1) {
        perror("Error creando socket");
        exit(1);
    }

    // Configurar estructura de dirección del servidor
    struct sockaddr_in server_addr;
    server_addr.sin_family = AF_INET;          // Familia IPv4
    server_addr.sin_port = htons(PORT);        // Puerto 7200 (convertido a network byte order)
    server_addr.sin_addr.s_addr = inet_addr("127.0.0.1");  // Dirección localhost

    // Establecer conexión con el servidor
    if (connect(sock, (struct sockaddr*)&server_addr, sizeof(server_addr)) == -1) {
        perror("Error conectando al servidor");
        close(sock);
        exit(1);
    }

    // Construir la petición uniendo todos los argumentos
    char request[BUFFER_SIZE] = "";  // Inicializar buffer vacío

    // Recorrer todos los argumentos de línea de comandos (excepto el nombre del programa)
    for (int i = 1; i < argc; i++) {
        // Concatenar cada argumento al buffer de petición
        strncat(request, argv[i], BUFFER_SIZE - strlen(request) - 1);
        // Agregar espacio entre argumentos
        strncat(request, " ", BUFFER_SIZE - strlen(request) - 1);
    }

    // Enviar la petición al servidor a través del socket
    send(sock, request, strlen(request), 0);

    // Buffer para recibir la respuesta del servidor
    char buffer[BUFFER_SIZE];

    // Recibir datos del servidor (bloqueante)
    int bytes = recv(sock, buffer, BUFFER_SIZE, 0);
    if (bytes > 0) {
        buffer[bytes] = '\0';  // Terminar la cadena correctamente
        printf("Respuesta del servidor:\n%s\n", buffer);
    }

    // Cerrar el socket y liberar recursos
    close(sock);
    return 0;
}