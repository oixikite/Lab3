/* gtk_basic.c */
#include <gtk/gtk.h>
#include <stdio.h>
#include <stdlib.h>

/* 버튼 클릭 시 호출되는 콜백(Callback) 함수 */
static void on_button_clicked(GtkWidget *widget, gpointer data) {
    // 터미널에 메시지 출력
    printf("Button was clicked! (Data: %s)\n", (char*)data);
}


/* 윈도우 닫기 버튼 또는 Alt+F4 시 호출되는 콜백 함수 */
static void on_destroy(GtkWidget *widget, gpointer data) {
    // GTK+ 메인 루프를 종료
    gtk_main_quit();
}

int main(int argc, char *argv[]) {
    GtkWidget *window;
    GtkWidget *button;
    
    // 1. GTK+ 초기화
    gtk_init(&argc, &argv);

    // 2. 윈도우(최상위 위젯) 생성
    window = gtk_window_new(GTK_WINDOW_TOPLEVEL);
    gtk_window_set_title(GTK_WINDOW(window), "GTK+ Basic Test");
    gtk_container_set_border_width(GTK_CONTAINER(window), 20); // 경계 설정
    
    // 윈도우 닫기 이벤트(destroy)를 on_destroy 함수와 연결
    g_signal_connect(window, "destroy", G_CALLBACK(on_destroy), NULL);

    // 3. 버튼(자식 위젯) 생성
    button = gtk_button_new_with_label("Click Me!");
    
    // 버튼 클릭 이벤트(clicked)를 on_button_clicked 함수와 연결
    // gpointer data로 "Button Data" 문자열을 전달
    g_signal_connect(button, "clicked", G_CALLBACK(on_button_clicked), "Button Data");
    
    // 4. 버튼을 윈도우 컨테이너에 추가 (GTK_CONTAINER)
    gtk_container_add(GTK_CONTAINER(window), button);

    // 5. 모든 위젯을 화면에 표시
    gtk_widget_show_all(window);

    // 6. GTK+ 메인 루프 시작: 이 루프는 이벤트가 발생하기를 기다림.
    gtk_main();

    return 0;
}
