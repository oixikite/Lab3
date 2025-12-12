/* web_server.c - HTTP/CGI 처리 웹 서버 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <arpa/inet.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <sys/types.h>
#include <sys/stat.h>
#include <fcntl.h>
#include <errno.h>

#define PORT 8080
#define QLEN 10
#define BUFFER_SIZE 2048
#define CGI_PROGRAM "./cgi_program"
#define DOCUMENT_ROOT "./" // 웹 서버의 정적 파일 경로

// 전방 선언
void handle_client(int client_sock);
void send_response(int client_sock, const char *status, const char *content_type, const char *body);
void handle_get(int client_sock, const char *resource);
void handle_post(int client_sock, const char *body);

// =================================================================
//  HTTP 응답 및 에러 전송 함수
// =================================================================

/* HTTP 응답 헤더와 본문을 전송 */
void send_response(int client_sock, const char *status, const char *content_type, const char *body) {
    char header[BUFFER_SIZE];
    size_t body_len = body ? strlen(body) : 0;

    // HTTP 헤더 구성
    snprintf(header, sizeof(header),
             "HTTP/1.1 %s\r\n"
             "Server: Simple-C-Webserver\r\n"
             "Content-Type: %s\r\n"
             "Content-Length: %zu\r\n"
             "Connection: close\r\n"
             "\r\n", 
             status, content_type, body_len);
    
    // 헤더 전송
    write(client_sock, header, strlen(header));
    
    // 본문 전송
    if (body) {
        write(client_sock, body, body_len);
    }
}

// =================================================================
//  GET 메소드 처리 함수
// =================================================================
void handle_get(int client_sock, const char *resource) {
    char full_path[BUFFER_SIZE];
    snprintf(full_path, sizeof(full_path), "%s%s", DOCUMENT_ROOT, resource);
    
    int fd = open(full_path, O_RDONLY);
    if (fd < 0) {
        // 404 Not Found
        char *body = "<h1>404 Not Found</h1>";
        send_response(client_sock, "404 Not Found", "text/html", body);
        return;
    }

    // 파일 크기 획득
    struct stat st;
    fstat(fd, &st);
    off_t file_size = st.st_size;

    // 200 OK 헤더 전송
    char header[BUFFER_SIZE];
    snprintf(header, sizeof(header),
             "HTTP/1.1 200 OK\r\n"
             "Server: Simple-C-Webserver\r\n"
             "Content-Type: text/html\r\n" // 단순화를 위해 모든 파일을 text/html로 가정
             "Content-Length: %ld\r\n"
             "Connection: close\r\n"
             "\r\n", 
             (long)file_size);
    write(client_sock, header, strlen(header));

    // 파일 내용 전송
    char file_buffer[BUFFER_SIZE];
    ssize_t bytes_read;
    while ((bytes_read = read(fd, file_buffer, sizeof(file_buffer))) > 0) {
        write(client_sock, file_buffer, bytes_read);
    }

    close(fd);
}

// =================================================================
//  POST/CGI 메소드 처리 함수 (환경 변수 기반)
// =================================================================
void handle_post(int client_sock, const char *body) {
    FILE *pipe = NULL;
    char cgi_output[BUFFER_SIZE * 2] = {0}; // 출력 버퍼 크기 증가
    size_t body_len;

    // 1. POST 데이터의 길이를 확인하고 널 종료 문자 제거 (CGI에 전달할 body 준비)
    // HTTP 요청 본문의 끝에는 Content-Length만큼의 데이터만 존재해야 함.
    // body에는 Content-Length만큼의 데이터만 있다고 가정
    body_len = strlen(body);
    
    // CGI 프로그램이 데이터를 환경 변수 QUERY_STRING으로 읽도록 설정
    if (setenv("QUERY_STRING", body, 1) != 0) {
        perror("setenv failed");
        send_response(client_sock, "500 Internal Server Error", "text/html", "<h1>500 Internal Error: setenv failed</h1>");
        return;
    }

    // 2. CGI 프로그램 실행 ('r' 모드로 파이프를 읽기 전용으로 사용)
    // CGI 프로그램은 QUERY_STRING을 읽고 결과를 stdout으로 출력
    pipe = popen(CGI_PROGRAM, "r");
    if (pipe == NULL) {
        perror("popen failed");
        send_response(client_sock, "500 Internal Server Error", "text/html", "<h1>500 Internal Error: popen failed. Check permissions and path.</h1>");
        // 환경 변수 해제 (필수는 아니지만 정리)
        unsetenv("QUERY_STRING"); 
        return;
    }

    // 3. CGI 프로그램의 표준 출력(stdout) 결과 캡처
    // fread는 CGI 프로그램의 출력이 끝날 때까지 블로킹됨.
    size_t output_len = fread(cgi_output, 1, sizeof(cgi_output) - 1, pipe);
    cgi_output[output_len] = '\0'; // 널 종료

    // 4. 파이프 닫기
    pclose(pipe);
    unsetenv("QUERY_STRING"); // 환경 변수 해제

    // 5. 캡처된 CGI 출력을 클라이언트에게 응답
    // CGI 출력에는 이미 "Content-Type" 헤더가 포함되어 있다고 가정
    char final_response[BUFFER_SIZE * 3]; // 최종 응답 버퍼
    size_t cgi_content_len = strlen(cgi_output);

    // HTTP/1.1 200 OK 상태 라인과 Content-Length만 계산하여 헤더 시작 부분을 구성
    snprintf(final_response, sizeof(final_response),
             "HTTP/1.1 200 OK\r\n"
             "Server: Simple-C-Webserver\r\n"
             "Content-Length: %zu\r\n"
             "Connection: close\r\n"
             "\r\n%s",
             cgi_content_len, cgi_output);

    write(client_sock, final_response, strlen(final_response));
}


// =================================================================
//  클라이언트 요청 처리 (메인 로직)
// =================================================================

/* 클라이언트의 HTTP 요청을 처리하고 메소드를 라우팅 */
void handle_client(int client_sock) {
    char buffer[BUFFER_SIZE] = {0};
    char method[10], resource[256], protocol[20];
    char *body = NULL;
    
    // 요청 수신
    if (recv(client_sock, buffer, sizeof(buffer) - 1, 0) <= 0) return;
    
    printf("--- Received Request ---\n%s------------------------\n", buffer);

    // 요청 라인 파싱 (GET /index.html HTTP/1.1)
    if (sscanf(buffer, "%s %s %s", method, resource, protocol) != 3) {
        send_response(client_sock, "400 Bad Request", "text/html", "<h1>400 Bad Request</h1>");
        return;
    }

    // POST 본문 위치 찾기 (헤더와 본문 사이의 빈 줄)
    body = strstr(buffer, "\r\n\r\n");
    if (body) {
        body += 4; // 본문의 시작점
    }

    // 메소드 라우팅
    if (strcmp(method, "GET") == 0) {
        if (strcmp(resource, "/") == 0) {
            handle_get(client_sock, "index.html"); // 루트 요청 시 index.html 기본 처리
        } else {
            handle_get(client_sock, resource + 1); // '/' 제거 후 리소스 전달
        }
    } else if (strcmp(method, "POST") == 0 && body) {
        // POST는 CGI 프로그램에게 라우팅
        handle_post(client_sock, body);
    } else {
        // 기타 지원하지 않는 메소드
        send_response(client_sock, "405 Method Not Allowed", "text/html", "<h1>405 Method Not Allowed</h1>");
    }
}


/* 메인 서버 루프 */
int main() {
    int server_sock, client_sock;
    struct sockaddr_in server_addr, client_addr;
    socklen_t client_addr_len = sizeof(client_addr);

    // 1. 서버 소켓 생성
    server_sock = socket(AF_INET, SOCK_STREAM, 0);
    if (server_sock == -1) {
        perror("socket"); return 1;
    }

    // 2. 주소 설정
    server_addr.sin_family = AF_INET;
    server_addr.sin_port = htons(PORT);
    server_addr.sin_addr.s_addr = INADDR_ANY;

    // 포트 재사용 옵션 설정 추가
    int opt = 1;
    if (setsockopt(server_sock, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt)) < 0) {
    	perror("setsockopt(SO_REUSEADDR) failed");
    	close(server_sock);
    	return 1;
    }

    // 3. 바인딩
    if (bind(server_sock, (struct sockaddr *)&server_addr, sizeof(server_addr)) == -1) {
        perror("bind"); close(server_sock); return 1;
    }

    // 4. 연결 대기
    if (listen(server_sock, QLEN) == -1) {
        perror("listen"); close(server_sock); return 1;
    }
    printf("HTTP Server listening on port %d...\n", PORT);

    // 5. 메인 루프: 클라이언트 연결 수락
    while (1) {
        client_sock = accept(server_sock, (struct sockaddr *)&client_addr, &client_addr_len);
        if (client_sock == -1) {
            perror("accept"); continue;
        }

        // 클라이언트 요청 처리
        handle_client(client_sock);

        // 연결 닫기 (HTTP/1.1 Connection: close)
        close(client_sock);
    }

    close(server_sock); // 도달하지 않음
    return 0;
}
