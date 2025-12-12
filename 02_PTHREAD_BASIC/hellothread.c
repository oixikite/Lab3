#include <pthread.h>
#include <stdio.h> 

void *hello_thread (void *arg)
{
    printf ("Thread: Hello, World!\n"); // 쓰레드 실행 시 메시지 출력
    return arg; 
}

int main() 
{
    pthread_t tid; 
    int status; 
    
    /* 쓰레드 생성 */
    status = pthread_create (&tid, NULL, hello_thread, NULL); 
    if (status != 0) 
        perror ("Create thread"); // 오류 처리
				  
    pthread_exit (NULL); // 메인 쓰레드 종료
}
