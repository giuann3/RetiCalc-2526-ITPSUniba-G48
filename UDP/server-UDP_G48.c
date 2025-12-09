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

#define PORT 9876
#define BUFFER_SIZE 1024

int main() {
    #if defined(_WIN32) || defined(_WIN64)
        WSADATA wsa;
        if (WSAStartup(MAKEWORD(2,2), &wsa) != 0) return 1;
    #endif

    SOCKET_TYPE sockfd;
    char buffer[BUFFER_SIZE];
    struct sockaddr_in servaddr, cliaddr;

    // Gestione tipo lunghezza indirizzo (int su Win, socklen_t su Lin)
    #if defined(_WIN32) || defined(_WIN64)
        int len_cli = sizeof(cliaddr);
    #else
        socklen_t len_cli = sizeof(cliaddr);
    #endif

    if (!IS_VALIDSOCKET(sockfd = socket(AF_INET, SOCK_DGRAM, 0))) {
        perror("Socket creation failed");
        return 1;
    }

    memset(&servaddr, 0, sizeof(servaddr));
    servaddr.sin_family = AF_INET;
    servaddr.sin_addr.s_addr = INADDR_ANY;
    servaddr.sin_port = htons(PORT);

    if (bind(sockfd, (const struct sockaddr *)&servaddr, sizeof(servaddr)) < 0) {
        perror("Bind failed");
        return 1;
    }

    printf("Server UDP portabile avviato sulla porta %d\n", PORT);

    while(1) {
        printf("In attesa di dati...\n");
        memset(buffer, 0, BUFFER_SIZE);

        #if !defined(_WIN32) && !defined(_WIN64)
            // Reset len su Linux ad ogni giro
            len_cli = sizeof(cliaddr);
        #endif

        if (recvfrom(sockfd, buffer, BUFFER_SIZE, 0, (struct sockaddr *) &cliaddr, &len_cli) < 0) {
            perror("recvfrom failed");
            continue;
        }
        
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

        sendto(sockfd, risposta, strlen(risposta), 0, (const struct sockaddr *) &cliaddr, len_cli);

        if (operazione_valida) {
            int numeri[2];
            int n = recvfrom(sockfd, (char*)numeri, sizeof(numeri), 0, (struct sockaddr *) &cliaddr, &len_cli);
            
            if (n == sizeof(numeri)) {
                int n1 = ntohl(numeri[0]);
                int n2 = ntohl(numeri[1]);
                int risultato = 0;

                if (comando == 'A' || comando == 'a') risultato = n1 + n2;
                else if (comando == 'S' || comando == 's') risultato = n1 - n2;
                else if (comando == 'M' || comando == 'm') risultato = n1 * n2;
                else if (comando == 'D' || comando == 'd') risultato = (n2 != 0) ? n1 / n2 : 0;

                int ris_net = htonl(risultato);
                sendto(sockfd, (char*)&ris_net, sizeof(ris_net), 0, (const struct sockaddr *) &cliaddr, len_cli);
                printf("Risultato inviato: %d\n", risultato);
            }
        }
    }

    CLOSE_SOCKET(sockfd);
    #if defined(_WIN32) || defined(_WIN64)
        WSACleanup();
    #endif
    return 0;
}