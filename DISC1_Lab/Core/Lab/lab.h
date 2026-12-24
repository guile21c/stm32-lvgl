/* 실습 공통 뼈대. main.c의 USER CODE 구역에서 두 함수만 부른다. */
#ifndef LAB_H
#define LAB_H
#include <stdint.h>

void lab_board_init(void);   /* LCD, SDRAM, 터치 초기화. 스케줄러 시작 전 */
void lab_start(void);        /* 실습 객체와 GUI 태스크 생성. 스케줄러 시작 직전 */

/* 실습 파일(lab_f16.c, lab_f18.c)이 구현한다 */
void lab_init(void);         /* 커널 객체, 태스크, 인터럽트 설정 */
void lab_ui_create(void);    /* GUI 태스크 안에서 한 번 */
void lab_ui_poll(void);      /* GUI 태스크 안에서 주기적으로 */

/* 사용자 버튼(PA0)을 EXTI0 인터럽트로 켠다 */
void lab_button_irq_enable(uint32_t preempt_priority);
#endif
