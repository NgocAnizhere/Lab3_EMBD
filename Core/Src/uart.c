/*
 * uart.c
 *
 *  Created on: Sep 26, 2023
 *      Author: HaHuyen
 */
#include "uart.h"
#include "ds3231.h"

uint8_t receive_buffer1 = 0;
uint8_t msg[100];

// Ring buffer instance and flag
RingBuffer_t uart_ring_buffer;
uint8_t uart_data_ready_flag = 0;

// Exercise mode variables
ExerciseMode_t current_exercise_mode = EXERCISE_1;
UpdateState_t update_state = UPDATE_IDLE;
uint8_t temp_hours = 0, temp_min = 0, temp_sec = 0;
uint8_t request_retry_count = 0;
uint16_t timeout_counter = 0;
uint8_t command_buffer[32];
uint8_t cmd_index = 0;

void uart_init_rs232(){
	ring_buffer_init(&uart_ring_buffer);
	HAL_UART_Receive_IT(&huart1, &receive_buffer1, 1);
}

// Ring buffer function implementations
void ring_buffer_init(RingBuffer_t* rb){
	rb->head = 0;
	rb->tail = 0;
	rb->count = 0;
}

uint8_t ring_buffer_is_empty(RingBuffer_t* rb){
	return (rb->count == 0);
}

uint8_t ring_buffer_is_full(RingBuffer_t* rb){
	return (rb->count >= RING_BUFFER_SIZE);
}

uint8_t ring_buffer_put(RingBuffer_t* rb, uint8_t data){
	if(ring_buffer_is_full(rb)){
		return 0; // Buffer full, failed to add
	}
	rb->buffer[rb->head] = data;
	rb->head = (rb->head + 1) % RING_BUFFER_SIZE;
	rb->count++;
	return 1; // Success
}

uint8_t ring_buffer_get(RingBuffer_t* rb, uint8_t* data){
	if(ring_buffer_is_empty(rb)){
		return 0; // Buffer empty, no data available
	}
	*data = rb->buffer[rb->tail];
	rb->tail = (rb->tail + 1) % RING_BUFFER_SIZE;
	rb->count--;
	return 1; // Success
}

uint16_t ring_buffer_available(RingBuffer_t* rb){
	return rb->count;
}

void uart_Rs232SendString(uint8_t* str){
	HAL_UART_Transmit(&huart1, (void*)msg, sprintf((void*)msg,"%s",str), 10);
}

void uart_Rs232SendBytes(uint8_t* bytes, uint16_t size){
	HAL_UART_Transmit(&huart1, bytes, size, 10);
}

void uart_Rs232SendNum(uint32_t num){
	if(num == 0){
		uart_Rs232SendString("0");
		return;
	}
    uint8_t num_flag = 0;
    int i;
	if(num < 0) uart_Rs232SendString("-");
    for(i = 10; i > 0; i--)
    {
        if((num / mypow(10, i-1)) != 0)
        {
            num_flag = 1;
            sprintf((void*)msg,"%d",num/mypow(10, i-1));
            uart_Rs232SendString(msg);
        }
        else
        {
            if(num_flag != 0)
            	uart_Rs232SendString("0");
        }
        num %= mypow(10, i-1);
    }
}

void uart_Rs232SendNumPercent(uint32_t num)
{
	sprintf((void*)msg,"%ld",num/100);
    uart_Rs232SendString(msg);
    uart_Rs232SendString(".");
    sprintf((void*)msg,"%ld",num%100);
    uart_Rs232SendString(msg);
}

void HAL_UART_RxCpltCallback(UART_HandleTypeDef *huart){
	if(huart->Instance == USART1){
		// rs232 isr
		// Store received data in ring buffer
		if(ring_buffer_put(&uart_ring_buffer, receive_buffer1)){
			// Set flag to indicate data is ready for processing
			uart_data_ready_flag = 1;
		}

		// turn on the receice interrupt
		HAL_UART_Receive_IT(&huart1, &receive_buffer1, 1);
	}
}

// Helper function: Parse number from string
uint8_t parse_number(uint8_t* str, uint8_t len){
	uint8_t result = 0;
	for(uint8_t i = 0; i < len; i++){
		if(str[i] >= '0' && str[i] <= '9'){
			result = result * 10 + (str[i] - '0');
		} else {
			return 0xFF; // Invalid character
		}
	}
	return result;
}

// Helper function: Validate time value
uint8_t validate_time_value(uint8_t value, uint8_t max_value){
	return (value <= max_value) ? 1 : 0;
}

// Helper function: Reset update state
void reset_update_state(){
	update_state = UPDATE_IDLE;
	temp_hours = 0;
	temp_min = 0;
	temp_sec = 0;
	request_retry_count = 0;
	timeout_counter = 0;
	cmd_index = 0;
}

// Exercise 1: Simple echo with ring buffer
void exc1(){
	if(uart_data_ready_flag){
		uint8_t received_data;

		// Process all available data in the buffer
		while(ring_buffer_get(&uart_ring_buffer, &received_data)){
			// Echo the received data back to the computer
			HAL_UART_Transmit(&huart1, &received_data, 1, 10);
		}

		// Clear the flag after processing all data
		uart_data_ready_flag = 0;
	}
}

// Exercise 2: Update time via RS232
void exc2(){
	// Handle state machine for time update
	switch(update_state){
		case UPDATE_IDLE:
			// Do nothing, waiting for trigger
			break;

		case UPDATE_REQUEST_HOURS:
			uart_Rs232SendString("Hours: ");
			update_state = UPDATE_WAIT_HOURS;
			cmd_index = 0;
			timeout_counter = 0;
			break;

		case UPDATE_WAIT_HOURS:
			// Waiting for hours input
			break;

		case UPDATE_REQUEST_MINUTES:
			uart_Rs232SendString("Minutes: ");
			update_state = UPDATE_WAIT_MINUTES;
			cmd_index = 0;
			timeout_counter = 0;
			break;

		case UPDATE_WAIT_MINUTES:
			// Waiting for minutes input
			break;

		case UPDATE_REQUEST_SECONDS:
			uart_Rs232SendString("Seconds: ");
			update_state = UPDATE_WAIT_SECONDS;
			cmd_index = 0;
			timeout_counter = 0;
			break;

		case UPDATE_WAIT_SECONDS:
			// Waiting for seconds input
			break;

		case UPDATE_COMPLETE:
			// Write to DS3231
			ds3231_Write(ADRESS_HOUR, temp_hours);
			ds3231_Write(ADRESS_MIN, temp_min);
			ds3231_Write(ADRESS_SEC, temp_sec);
			uart_Rs232SendString("\nTime updated successfully!\n");
			reset_update_state();
			break;

		case UPDATE_ERROR:
			uart_Rs232SendString("\nUpdate failed!\n");
			reset_update_state();
			break;
	}

	// Process received data
	if(uart_data_ready_flag){
		uint8_t received_data;

		while(ring_buffer_get(&uart_ring_buffer, &received_data)){
			// Echo back
			HAL_UART_Transmit(&huart1, &received_data, 1, 10);

			if(received_data == '\n' || received_data == '\r'){
				command_buffer[cmd_index] = '\0';

				// Process based on current state
				if(update_state == UPDATE_WAIT_HOURS){
					uint8_t value = parse_number(command_buffer, cmd_index);
					if(value != 0xFF && validate_time_value(value, 23)){
						temp_hours = value;
						update_state = UPDATE_REQUEST_MINUTES;
					} else {
						uart_Rs232SendString("\nInvalid! ");
						update_state = UPDATE_REQUEST_HOURS;
					}
				}
				else if(update_state == UPDATE_WAIT_MINUTES){
					uint8_t value = parse_number(command_buffer, cmd_index);
					if(value != 0xFF && validate_time_value(value, 59)){
						temp_min = value;
						update_state = UPDATE_REQUEST_SECONDS;
					} else {
						uart_Rs232SendString("\nInvalid! ");
						update_state = UPDATE_REQUEST_MINUTES;
					}
				}
				else if(update_state == UPDATE_WAIT_SECONDS){
					uint8_t value = parse_number(command_buffer, cmd_index);
					if(value != 0xFF && validate_time_value(value, 59)){
						temp_sec = value;
						update_state = UPDATE_COMPLETE;
					} else {
						uart_Rs232SendString("\nInvalid! ");
						update_state = UPDATE_REQUEST_SECONDS;
					}
				}

				cmd_index = 0;
			}
			else if(cmd_index < 31){
				command_buffer[cmd_index++] = received_data;
			}
		}

		uart_data_ready_flag = 0;
	}
}

// Exercise 3: Update time with timeout and retry
void exc3(){
	// Increment timeout counter (called every 50ms)
	if(update_state != UPDATE_IDLE && update_state != UPDATE_COMPLETE && update_state != UPDATE_ERROR){
		timeout_counter++;

		// Check for 10 second timeout (10000ms / 50ms = 200 counts)
		if(timeout_counter >= 200){
			request_retry_count++;
			timeout_counter = 0;

			if(request_retry_count >= 3){
				uart_Rs232SendString("\nERROR: No response after 3 retries!\n");
				update_state = UPDATE_ERROR;
				request_retry_count = 0;
			} else {
				uart_Rs232SendString("\nTimeout! Retrying...\n");
				// Resend request based on current state
				if(update_state == UPDATE_WAIT_HOURS){
					update_state = UPDATE_REQUEST_HOURS;
				}
				else if(update_state == UPDATE_WAIT_MINUTES){
					update_state = UPDATE_REQUEST_MINUTES;
				}
				else if(update_state == UPDATE_WAIT_SECONDS){
					update_state = UPDATE_REQUEST_SECONDS;
				}
			}
		}
	}

	// Handle state machine for time update
	switch(update_state){
		case UPDATE_IDLE:
			// Do nothing, waiting for trigger
			break;

		case UPDATE_REQUEST_HOURS:
			uart_Rs232SendString("Hours: ");
			update_state = UPDATE_WAIT_HOURS;
			cmd_index = 0;
			timeout_counter = 0;
			break;

		case UPDATE_WAIT_HOURS:
			// Waiting for hours input
			break;

		case UPDATE_REQUEST_MINUTES:
			uart_Rs232SendString("Minutes: ");
			update_state = UPDATE_WAIT_MINUTES;
			cmd_index = 0;
			timeout_counter = 0;
			break;

		case UPDATE_WAIT_MINUTES:
			// Waiting for minutes input
			break;

		case UPDATE_REQUEST_SECONDS:
			uart_Rs232SendString("Seconds: ");
			update_state = UPDATE_WAIT_SECONDS;
			cmd_index = 0;
			timeout_counter = 0;
			break;

		case UPDATE_WAIT_SECONDS:
			// Waiting for seconds input
			break;

		case UPDATE_COMPLETE:
			// Write to DS3231
			ds3231_Write(ADRESS_HOUR, temp_hours);
			ds3231_Write(ADRESS_MIN, temp_min);
			ds3231_Write(ADRESS_SEC, temp_sec);
			uart_Rs232SendString("\nTime updated successfully!\n");
			reset_update_state();
			break;

		case UPDATE_ERROR:
			uart_Rs232SendString("\nReturning to normal mode...\n");
			reset_update_state();
			break;
	}

	// Process received data
	if(uart_data_ready_flag){
		uint8_t received_data;

		while(ring_buffer_get(&uart_ring_buffer, &received_data)){
			// Echo back
			HAL_UART_Transmit(&huart1, &received_data, 1, 10);

			// Reset timeout when data is received
			timeout_counter = 0;

			if(received_data == '\n' || received_data == '\r'){
				command_buffer[cmd_index] = '\0';

				// Process based on current state
				if(update_state == UPDATE_WAIT_HOURS){
					uint8_t value = parse_number(command_buffer, cmd_index);
					if(value != 0xFF && validate_time_value(value, 23)){
						temp_hours = value;
						request_retry_count = 0; // Reset retry count on success
						update_state = UPDATE_REQUEST_MINUTES;
					} else {
						uart_Rs232SendString("\nInvalid hours! ");
						request_retry_count++;
						if(request_retry_count >= 3){
							uart_Rs232SendString("Too many invalid attempts!\n");
							update_state = UPDATE_ERROR;
							request_retry_count = 0;
						} else {
							update_state = UPDATE_REQUEST_HOURS;
						}
					}
				}
				else if(update_state == UPDATE_WAIT_MINUTES){
					uint8_t value = parse_number(command_buffer, cmd_index);
					if(value != 0xFF && validate_time_value(value, 59)){
						temp_min = value;
						request_retry_count = 0; // Reset retry count on success
						update_state = UPDATE_REQUEST_SECONDS;
					} else {
						uart_Rs232SendString("\nInvalid minutes! ");
						request_retry_count++;
						if(request_retry_count >= 3){
							uart_Rs232SendString("Too many invalid attempts!\n");
							update_state = UPDATE_ERROR;
							request_retry_count = 0;
						} else {
							update_state = UPDATE_REQUEST_MINUTES;
						}
					}
				}
				else if(update_state == UPDATE_WAIT_SECONDS){
					uint8_t value = parse_number(command_buffer, cmd_index);
					if(value != 0xFF && validate_time_value(value, 59)){
						temp_sec = value;
						request_retry_count = 0; // Reset retry count on success
						update_state = UPDATE_COMPLETE;
					} else {
						uart_Rs232SendString("\nInvalid seconds! ");
						request_retry_count++;
						if(request_retry_count >= 3){
							uart_Rs232SendString("Too many invalid attempts!\n");
							update_state = UPDATE_ERROR;
							request_retry_count = 0;
						} else {
							update_state = UPDATE_REQUEST_SECONDS;
						}
					}
				}

				cmd_index = 0;
			}
			else if(cmd_index < 31){
				command_buffer[cmd_index++] = received_data;
			}
		}

		uart_data_ready_flag = 0;
	}
}
