/* tcp_client.c */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <arpa/inet.h>
#include <sys/socket.h>
#include <netinet/in.h>

#define PORT 3490
#define MAXDATASIZE 100

int main(int argc, char *argv[]) {
    int csock, numbytes;
    char buf[MAXDATASIZE];
    struct sockaddr_in serv_addr;
    
    if (argc != 3) {
        fprintf(stderr, "usage: %s <SERVER IP> <ECHO STRING>\n", argv[0]);
        return 1;
    }

    // 1. 소켓 생성
    if ((csock = socket(AF_INET, SOCK_STREAM, 0)) == -1) {
        perror("socket"); return 1;
    }

    // 2. 서버 주소 설정
    memset(&serv_addr, 0, sizeof(serv_addr));
    serv_addr.sin_family = AF_INET;
    if (inet_pton(AF_INET, argv[1], &serv_addr.sin_addr) <= 0) {
        perror("inet_pton failed"); close(csock); return 1;
    }
    serv_addr.sin_port = htons(PORT);

    // 3. 서버 연결
    if (connect(csock, (struct sockaddr *)&serv_addr, sizeof(serv_addr)) == -1) {
        perror("connect"); close(csock); return 1;
    }
    printf("Connected to server %s.\n", argv[1]);

    // 4. 메시지 송신
    strcpy(buf, argv[2]);
    ssize_t len = strlen(buf);
    if (send(csock, buf, len, 0) != len) {
        fprintf(stderr, "send failed...\n"); close(csock); return 1;
    }
    
    // 5. 에코 메시지 수신
    memset(buf, 0, MAXDATASIZE);
    if ((numbytes = recv(csock, buf, MAXDATASIZE - 1, 0)) == -1) {
        perror("recv"); close(csock); return 1;
    }
    buf[numbytes] = '\0';
    printf("Received Echo: %s\n", buf);

    // 6. 연결 종료
    close(csock);
    return 0;
}
