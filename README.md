#httpserver
In dieser Datei wird zum Lernprojekt TCP-Sockets in C (POSIX).
Dokumkentiert wird hier was in "server.c" und "client.c" gebaut wurde
und wie der Code im Detail funktioniert.

server.c

#Includes und Konstanten
Verwendete Includes sind "arpa/inet.h" fuer ("inet_addr", "inet_ntoa"), netinet/in.h 
wird fuer ("sockaddr_in" und "htons"), signal.h fuer ("SIGCHLD" -Handling), sys/socket.h
wird fuer Socket APIs genutzt. unistd.h wird fuer ("close", "fork") und der Port ist bei
mir fest auf 9000 gesetzt. ("#define PORT 9000")

#main() Variablen
sockfd - ist der Dateiskriptor des Server-Sockets
ret - Rueckgabewert von "bind(), zum pruefen auf Fehler
serverAddr - (struct sockaddr_in) - Addresstruktur in der Familie, Port und IP des Servers eintrage
clientSocket - Dateidesktriptor den mir accept() pro Verbindung zurueckgibt
cliAddr - (struct sockaddr_in) - wird von accept() mit Addresse/Port des Clients befuellt
addr_size (socklen_t) - Groesse von cliAddr, muss ich accept() als In/Out Parameter mitgeben
childpid (pid_t) - Rueckgabewert von fork() unterscheider Eltern von Kindprozess
cnt - einfacher Zaehler wie viele Clients sich seit Serverstart verbunden haben, nur fuer Konsolenausgabe


#Socket erstellen
sockfd = socket(AF_INET, SOCK_STREAM, 0);
Ich erzeuge einen IPv4-TCP-Socket (SOCK_STREAM = TCP, 0 = Protokoll wird vom Kernel
anhand von Familie+Typ automatisch geawehlt (hier TCP)). Ist sockfd < 0, wird mit
exit(1) abgebrochen und gibt eine Fehlermeldung aus.


#Adresse binden
Hier wird serverAddr komplett genullt mit memset, damit keine Reste im Struct liegen.

server.Addr.sin_family = AF_INET;
server.Addr.sin_port = htons(PORT);
server.Addr.sin_addr.s_addr = inet_addr("127.0.0.1);

"htons" konvertiert den Port von Host weil TCP/IP das so erwartet.
Die IP wurde auf Loopback also 127.0.0.1 gesetzt damit der Server
nur Lokal erreichbar ist. bind() verknuepft dann meinen Socket-Des
-kriptor mit dieser Adresse. Schlaegt das fehl wird mit (ret < 0)
das Programm beendet.

#lauschen
if (listen(sockfd, 10) == 0) { ... }

Backlog von 10 bedeutet, dass bis zu 10 noch nicht abgeholte Verbindungen
duerfen in die Warteschlange des Kernels stauen bevor neue abgelehnt werden.


#zombie-prozesse-vermeiden

signal(SIGCHLD, SIG_IGN);

Damit sich Kindprozesse nicht aufhaengen wenn ihre Eltern gestorben sind 
und zu Zombies werden, wird jede Verbindung bedient die ich in einem Kind-
prozess bediene. Ohne diese Zeile muesste ich nach jedem beendeten Kind 
wait()/waitpid() aufrufen, sonst bleiben Zombie Eintraege in der Prozess
tabelle. Mit SIG_IGN als Haendler fuer SIGCHLD uebernimmt der Kernel das 
Aufraeumen automatisch. 


#Accept Schleife

while (1) {
    clientSocket = accept(sockfd, (struct sockaddr*)&cliAddr, &addr_size);
    ...
}

accept() blockiert, bis ein Client sich verbindet und gibt einen "neuen"
Socket-Deskriptor fuer genaue diese Verbindung zueruck (sockfd bleibt den-
noch der Listening-Socket, wird aber nie fuer Datenverkehr genutzt). Ist 
der Rueckgabewer negativ, beende ich den Server komplett - das ist bei mir
noch sehr grob, ein einzelner accept - Fehler killt den ganzen Prozess statt
nur die Iteration zu ueberspringen. 

Dann wird die Client-IP (inet_ntoa) und Port (ntohs, weil cliAddr den Port
in Netzwerk-Byte-Order haelt.) sowie den hochgezaehlten cnt.


#Fork pro Verbindung

if ((childpid = fork()) == 0) {
    close(sockfd);
    ...
    exit(0);
}
close(clientSocket);

fork() dupliziert den Prozess. Im "Kind" (childpid == 0) wird zuerst sockfd 
geschlossen, das Kind braucht den Listening-Socket nicht, nur seinen eigenen
clientSocket, dann wird:

- Gelesen vom Byte 1023 vom Client in buffer[1024] (der letzte Byte bleibt
fuer den Null Terminator reserviert, buffer ist vorher mit {0} genullt.)

- Ist "valread > 0", wird die Empfangnachricht ausgegeben

- Ein Fester String "hi client" wird zurueckgesendet unabhaengig davon, was 
der CLient geschickt hat. Es gibt keien Auswertung des Inhalts.

- Der "clientSocket" wird geschlossen und das "Kind" wird mit exit(0) beendet.

Im Elternprozess (nach dem if) schliesse ich clientSocket sofort wieder der 
Elternteil bedient keine Verbindungen, nur das Kind haelt den Deskriptor 
offen. Danach geht die "while" Schleife zurueck zu accept() und wartet auf
den naechsten Client.

client.c

#Variablen
client_fd — mein Socket-Deskriptor zum Server.
serv_addr (struct sockaddr_in) — Zieladresse, die ich mit connect()
  anspreche.
status — Rückgabewert von connect().
valread — Anzahl gelesener Bytes von read().
msg — fester Text "Hei hier ist der Client" den ich beim Verbindungs­
  aufbau schicke.
buffer[1024] — Empfangspuffer, mit { 0 }initialisiert.


#Ablaufserklaerung
Ein TCP-Socket wurde genau wie auf dem Server erstellt (socket(AF_INET, SOCK_STREAM, 0))
Mit Fehlerausgabe return -1 bei Misserfolg statt exit()
Ich fuelle serv_addr mit Familie, Port (htons(PORT)) und IP. Die IP trage ich hier ueber 
inet_pton statt inet_addr() ein. funktional fuer IPv4 inet_pton ist nur die moderne auch 
fuer IPv6 nutzbare Funktion. Der Rueckgabewert wird durch ( <== 0 heisst ungueltige Adresse.)
connect(client_fd,...) baut die Verbindung zum Server auf. Schlaegt das fehl, wird hier eine
Meldung ausgegeben und bricht mit return -l ab. Gesendet wird mit msg durch send() und eine
Bestaetigung wird ausgegeben. Eine Antwort wird mit read() gelesen in buffer. Ist valread 
gleich 0 (Fehler oder Verbindung vom Server geschlossen ohne Daten), wird der Socket geschlossen.
Sonst wird buffer ausgegeben (ich verlasse mich darauf das der sevrer einen Null terminierten String)
schickt - bei "hi-client" stimmt das weil "buffer" vorher genullt war und die Antwort kuerzer als der
Puffer ist. Dann wird client_fd geschlossen und beendet mit return 0.


#Lizenz

[MIT](LICENSE)
