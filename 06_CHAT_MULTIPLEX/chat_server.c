#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <arpa/inet.h>
#include <sys/socket.h>
#include <sys/select.h>
#include <errno.h>

#define PORT 3490
#define MAX_CLIENTS 10
#define BUFFER_SIZE 256

// 연결된 클라이언트 소켓 배열 (0은 빈 슬롯)
int client_socks[MAX_CLIENTS];


/* 모든 클라이언트에게 메시지를 방송합니다. */
void broadcast_message(const char *buffer, int sender_sock) {
    for (int i = 0; i < MAX_CLIENTS; i++) {
        int sock = client_socks[i];
        // 유효한 소켓이고, 메시지를 보낸 자신(sender)이 아닌 경우에만 전송
        if (sock > 0 && sock != sender_sock) {
            if (send(sock, buffer, strlen(buffer), 0) < 0) {
                perror("broadcast send failed");
            }
        }
    }
}

int main() {
    int server_sock, new_sock, max_fd, activity, valread;
    struct sockaddr_in server_addr, client_addr;
    socklen_t addrlen = sizeof(client_addr);
    fd_set readfds; // select()가 감시할 소켓 집합
    char buffer[BUFFER_SIZE];
    
    // 배열 초기화 (0으로)
    for (int i = 0; i < MAX_CLIENTS; i++) {
        client_socks[i] = 0;
    }

    // 1. 서버 소켓 생성 및 옵션 설정
    if ((server_sock = socket(AF_INET, SOCK_STREAM, 0)) == 0) {
        perror("socket failed"); exit(EXIT_FAILURE);
    }
    int opt = 1;
    if (setsockopt(server_sock, SOL_SOCKET, SO_REUSEADDR, (char *)&opt, sizeof(opt)) < 0) {
        perror("setsockopt failed"); exit(EXIT_FAILURE);
    }
    
    // 2. 서버 주소 설정 및 바인딩
    server_addr.sin_family = AF_INET;
    server_addr.sin_addr.s_addr = INADDR_ANY;
    server_addr.sin_port = htons(PORT);
    
    if (bind(server_sock, (struct sockaddr *)&server_addr, sizeof(server_addr)) < 0) {
        perror("bind failed"); exit(EXIT_FAILURE);
    }
    
    // 3. 연결 대기
    if (listen(server_sock, MAX_CLIENTS) < 0) {
        perror("listen failed"); exit(EXIT_FAILURE);
    }
    
    printf("Chat server is running on port %d. Waiting for connections...\n", PORT);
    
    // 메인 루프 (I/O 멀티플렉싱)
    while (1) {
        FD_ZERO(&readfds); 
        FD_SET(server_sock, &readfds); 
        max_fd = server_sock; 
        
        // 4. 클라이언트 소켓들을 감시 목록에 추가
        for (int i = 0; i < MAX_CLIENTS; i++) {
            int sd = client_socks[i];
            if (sd > 0) {
                FD_SET(sd, &readfds);
                if (sd > max_fd) max_fd = sd;
            }
        }
        
        // 5. select() 호출: 이벤트 발생 대기
        // select는 max_fd + 1 범위 내의 FD를 검사합니다.
        activity = select(max_fd + 1, &readfds, NULL, NULL, NULL);
        
        if (activity < 0 && errno != EINTR) {
            printf("select error\n"); continue;
        }
        
        // 6. 새로운 연결 요청 처리 (서버 소켓 이벤트)
        if (FD_ISSET(server_sock, &readfds)) {
            if ((new_sock = accept(server_sock, (struct sockaddr *)&client_addr, &addrlen)) < 0) {
                perror("accept error"); continue;
            }
            
            printf("New connection: FD %d, IP %s, Port %d\n", 
                   new_sock, inet_ntoa(client_addr.sin_addr), ntohs(client_addr.sin_port));
            
            // 새 소켓을 클라이언트 배열의 빈 슬롯에 추가
            for (int i = 0; i < MAX_CLIENTS; i++) {
                if (client_socks[i] == 0) {
                    client_socks[i] = new_sock;
                    break;
                }
            }
        }
        
        // 7. 클라이언트 소켓 이벤트 처리 (데이터 수신 또는 연결 종료)
        for (int i = 0; i < MAX_CLIENTS; i++) {
            int sd = client_socks[i];
            
            if (sd > 0 && FD_ISSET(sd, &readfds)) {
                valread = read(sd, buffer, BUFFER_SIZE);
                
                if (valread == 0) {
                    // 연결 종료 (read()가 0을 반환)
                    printf("Client disconnected: FD %d\n", sd);
                    close(sd);
                    client_socks[i] = 0; // 배열 슬롯 비우기
                } else {
                    // 메시지 수신 및 방송
                    buffer[valread] = '\0';
                    printf("Received from FD %d: %s", sd, buffer);
                    broadcast_message(buffer, sd);
                }
            }
        }
    }
    return 0;
}
