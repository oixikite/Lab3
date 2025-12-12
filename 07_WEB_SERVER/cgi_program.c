/* cgi_program.c - 환경 변수 기반 POST 데이터 처리 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define MAX_INPUT 256
#define MAX_VAL 128

// CGI 메인 함수
int main() {
    char *input_ptr; // 환경 변수 포인터
    char name[MAX_VAL] = {0};
    char age[MAX_VAL] = {0};
    
    // 1. 환경 변수(QUERY_STRING)로부터 POST 데이터 문자열 획득
    // 웹 서버가 setenv()로 설정한 데이터를 가져옵니다.
    input_ptr = getenv("QUERY_STRING");

    // 2. 폼 데이터 파싱 (input_ptr이 NULL이 아닌 경우에만 파싱 진행)
    if (input_ptr != NULL) {
        char *name_start = strstr(input_ptr, "name=");
        char *age_start = strstr(input_ptr, "age=");
        
        // name 파싱
        if (name_start) {
            name_start += 5; // "name=" 다음으로 이동
            char *name_end = strchr(name_start, '&');
            
            size_t copy_len;
            if (name_end) {
                copy_len = name_end - name_start;
            } else {
                copy_len = strlen(name_start);
            }
            
            if (copy_len > 0) {
                strncpy(name, name_start, copy_len < sizeof(name) ? copy_len : sizeof(name) - 1);
                name[copy_len < sizeof(name) ? copy_len : sizeof(name) - 1] = '\0';
            }
        }

        // age 파싱
        if (age_start) {
            age_start += 4; // "age=" 다음으로 이동
            
            size_t copy_len = strlen(age_start);
            if (copy_len > 0) {
                strncpy(age, age_start, copy_len < sizeof(age) ? copy_len : sizeof(age) - 1);
                age[copy_len < sizeof(age) ? copy_len : sizeof(age) - 1] = '\0';
            }
        }
    }

    // 3. 동적인 HTML 응답 생성 (표준 출력으로 반환)
    printf("Content-Type: text/html\r\n\r\n"); // CGI 헤더 (웹 서버가 캡처)
    printf("<html><head><title>CGI Result</title></head><body>");
    printf("<h1>CGI Program Output</h1>");

    if (strlen(name) > 0 && strlen(age) > 0) {
        printf("<p>Name: %s</p>", name);
        printf("<p>Age: %s</p>", age);
    } else {
        // 데이터가 없거나 파싱 실패 시
        printf("<p>Error: Missing or invalid input data.</p>");
        printf("<p>Debug Input: %s</p>", input_ptr ? input_ptr : "NULL");
    }

    printf("</body></html>");

    return 0;
}
