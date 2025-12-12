/* tcp_server.c */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <arpa/inet.h>
#include <sys/socket.h>
#include <netinet/in.h>

#define PORT 3490
#define BACKLOG 5 // 연결 대기열 크기
#define MAXBUF 100

int main() {
    int ssock, csock; // 서버 소켓, 클라이언트 소켓
    struct sockaddr_in serv_addr, clnt_addr;
    socklen_t sin_size = sizeof(clnt_addr);
    char buf[MAXBUF];

    // 1. 소켓 생성
    if ((ssock = socket(AF_INET, SOCK_STREAM, 0)) == -1) {
        perror("socket"); return 1;
    }

    // 2. 서버 주소 설정 및 바인딩
    memset(&serv_addr, 0, sizeof(serv_addr));
    serv_addr.sin_family = AF_INET;
    serv_addr.sin_port = htons(PORT);
    serv_addr.sin_addr.s_addr = INADDR_ANY; // 모든 인터페이스에서 수락
    
    if (bind(ssock, (struct sockaddr *)&serv_addr, sizeof(serv_addr)) == -1) {
        perror("bind"); close(ssock); return 1;
    }

    // 3. 연결 대기
    if (listen(ssock, BACKLOG) == -1) {
        perror("listen"); close(ssock); return 1;
    }
    printf("TCP Server listening on port %d...\n", PORT);

    while (1) {
        // 4. 클라이언트 연결 수락
        if ((csock = accept(ssock, (struct sockaddr *)&clnt_addr, &sin_size)) == -1) {
            perror("accept"); continue;
        }
        printf("Server: Got connection from %s\n", inet_ntoa(clnt_addr.sin_addr));

        // 5. 메시지 수신
        memset(buf, 0, MAXBUF);
        ssize_t recv_len = recv(csock, buf, MAXBUF, 0);
        if (recv_len > 0) {
            printf("Server: Received '%s'\n", buf);
            
            // 6. 에코 메시지 송신
            if (send(csock, buf, recv_len, 0) == -1) {
                perror("send");
            }
        }
        // 7. 클라이언트 소켓 닫기 (1회성 통신)
        close(csock);
    }
    close(ssock);
    return 0;
}
