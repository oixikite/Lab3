#include <stdio.h>
#include <pthread.h>
#include <stdlib.h> // atoi, exit 사용

void *join_thread (void *arg)
{
    pthread_exit(arg); /* return arg; 와 동일 */ // 쓰레드 종료 시 값 반환 
}

int main(int argc, char *argv[])
{
    pthread_t tid;
    int arg, status;
    void *result;

    if (argc < 2) {
        fprintf (stderr, "Usage: jointhread <number>\n"); // 인자 개수 부족 시 사용법 출력
        exit (1);
    }
    arg = atoi (argv[1]); // 명령 행 인자를 정수로 변환
    
    /* 쓰레드 생성 */
    status = pthread_create (&tid, NULL, join_thread, (void *) (long)arg); 
    // 생성된 쓰레드의 ID는 tid에 저장
    
    /* 쓰레드 결합 */
    status = pthread_join (tid, &result); // 쓰레드 종료 대기 및 반환값 획득 

    if (status != 0) 
        fprintf (stderr, "Join thread: %d", status);

    printf("Thread returned: %d\n", (int) (long)result); 
    return (int) (long)result; // 반환값으로 프로그램 종료
}
