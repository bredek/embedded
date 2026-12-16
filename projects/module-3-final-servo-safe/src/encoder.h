#pragma once

typedef enum {
    BTN_NONE,
    BTN_SHORT,      // відпустили до BTN_LONG_PRESS_MS
    BTN_LONG,       // тримають довше BTN_LONG_PRESS_MS (приходить один раз)
} btn_event_t;

void encoder_init(void);
int encoder_read_steps(void);           // клаців з минулого виклику: + за год. стрілкою, - проти
btn_event_t encoder_button_poll(void);  // викликати кожні POLL_PERIOD_MS
