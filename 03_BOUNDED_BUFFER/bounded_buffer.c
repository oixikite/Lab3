#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <time.h>

#define BUFFER_SIZE 5        // 제한 버퍼의 최대 크기
#define NUM_PRODUCERS 2      // 생산자 쓰레드 개수
#define NUM_CONSUMERS 2      // 소비자 쓰레드 개수

// =======================================================
//  공유 자원 및 동기화 객체 정의
// =======================================================
int buffer[BUFFER_SIZE];
int count = 0;               // 현재 버퍼에 저장된 항목 개수 (뮤텍스로 보호)
int in = 0;                  // 다음에 삽입할 위치 (뮤텍스로 보호)
int out = 0;                 // 다음에 제거할 위치 (뮤텍스로 보호)

pthread_mutex_t mutex = PTHREAD_MUTEX_INITIALIZER;
pthread_cond_t not_empty = PTHREAD_COND_INITIALIZER;     // 소비 조건: 버퍼에 항목이 있을 때
pthread_cond_t not_full = PTHREAD_COND_INITIALIZER;      // 생산 조건: 버퍼에 공간이 있을 때


/* @brief 버퍼에 항목을 삽입하는 생산자 쓰레드 로직 */
void *producer(void* arg) {
    int id = *((int*)arg); 
    srand(time(NULL) ^ id); 

    while (1) {
        int item = rand() % 100; // 생산 항목 생성

        pthread_mutex_lock(&mutex);       // 1. 뮤텍스 잠금 (임계 영역 시작)
        
        // 2. 버퍼가 가득 찼다면 대기 (술어: count == BUFFER_SIZE)
        while (count == BUFFER_SIZE) {    
            printf("[P %d] Buffer is FULL. WAITING...\n", id);
            // 대기 시 뮤텍스 자동 해제, 신호 수신 시 뮤텍스 자동 재획득
            pthread_cond_wait(&not_full, &mutex); 
        }

        // 3. 항목 삽입 (생산)
        buffer[in] = item;
        printf("[P %d] Produced %d at index %d. (Count: %d -> %d)\n", id, item, in, count, count + 1);
        in = (in + 1) % BUFFER_SIZE;
        count++;

        // 4. 소비자에게 알림 (버퍼에 항목이 있으니 소비하라고 신호)
        pthread_cond_signal(&not_empty); 
        pthread_mutex_unlock(&mutex);     // 5. 뮤텍스 해제 (임계 영역 종료)
        
        sleep(rand() % 2); // 0~1초 대기
    }
    return NULL;
}


/* @brief 버퍼에서 항목을 제거하는 소비자 쓰레드 로직 */
void *consumer(void* arg) {
    int id = *((int*)arg);
    srand(time(NULL) ^ (id + 100)); 

    while (1) {
        int item;

        pthread_mutex_lock(&mutex);       // 1. 뮤텍스 잠금 (임계 영역 시작)

        // 2. 버퍼가 비었는지 확인하고 대기 (술어: count == 0)
        while (count == 0) {              
            printf("[C %d] Buffer is EMPTY. WAITING...\n", id);
            // 대기 시 뮤텍스 자동 해제, 신호 수신 시 뮤텍스 자동 재획득
            pthread_cond_wait(&not_empty, &mutex); 
        }

        // 3. 항목 제거 (소비)
        item = buffer[out]; // 항목을 버퍼에서 꺼냄
        printf("[C %d] Consumed %d from index %d. (Count: %d -> %d)\n", id, item, out, count, count - 1);
        out = (out + 1) % BUFFER_SIZE;
        count--;

        // 4. 생산자에게 알림 (버퍼에 공간이 있으니 생산하라고 신호)
        pthread_cond_signal(&not_full);
        pthread_mutex_unlock(&mutex);     // 5. 뮤텍스 해제 (임계 영역 종료)
        
        sleep(rand() % 3); // 0~2초 대기
    }
    return NULL;
}


/* 메인 함수: 쓰레드 생성 및 관리 */
int main() {
    pthread_t producers[NUM_PRODUCERS], consumers[NUM_CONSUMERS];
    int producer_ids[NUM_PRODUCERS] = {1, 2}; 
    int consumer_ids[NUM_CONSUMERS] = {1, 2}; 

    // 생산자 쓰레드 생성
    for (int i = 0; i < NUM_PRODUCERS; i++) {
        pthread_create(&producers[i], NULL, producer, &producer_ids[i]);
    }

    // 소비자 쓰레드 생성
    for (int i = 0; i < NUM_CONSUMERS; i++) {
        pthread_create(&consumers[i], NULL, consumer, &consumer_ids[i]);
    }

    printf("Starting Producer-Consumer Simulation with Buffer Size %d...\n", BUFFER_SIZE);

    // 쓰레드 조인 (무한 루프이므로 Ctrl+C로 종료 필요)
    for (int i = 0; i < NUM_PRODUCERS; i++) {
        pthread_join(producers[i], NULL);
        pthread_join(consumers[i], NULL);
    }
    
    // 정리
    pthread_mutex_destroy(&mutex);
    pthread_cond_destroy(&not_empty);
    pthread_cond_destroy(&not_full);

    return 0;
}
