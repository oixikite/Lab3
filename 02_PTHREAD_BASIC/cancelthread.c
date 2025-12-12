#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <string.h> // strerror 사용



/* 취소 상태를 토글하며 실행되는 작업 쓰레드 */
void *cancel_thread(void *arg) {
    int i, old_state;
    
    // 이 쓰레드는 PTHREAD_CANCEL_DEFERRED (지연 취소) 타입을 사용합니다.
    // 이는 취소 요청을 받더라도, 명시적 취소 지점(pthread_testcancel)에서만 종료됨을 의미합니다.
    
    for (i = 1; ; i++) {
        // 1. 취소 비활성화 상태로 전환
        pthread_setcancelstate(PTHREAD_CANCEL_DISABLE, &old_state);
        printf("Thread: cancel state disabled\n");

        // 비활성화 상태에서 1초 대기 (취소 요청이 들어와도 여기서 종료되지 않음)
        sleep(1);

        // 2. 취소 상태 복원 (활성화 상태로 돌아감)
        pthread_setcancelstate(old_state, &old_state);
        printf("Thread: cancel state restored\n");

        // 3. 명시적 취소 지점 확인 (5회마다)
        // 취소 요청이 대기 중이라면 여기서 종료됩니다.
        if (i % 5 == 0) {
            pthread_testcancel(); 
        }
    }
    // 이 라인은 도달하지 않으며, 만약 종료된다면 취소 요청에 의해 발생합니다.
    return arg; 
}


/* 메인 쓰레드: 지정 시간 후 작업 쓰레드에 취소 요청을 보냅니다. */
int main(int argc, char *argv[]) {
    pthread_t tid;
    int arg_sleep_time, status;
    void *result;

    // 1. 인자 확인 및 사용법 출력
    if (argc < 2) {
        fprintf(stderr, "Usage: %s time(sec)\n", argv[0]);
        exit(1);
    }
    
    // 2. 쓰레드 생성
    arg_sleep_time = atoi(argv[1]);
    status = pthread_create(&tid, NULL, cancel_thread, NULL);
    if (status != 0) {
        fprintf(stderr, "Create thread failed: %s\n", strerror(status));
        exit(1);
    }

    // 3. 지정된 시간만큼 대기
    printf("Main: Waiting for %d seconds...\n", arg_sleep_time);
    sleep(arg_sleep_time);

    // 4. 취소 요청 전송
    status = pthread_cancel(tid);
    if (status != 0) {
        fprintf(stderr, "Cancel thread failed: %s\n", strerror(status));
        exit(1);
    }

    // 5. 쓰레드 종료 대기 및 결과 확인
    status = pthread_join(tid, &result);
    if (status != 0) {
        fprintf(stderr, "Join thread failed: %s\n", strerror(status));
        exit(1);
    }
    
    if (result == PTHREAD_CANCELED) {
         printf("Main: Thread successfully cancelled by request.\n");
    } else {
         printf("Main: Thread terminated normally with result: %p\n", result);
    }
    
    return 0;
}
