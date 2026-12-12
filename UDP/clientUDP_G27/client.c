#if defined WIN32
#include <winsock.h>
typedef int socklen_t;
#else
#define closesocket close
#include <sys/socket.h>
#include <arpa/inet.h>
#include <unistd.h>
#include <netdb.h>
#endif

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>

#define BUFFER_SIZE 512

void clearwinsock() {
#if defined WIN32
    WSACleanup();
#endif
}

int main(void) {
#if defined WIN32
    WSADATA wsa_data;
    if (WSAStartup(MAKEWORD(2, 2), &wsa_data) != 0) {
        printf("Errore in WSAStartup()\n");
        return 1;
    }
#endif

    char host_input[256];
    int port;

    printf("Inserisci il nome dell'host del server: ");
    if (scanf("%255s", host_input) != 1) {
        fprintf(stderr, "Nome host non valido.\n");
        clearwinsock();
        return 1;
    }

    printf("Inserisci il numero di porta del server: ");
    if (scanf("%d", &port) != 1 || port <= 0 || port > 65535) {
        fprintf(stderr, "Numero di porta non valido.\n");
        clearwinsock();
        return 1;
    }

    int c;
    while ((c = getchar()) != '\n' && c != EOF);

    struct hostent *host = gethostbyname(host_input);
    if (host == NULL) {
        fprintf(stderr, "Risoluzione DNS fallita per: %s\n", host_input);
        clearwinsock();
        return 1;
    }

    int c_socket = socket(PF_INET, SOCK_DGRAM, IPPROTO_UDP);
    if (c_socket < 0) {
        perror("Creazione socket UDP fallita");
        clearwinsock();
        return 1;
    }

    struct sockaddr_in sad;
    memset(&sad, 0, sizeof(sad));
    sad.sin_family = AF_INET;
    sad.sin_port = htons((uint16_t)port);
    memcpy(&sad.sin_addr, host->h_addr_list[0], host->h_length);

    const char *init_msg = "Richiesta di connessione iniziale";
    if (sendto(c_socket, init_msg, strlen(init_msg) + 1, 0,
               (struct sockaddr *)&sad, sizeof(sad)) < 0) {
        perror("Invio messaggio iniziale fallito");
        closesocket(c_socket);
        clearwinsock();
        return 1;
    }

    char in_buf[BUFFER_SIZE];
    struct sockaddr_in from_addr;
    socklen_t from_len = sizeof(from_addr);

    int bytes_rcvd = recvfrom(c_socket, in_buf, sizeof(in_buf) - 1, 0,
                              (struct sockaddr *)&from_addr, &from_len);
    if (bytes_rcvd <= 0) {
        perror("Errore nella ricezione dal server");
        closesocket(c_socket);
        clearwinsock();
        return 1;
    }
    in_buf[bytes_rcvd] = '\0';
    printf("%s\n", in_buf);

    char user_str[BUFFER_SIZE];
    while (1) {        printf("Inserisci una stringa alfanumerica (invio a vuoto per uscire): ");
        if (fgets(user_str, sizeof(user_str), stdin) == NULL) {
            break;
        }
        user_str[strcspn(user_str, "\r\n")] = '\0';

        if (strlen(user_str) == 0) {
            break;
        }

        if (sendto(c_socket, user_str, strlen(user_str) + 1, 0,
                   (struct sockaddr *)&sad, sizeof(sad)) < 0) {
            perror("Invio della stringa fallito");
            break;
        }

        from_len = sizeof(from_addr);
        bytes_rcvd = recvfrom(c_socket, in_buf, sizeof(in_buf) - 1, 0,
                              (struct sockaddr *)&from_addr, &from_len);
        if (bytes_rcvd <= 0) {
            perror("Errore nella ricezione della risposta");
            break;
        }
        in_buf[bytes_rcvd] = '\0';

        printf("Vocali maiuscole ricevute: ");
        for (int i = 0; in_buf[i] != '\0'; i++) {
            if (in_buf[i] == 'A' || in_buf[i] == 'E' || in_buf[i] == 'I' ||
                in_buf[i] == 'O' || in_buf[i] == 'U') {
                printf("%c ", in_buf[i]);
            }
        }
        printf("\n");
    }

    closesocket(c_socket);
    clearwinsock();
    return 0;
}