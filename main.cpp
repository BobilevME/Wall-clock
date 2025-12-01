#include <X11/Xlib.h>   
#include <X11/Xutil.h>  
#include <unistd.h>     
#include <ctime>        
#include <cmath>        
#include <iostream>     
#include <string>       

#define WIDTH 400       
#define HEIGHT 400      
#define CLOCK_RADIUS 180 

// Функция draw_hand рисует стрелку часов
// x_center, y_center - центр часов
// angle - угол стрелки в радианах
// length - длина стрелки
void draw_hand(Display* display, Window win, GC gc, int x_center, int y_center, double angle, int length) {
    int x_end = x_center + length * sin(angle); 
    int y_end = y_center - length * cos(angle); 
    XDrawLine(display, win, gc, x_center, y_center, x_end, y_end);
}

// Функция draw_numbers рисует цифры часов (1–12) по кругу
void draw_numbers(Display* display, Window win, GC gc, int x_center, int y_center) {
    for (int i = 1; i <= 12; i++) {
        double angle = (i / 12.0) * 2 * M_PI; 
        int x = x_center + (CLOCK_RADIUS - 40) * sin(angle); 
        int y = y_center - (CLOCK_RADIUS - 40) * cos(angle); 
        std::string num = std::to_string(i);
        XDrawString(display, win, gc, x - 5, y + 5, num.c_str(), num.length()); 
    }
}

// Функция draw_marks рисует отметки минут и часов по кругу
void draw_marks(Display* display, Window win, GC gc, int x_center, int y_center) {
    // 60 делений по минутам
    for (int i = 0; i < 60; i++) { 
        double angle = (i / 60.0) * 2 * M_PI; 
        int x_start = x_center + (CLOCK_RADIUS - 10) * sin(angle); 
        int y_start = y_center - (CLOCK_RADIUS - 10) * cos(angle);
        int x_end, y_end;
        if (i % 5 == 0) { // часовая отметка каждые 5 минутных делений
            x_end = x_center + (CLOCK_RADIUS - 25) * sin(angle); 
            y_end = y_center - (CLOCK_RADIUS - 25) * cos(angle);
        } else {
            x_end = x_center + (CLOCK_RADIUS - 15) * sin(angle); 
            y_end = y_center - (CLOCK_RADIUS - 15) * cos(angle);
        }
        XDrawLine(display, win, gc, x_start, y_start, x_end, y_end); 
    }
}

int main() {
    Display* display = XOpenDisplay(nullptr);
    int screen = DefaultScreen(display);

    Window win = XCreateSimpleWindow(display, RootWindow(display, screen), 100, 100, WIDTH, HEIGHT, 1,
                                     BlackPixel(display, screen), WhitePixel(display, screen));
    XSelectInput(display, win, ExposureMask | KeyPressMask); 
    XMapWindow(display, win); 
    GC gc = XCreateGC(display, win, 0, nullptr); 

    // Создаем красный и белый круги
    XColor redColor, whiteColor;
    Colormap colormap = DefaultColormap(display, screen);
    XParseColor(display, colormap, "red", &redColor);
    XAllocColor(display, colormap, &redColor);
    XParseColor(display, colormap, "white", &whiteColor);
    XAllocColor(display, colormap, &whiteColor);

    XEvent event;

    while (true) {
        while (XPending(display)) {
            XNextEvent(display, &event);
            if (event.type == KeyPress) 
                return 0;
        }

        XClearWindow(display, win); 

        int x_center = WIDTH / 2;
        int y_center = HEIGHT / 2;

        // внешний красный
        XSetForeground(display, gc, redColor.pixel);
        XFillArc(display, win, gc, x_center - CLOCK_RADIUS, y_center - CLOCK_RADIUS,
                 CLOCK_RADIUS * 2, CLOCK_RADIUS * 2, 0, 360 * 64);

        // внутренний белый
        XSetForeground(display, gc, whiteColor.pixel);
        XFillArc(display, win, gc, x_center - (CLOCK_RADIUS - 10), y_center - (CLOCK_RADIUS - 10),
                 (CLOCK_RADIUS - 10) * 2, (CLOCK_RADIUS - 10) * 2, 0, 360 * 64);

        // рисуем отметки
        XSetForeground(display, gc, BlackPixel(display, screen));
        draw_marks(display, win, gc, x_center, y_center);

        // рисуем цифры
        draw_numbers(display, win, gc, x_center, y_center);

        // получаем текущее время
        time_t now = time(nullptr);
        struct tm* local = localtime(&now);

        // вычисляем углы стрелок
        double sec_angle = (local->tm_sec / 60.0) * 2 * M_PI;
        double min_angle = (local->tm_min / 60.0) * 2 * M_PI;
        double hour_angle = ((local->tm_hour % 12) / 12.0 + local->tm_min / 720.0) * 2 * M_PI;

        // рисуем часовую и минутную стрелки
        XSetForeground(display, gc, BlackPixel(display, screen));
        draw_hand(display, win, gc, x_center, y_center, hour_angle, CLOCK_RADIUS - 60);
        draw_hand(display, win, gc, x_center, y_center, min_angle, CLOCK_RADIUS - 40);

        // Рисуем секундную стрелку
        XSetForeground(display, gc, redColor.pixel);
        draw_hand(display, win, gc, x_center, y_center, sec_angle, CLOCK_RADIUS - 20);

        XFlush(display);
        usleep(1000000);
    }

    XCloseDisplay(display);      
    return 0;
}
