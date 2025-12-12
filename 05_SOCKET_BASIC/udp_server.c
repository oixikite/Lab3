/* udp_server.c */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <arpa/inet.h>
#include <sys/socket.h>
#include <netinet/in.h>

#define PORT 5000
#define MAXBUF 100

int main() {
    int sock;
    struct sockaddr_in serv_addr, clnt_addr;
    socklen_t clnt_addr_len = sizeof(clnt_addr);
    char buf[MAXBUF];

    // 1. 소켓 생성 (SOCK_DGRAM: UDP)
    if ((sock = socket(AF_INET, SOCK_DGRAM, 0)) == -1) {
        perror("socket"); return 1;
    }

    // 2. 서버 주소 설정 및 바인딩
    memset(&serv_addr, 0, sizeof(serv_addr));
    serv_addr.sin_family = AF_INET;
    serv_addr.sin_port = htons(PORT);
    serv_addr.sin_addr.s_addr = INADDR_ANY;
    
    if (bind(sock, (struct sockaddr *)&serv_addr, sizeof(serv_addr)) == -1) {
        perror("bind"); close(sock); return 1;
    }
    printf("UDP Server listening on port %d...\n", PORT);

    while (1) {
        // 3. 메시지 수신 및 클라이언트 주소 획득
        memset(buf, 0, MAXBUF);
        ssize_t recv_len = recvfrom(sock, buf, MAXBUF, 0, 
                                    (struct sockaddr *)&clnt_addr, &clnt_addr_len);
        if (recv_len > 0) {
            printf("Server: Got connection from %s\n", inet_ntoa(clnt_addr.sin_addr));
            printf("Server: Received '%s'\n", buf);
            
            // 4. 에코 메시지 송신 (클라이언트 주소 사용)
            if (sendto(sock, buf, recv_len, 0, 
                       (struct sockaddr *)&clnt_addr, clnt_addr_len) == -1) {
                perror("sendto");
            }
        }
    }
    close(sock);
    return 0;
}
