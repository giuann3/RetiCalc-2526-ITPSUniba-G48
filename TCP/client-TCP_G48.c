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
#endif
// ---------------------------

#define PORT 6789

int main() {
    #if defined(_WIN32) || defined(_WIN64)
        WSADATA wsa;
        if (WSAStartup(MAKEWORD(2,2), &wsa) != 0) return 1;
    #endif

    SOCKET_TYPE sock = INVALID_SOCKET;
    struct sockaddr_in serv_addr;
    char buffer[1024] = {0};
    char server_name[100];
    struct hostent *he;

    printf("Inserisci il nome del server (es. localhost): ");
    scanf("%s", server_name);
    
    if ((he = gethostbyname(server_name)) == NULL) {
        printf("Errore risoluzione host\n");
        return 1;
    }

    if (!IS_VALIDSOCKET(sock = socket(AF_INET, SOCK_STREAM, 0))) {
        printf("Errore socket\n");
        return -1;
    }

    serv_addr.sin_family = AF_INET;
    serv_addr.sin_port = htons(PORT);
    
    // Copia indirizzo IP portabile
    #if defined(_WIN32) || defined(_WIN64)
        serv_addr.sin_addr = *((struct in_addr *)he->h_addr);
    #else
        memcpy(&serv_addr.sin_addr, he->h_addr_list[0], he->h_length);
    #endif

    if (connect(sock, (struct sockaddr *)&serv_addr, sizeof(serv_addr)) < 0) {
        printf("\nConnessione fallita\n");
        return -1;
    }

    // Riceve connessione avvenuta
    recv(sock, buffer, 1024, 0);
    printf("Server: %s\n", buffer);

    char lettera;
    printf("Inserisci operazione (A, S, M, D): ");
    scanf(" %c", &lettera);
    char msg[2] = {lettera, '\0'};
    send(sock, msg, strlen(msg), 0);

    memset(buffer, 0, 1024);
    recv(sock, buffer, 1024, 0);
    printf("Operazione: %s\n", buffer);

    if (strcmp(buffer, "TERMINE PROCESSO CLIENT") != 0) {
        int n1, n2;
        printf("Inserisci primo intero: ");
        scanf("%d", &n1);
        printf("Inserisci secondo intero: ");
        scanf("%d", &n2);

        int numeri[2];
        numeri[0] = htonl(n1);
        numeri[1] = htonl(n2);
        
        send(sock, (char*)numeri, sizeof(numeri), 0);

        int risultato_net;
        recv(sock, (char*)&risultato_net, sizeof(risultato_net), 0);
        printf("Risultato ricevuto: %d\n", ntohl(risultato_net));
    } else {
        printf("Operazione non valida. Chiusura.\n");
    }

    CLOSE_SOCKET(sock);
    #if defined(_WIN32) || defined(_WIN64)
        WSACleanup();
    #endif
    return 0;
}