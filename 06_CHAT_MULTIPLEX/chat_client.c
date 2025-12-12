#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <arpa/inet.h>
#include <sys/socket.h>
#include <pthread.h>
#include <errno.h>

#define PORT 3490
#define BUFFER_SIZE 256

int sock_fd;


/* 수신 쓰레드: 서버로부터 오는 메시지를 계속해서 받습니다. */
void *receive_messages(void *arg) {
    char buffer[BUFFER_SIZE];
    int valread;
    
    while (1) {
        valread = read(sock_fd, buffer, BUFFER_SIZE - 1);
        
        if (valread > 0) {
            buffer[valread] = '\0';
            printf("\n[Received]: %s", buffer);
            fflush(stdout); // 즉시 출력
        } else if (valread == 0) {
            // 서버 연결 종료
            printf("\nServer disconnected.\n");
            break;
        } else {
            // 에러
            if (errno != EINTR) {
                perror("read error");
                break;
            }
        }
    }
    close(sock_fd);
    exit(EXIT_SUCCESS);
    return NULL;
}

int main(int argc, char *argv[]) {
    struct sockaddr_in server_addr;
    char buffer[BUFFER_SIZE];
    pthread_t recv_thread;
    const char *server_ip = "127.0.0.1";
    
    // IP 인자 처리
    if (argc > 1) {
        server_ip = argv[1];
    }

    // 1. 소켓 생성
    if ((sock_fd = socket(AF_INET, SOCK_STREAM, 0)) < 0) {
        perror("Socket creation error"); return EXIT_FAILURE;
    }

    // 2. 서버 주소 설정
    memset(&server_addr, 0, sizeof(server_addr));
    server_addr.sin_family = AF_INET;
    server_addr.sin_port = htons(PORT);

    if (inet_pton(AF_INET, server_ip, &server_addr.sin_addr) <= 0) {
        perror("Invalid address or address not supported"); return EXIT_FAILURE;
    }

    // 3. 서버에 연결
    if (connect(sock_fd, (struct sockaddr *)&server_addr, sizeof(server_addr)) < 0) {
        perror("Connection failed"); return EXIT_FAILURE;
    }
    printf("Connected to chat server at %s:%d.\n", server_ip, PORT);
    
    // 4. 수신 쓰레드 생성
    if (pthread_create(&recv_thread, NULL, receive_messages, NULL) != 0) {
        perror("Failed to create receive thread"); close(sock_fd); return EXIT_FAILURE;
    }

    // 5. 메인 쓰레드는 사용자 입력 및 송신 처리
    while (1) {
        // 사용자 입력 대기 (입력은 newline 포함)
        if (fgets(buffer, BUFFER_SIZE, stdin) == NULL) break;
        
        // 메시지 송신
        if (send(sock_fd, buffer, strlen(buffer), 0) < 0) {
            perror("Send failed");
            break;
        }
    }

    pthread_join(recv_thread, NULL);
    close(sock_fd);
    return 0;
}
