#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <string.h>

// =======================================================
//  공유 자원 및 동기화 객체 정의
// =======================================================

// 0: 부모 차례, 1: 자식 차례 (이진 플래그)
int turn = 0; 

pthread_mutex_t mutex = PTHREAD_MUTEX_INITIALIZER;  // 상호 배제를 위한 뮤텍스
pthread_cond_t cond = PTHREAD_COND_INITIALIZER;     // 동기화 대기를 위한 조건 변수


/* 자식 쓰레드 함수 */
void *child_thread(void *arg) {
    while (1) {
        pthread_mutex_lock(&mutex);       // 1. 뮤텍스 잠금 
        
        // 2. 자신의 차례(turn == 1)가 아니면 대기 
        while (turn != 1) {
            // 대기하면서 뮤텍스 자동 해제, 신호 수신 시 뮤텍스 자동 재획득 
            pthread_cond_wait(&cond, &mutex); 
        }

        // 3. 메시지 출력 및 플래그 토글
        printf("[CHILD] hello child\n");
        turn = 0; // 차례를 부모(0)에게 넘김

        // 4. 부모 쓰레드에게 신호 보냄
        pthread_cond_signal(&cond);       // 대기 중인 다른 쓰레드(부모)를 깨움
        pthread_mutex_unlock(&mutex);     // 5. 뮤텍스 해제

        sleep(1); // 1초 대기 후 다음 루프 실행
    }
    return NULL;
}


/* 메인 (부모) 쓰레드 로직 */
int main() {
    pthread_t tid;
    
    // 1. 자식 쓰레드 생성
    if (pthread_create(&tid, NULL, child_thread, NULL) != 0) {
        perror("Thread creation failed");
        return 1;
    }
    
    printf("Starting Parent/Child Sync (1s interval). Press Ctrl+C to exit.\n");

    while (1) {
        pthread_mutex_lock(&mutex);       // 1. 뮤텍스 잠금
        
        // 2. 자신의 차례(turn == 0)가 아니면 대기 
        while (turn != 0) {
            // 대기 시 뮤텍스 해제
            pthread_cond_wait(&cond, &mutex); 
        }

        // 3. 메시지 출력 및 플래그 토글
        printf("[PARENT] hello parent\n");
        turn = 1; // 차례를 자식(1)에게 넘김

        // 4. 자식 쓰레드에게 신호 보냄
        pthread_cond_signal(&cond);       // 대기 중인 자식 쓰레드를 깨움
        pthread_mutex_unlock(&mutex);     // 5. 뮤텍스 해제

        sleep(1); // 1초 대기 후 다음 루프 실행
    }

    // 정리 (도달하지 않음)
    pthread_join(tid, NULL);
    pthread_mutex_destroy(&mutex);
    pthread_cond_destroy(&cond);

    return 0;
}
