#include <arpa/inet.h>
#include <netinet/in.h>
#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/socket.h>
#include <sys/types.h>
#include <unistd.h>
#define PORT 9000

int main()
{
//Server Socket
    int sockfd, ret;
//Server Socket Address Struktur
    struct sockaddr_in serverAddr;
//Client Socket Address Struktur
    int clientSocket;
//Speichert Byte Groesse des Server Sockets
    struct sockaddr_in cliAddr;
//Kind Prozess
    socklen_t addr_size;
//Erstellt TCP Socket ID in form der IPv4 Familie
    pid_t childpid;
    //Fehlerausgabe wenn Socket invalid ist
    sockfd = socket(AF_INET, SOCK_STREAM, 0);
//Adressstruktur mit NULL initialisiert
if (sockfd < 0){
    printf("Verbindungsfehler.\n");
    exit(1);
}
    printf("Server Socket wurde erstellt.\n");

    memset(&serverAddr, '\0',
    sizeof(serverAddr));
    
//Portnummer und IP zuweisen zum erstellen von Socket
    serverAddr.sin_family = AF_INET;
    serverAddr.sin_port = htons(PORT);
    
//127.0.0.1 ist die Loopback Adresse
    serverAddr.sin_addr.s_addr
    = inet_addr("127.0.0.1");
    
//Socket ID und Socket Struktur wird verbunden
    ret = bind(sockfd,
    (struct sockaddr*)&serverAddr,
    sizeof(serverAddr));
    
//Error handling
    if (ret < 0){
    printf("Verbindungsfehler");
    
        exit(1);
    }
    
//Lauscht nach Verbindung (bis zu 10)
    if (listen(sockfd, 10) == 0){
    printf("Listening...\n\n");
    }

//Verhindert Zombie-Prozesse ohne manuelles wait()
    signal(SIGCHLD, SIG_IGN);

    addr_size = sizeof(cliAddr);
    int cnt = 0;
    while (1) {
//Client wird akzeptiert und speichert seine Infos in cliAddr
        clientSocket = accept(
            sockfd, (struct sockaddr*)&cliAddr,
            &addr_size);
//Error handling
    if (clientSocket < 0){
    exit(1);
    }
    
//Informationen eines verbundenen Clients
    printf("Verbindung von Client %s:%d\n",
    inet_ntoa(cliAddr.sin_addr),
    ntohs(cliAddr.sin_port));

//Anzahl der verbundenen Clients
    printf("Clients verbunden: %d\n\n",
                ++cnt);

//Erstellt Kindprozess
    if ((childpid = fork()) == 0) {

//Schliesst Server Socket ID (Kind braucht ihn nicht)
        close(sockfd);

//Liest Nachricht vom Client
        char buffer[1024] = { 0 };
        int valread = read(clientSocket, buffer, sizeof(buffer) - 1);
        if (valread > 0) {
            printf("Nachricht vom Client: %s\n", buffer);
        }

//Schickt eine Nachricht an den Client
        send(clientSocket, "hi client",
            strlen("hi client"), 0);

//Schliesst Client Socket ID und beendet Kindprozess
        close(clientSocket);
        exit(0);
    }

//Parent braucht clientSocket nicht mehr
    close(clientSocket);
    }

    return 0;
}