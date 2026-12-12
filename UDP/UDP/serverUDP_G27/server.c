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

#define PROTOPORT 5193
#define BUFFER_SIZE 512
#define MAX_CLIENTS 64

typedef struct {
    unsigned long ip;
    unsigned short port;
} ClientEndpoint;

void clearwinsock() {
#if defined WIN32
    WSACleanup();
#endif
}

int is_known_client(ClientEndpoint *clients, int count, unsigned long ip, unsigned short port) {
    for (int i = 0; i < count; i++) {
        if (clients[i].ip == ip && clients[i].port == port) {
            return 1;
        }
    }
    return 0;
}

void convert_vowels_to_upper(char *str) {
    for (int i = 0; str[i] != '\0'; i++) {
        switch (str[i]) {
            case 'a': str[i] = 'A'; break;
            case 'e': str[i] = 'E'; break;
            case 'i': str[i] = 'I'; break;
            case 'o': str[i] = 'O'; break;
            case 'u': str[i] = 'U'; break;
            default: break;
        }
    }
}

int main(void) {
#if defined WIN32
    WSADATA wsa_data;
    if (WSAStartup(MAKEWORD(2, 2), &wsa_data) != 0) {
        printf("Errore in WSAStartup()\n");
        return 1;
    }
#endif

    int my_socket = socket(PF_INET, SOCK_DGRAM, IPPROTO_UDP);
    if (my_socket < 0) {
        perror("Creazione socket UDP fallita");
        clearwinsock();
        return 1;
    }

    struct sockaddr_in sad;
    memset(&sad, 0, sizeof(sad));
    sad.sin_family = AF_INET;
    sad.sin_addr.s_addr = INADDR_ANY;
    sad.sin_port = htons(PROTOPORT);

    if (bind(my_socket, (struct sockaddr *)&sad, sizeof(sad)) < 0) {
        perror("bind() fallita");
        closesocket(my_socket);
        clearwinsock();
        return 1;
    }

    printf("Server UDP avviato e in ascolto sulla porta %d...\n", PROTOPORT);

    ClientEndpoint known_clients[MAX_CLIENTS];
    int known_count = 0;
    int next_slot = 0;

    struct sockaddr_in cad;
    socklen_t client_len;
    char buffer[BUFFER_SIZE];

    while (1) {
        client_len = sizeof(cad);
        int bytes_rcvd = recvfrom(my_socket, buffer, sizeof(buffer) - 1, 0,
                                  (struct sockaddr *)&cad, &client_len);
        if (bytes_rcvd < 0) {
            perror("recvfrom() fallita");
            continue;
        }
        buffer[bytes_rcvd] = '\0';

        unsigned long client_ip = cad.sin_addr.s_addr;
        unsigned short client_port = cad.sin_port;

        if (!is_known_client(known_clients, known_count, client_ip, client_port)) {
            known_clients[next_slot].ip = client_ip;
            known_clients[next_slot].port = client_port;
            next_slot = (next_slot + 1) % MAX_CLIENTS;
            if (known_count < MAX_CLIENTS) {
                known_count++;
            }

            struct hostent *remote_host = gethostbyaddr((const char *)&cad.sin_addr,
                                                        sizeof(struct in_addr), AF_INET);
            const char *client_hostname = (remote_host != NULL) ? remote_host->h_name
                                                                : inet_ntoa(cad.sin_addr);

            printf("MSG ricevuto dal client con nomehost: %s (messaggio: %s)\n",
                   client_hostname, buffer);

            const char *ok_msg = "OK";
            if (sendto(my_socket, ok_msg, strlen(ok_msg) + 1, 0,
                       (struct sockaddr *)&cad, client_len) < 0) {
                perror("sendto() OK fallita");
            }
        } else {
            convert_vowels_to_upper(buffer);

            if (sendto(my_socket, buffer, strlen(buffer) + 1, 0,
                       (struct sockaddr *)&cad, client_len) < 0) {
                perror("sendto() stringa manipolata fallita");
            }
        }
    }

    closesocket(my_socket);
    clearwinsock();
    return 0;
}