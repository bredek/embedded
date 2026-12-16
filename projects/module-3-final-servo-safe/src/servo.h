#pragma once

void servo_init(void);
void servo_set_angle(int deg);      // обмежує до SERVO_MIN_DEG..SERVO_MAX_DEG
