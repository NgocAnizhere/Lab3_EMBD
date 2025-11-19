/*
 * uart.h
 *
 *  Created on: Sep 26, 2023
 *      Author: HaHuyen
 */
#ifndef INC_UART_H_
#define INC_UART_H_

#include "usart.h"
#include <stdio.h>
#include "utils.h"

// Ring buffer configuration
#define RING_BUFFER_SIZE 256

// Ring buffer structure
typedef struct {
    uint8_t buffer[RING_BUFFER_SIZE];
    uint16_t head;
    uint16_t tail;
    uint16_t count;
} RingBuffer_t;

// Global variables
extern RingBuffer_t uart_ring_buffer;
extern uint8_t uart_data_ready_flag;

// Exercise mode management
typedef enum {
    EXERCISE_1,
    EXERCISE_2,
    EXERCISE_3
} ExerciseMode_t;

typedef enum {
    UPDATE_IDLE,
    UPDATE_REQUEST_HOURS,
    UPDATE_WAIT_HOURS,
    UPDATE_REQUEST_MINUTES,
    UPDATE_WAIT_MINUTES,
    UPDATE_REQUEST_SECONDS,
    UPDATE_WAIT_SECONDS,
    UPDATE_COMPLETE,
    UPDATE_ERROR
} UpdateState_t;

// Global variables for exercises
extern ExerciseMode_t current_exercise_mode;
extern UpdateState_t update_state;
extern uint8_t temp_hours, temp_min, temp_sec;
extern uint8_t request_retry_count;
extern uint16_t timeout_counter;
extern uint8_t command_buffer[32];
extern uint8_t cmd_index;

// Function prototypes
void uart_init_rs232();

void uart_Rs232SendString(uint8_t* str);

void uart_Rs232SendBytes(uint8_t* bytes, uint16_t size);

void uart_Rs232SendNum(uint32_t num);

void uart_Rs232SendNumPercent(uint32_t num);

// Ring buffer functions
void ring_buffer_init(RingBuffer_t* rb);
uint8_t ring_buffer_is_empty(RingBuffer_t* rb);
uint8_t ring_buffer_is_full(RingBuffer_t* rb);
uint8_t ring_buffer_put(RingBuffer_t* rb, uint8_t data);
uint8_t ring_buffer_get(RingBuffer_t* rb, uint8_t* data);
uint16_t ring_buffer_available(RingBuffer_t* rb);

// Exercise functions
void exc1();
void exc2();
void exc3();

// Helper functions
uint8_t parse_number(uint8_t* str, uint8_t len);
uint8_t validate_time_value(uint8_t value, uint8_t max_value);
void reset_update_state();

#endif /* INC_UART_H_ */
