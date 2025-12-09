#include <stdio.h>
#include <stdlib.h>
#include <string.h>

// --- SEZIONE PORTABILITÀ ---
#if defined(_WIN32) || defined(_WIN64)
    #include <winsock2.h>
    #include <ws2tcpip.h>
    #define CLOSE_SOCKET closesocket
    #define SOCKET_TYPE SOCKET
    #define IS_VALIDSOCKET(s) ((s) != INVALID_SOCKET)
#else
    #include <unistd.h>
    #include <sys/socket.h>
    #include <netinet/in.h>
    #include <arpa/inet.h>
    #include <netdb.h>
    #define CLOSE_SOCKET close
    #define SOCKET_TYPE int
    #define INVALID_SOCKET -1
    #define SOCKET_ERROR -1
    #define IS_VALIDSOCKET(s) ((s) >= 0)
    #define WSAGetLastError() "Errore Socket"
#endif
// ---------------------------

#define PORT 6789
#define BUFFER_SIZE 1024

int main() {
    // Inizializza Winsock solo su Windows
    #if defined(_WIN32) || defined(_WIN64)
        WSADATA wsa;
        if (WSAStartup(MAKEWORD(2,2), &wsa) != 0) {
            printf("Fallito inizializzazione Winsock.\n");
            return 1;
        }
    #endif

    SOCKET_TYPE server_fd, new_socket;
    struct sockaddr_in address;
    
    // Su Linux socklen_t, su Windows int
    #if defined(_WIN32) || defined(_WIN64)
        int addrlen = sizeof(address);
    #else
        socklen_t addrlen = sizeof(address);
    #endif

    char buffer[BUFFER_SIZE] = {0};

    // Creazione socket
    if (!IS_VALIDSOCKET(server_fd = socket(AF_INET, SOCK_STREAM, 0))) {
        perror("Socket fallita");
        return 1;
    }

    // Opzione per riutilizzare la porta (utile su Linux)
    int opt = 1;
    setsockopt(server_fd, SOL_SOCKET, SO_REUSEADDR, (char*)&opt, sizeof(opt));

    address.sin_family = AF_INET;
    address.sin_addr.s_addr = INADDR_ANY;
    address.sin_port = htons(PORT);

    // Bind
    if (bind(server_fd, (struct sockaddr *)&address, sizeof(address)) < 0) {
        perror("Bind fallito");
        return 1;
    }

    // Listen
    if (listen(server_fd, 3) < 0) {
        perror("Listen");
        return 1;
    }

    printf("Server TCP portabile avviato sulla porta %d\n", PORT);

    while(1) {
        printf("In attesa di connessioni...\n");
        
        if (!IS_VALIDSOCKET(new_socket = accept(server_fd, (struct sockaddr *)&address, &addrlen))) {
            perror("Accept fallita");
            continue;
        }

        // 1. Invia conferma connessione
        char *msg_conn = "connessione avvenuta";
        send(new_socket, msg_conn, strlen(msg_conn), 0);

        // 2. Riceve la lettera
        memset(buffer, 0, BUFFER_SIZE);
        recv(new_socket, buffer, 1024, 0);
        char comando = buffer[0];
        printf("Comando ricevuto: %c\n", comando);

        char risposta[50];
        int operazione_valida = 1;

        if (comando == 'A' || comando == 'a') strcpy(risposta, "ADDIZIONE");
        else if (comando == 'S' || comando == 's') strcpy(risposta, "SOTTRAZIONE");
        else if (comando == 'M' || comando == 'm') strcpy(risposta, "MOLTIPLICAZIONE");
        else if (comando == 'D' || comando == 'd') strcpy(risposta, "DIVISIONE");
        else {
            strcpy(risposta, "TERMINE PROCESSO CLIENT");
            operazione_valida = 0;
        }

        send(new_socket, risposta, strlen(risposta), 0);

        if (operazione_valida) {
            int numeri[2];
            int bytes_read = recv(new_socket, (char*)numeri, sizeof(numeri), 0);
            
            if (bytes_read == sizeof(numeri)) {
                int n1 = ntohl(numeri[0]);
                int n2 = ntohl(numeri[1]);
                int risultato = 0;

                if (comando == 'A' || comando == 'a') risultato = n1 + n2;
                else if (comando == 'S' || comando == 's') risultato = n1 - n2;
                else if (comando == 'M' || comando == 'm') risultato = n1 * n2;
                else if (comando == 'D' || comando == 'd') risultato = (n2 != 0) ? n1 / n2 : 0;

                int ris_net = htonl(risultato);
                send(new_socket, (char*)&ris_net, sizeof(ris_net), 0);
            }
        }
        
        CLOSE_SOCKET(new_socket);
        printf("Client servito. Connessione chiusa.\n");
    }

    CLOSE_SOCKET(server_fd);
    #if defined(_WIN32) || defined(_WIN64)
        WSACleanup();
    #endif
    return 0;
}