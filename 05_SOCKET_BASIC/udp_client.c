/* udp_client.c */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <arpa/inet.h>
#include <sys/socket.h>
#include <netinet/in.h>

#define PORT 5000
#define MAXDATASIZE 100

int main(int argc, char *argv[]) {
    int sock;
    struct sockaddr_in serv_addr, from_addr;
    socklen_t from_len = sizeof(from_addr);
    char buf[MAXDATASIZE];

    if (argc != 3) {
        fprintf(stderr, "usage: %s <SERVER IP> <ECHO STRING>\n", argv[0]);
        return 1;
    }

    // 1. 소켓 생성 (SOCK_DGRAM: UDP)
    if ((sock = socket(AF_INET, SOCK_DGRAM, 0)) == -1) {
        perror("socket"); return 1;
    }

    // 2. 서버 주소 설정
    memset(&serv_addr, 0, sizeof(serv_addr));
    serv_addr.sin_family = AF_INET;
    if (inet_pton(AF_INET, argv[1], &serv_addr.sin_addr) <= 0) {
        perror("inet_pton failed"); close(sock); return 1;
    }
    serv_addr.sin_port = htons(PORT);

    // 3. 메시지 송신
    strcpy(buf, argv[2]);
    ssize_t len = strlen(buf);
    if (sendto(sock, buf, len, 0, (struct sockaddr *)&serv_addr, sizeof(serv_addr)) != len) {
        fprintf(stderr, "sendto failed...\n"); close(sock); return 1;
    }
    
    // 4. 에코 메시지 수신
    memset(buf, 0, MAXDATASIZE);
    ssize_t numbytes;
    if ((numbytes = recvfrom(sock, buf, MAXDATASIZE - 1, 0, 
                              (struct sockaddr *)&from_addr, &from_len)) == -1) {
        perror("recvfrom"); close(sock); return 1;
    }
    buf[numbytes] = '\0';
    printf("Received Echo: %s\n", buf);

    // 5. 연결 종료
    close(sock);
    return 0;
}
