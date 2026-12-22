#include <stdio.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "driver/gpio.h"

static QueueHandle_t button_queue; //global button queue of type handle that allocates the queue

void can_node_init(void);

void blink_task(void *arg){
    int level = 0;
    gpio_reset_pin(GPIO_NUM_2);
    gpio_set_direction(GPIO_NUM_2, GPIO_MODE_OUTPUT);

    while(1) {
        level = !level;
        gpio_set_level(GPIO_NUM_2, level);
        vTaskDelay(pdMS_TO_TICKS(500));
    }
}

void print_task(void *arg) {
    while(1) {
        printf("tick\n");
        vTaskDelay(pdMS_TO_TICKS(1000));
    }
}

//button interrupt
static void IRAM_ATTR button_isr(void *arg) {
    uint32_t gpio_num = (uint32_t)(uintptr_t)arg;
    BaseType_t woken = pdFALSE; //flag
    xQueueSendFromISR(button_queue, &gpio_num, &woken);
    portYIELD_FROM_ISR(woken);
}

void button_task(void *arg) {
    uint32_t gpio_num;
    while(1) {
        if(xQueueReceive(button_queue, &gpio_num, portMAX_DELAY) == pdTRUE) {
            printf("button event on GPIO %lu\n", (unsigned long)gpio_num);
        }
    }
}

void app_main(void){
    button_queue = xQueueCreate(10, sizeof(uint32_t));
    can_node_init();

    gpio_reset_pin(GPIO_NUM_0);
    gpio_set_direction(GPIO_NUM_0, GPIO_MODE_INPUT);
    gpio_set_intr_type(GPIO_NUM_0, GPIO_INTR_NEGEDGE); // fire interrupt on falling edge on GPIO0
    gpio_install_isr_service(0);
    gpio_isr_handler_add(GPIO_NUM_0, button_isr, (void *)(uintptr_t)GPIO_NUM_0);

    xTaskCreate(blink_task, "blink", 2048, NULL, 5, NULL);
    xTaskCreate(print_task, "print", 4096, NULL, 3, NULL);
    xTaskCreate(button_task, "button", 4096, NULL, 4, NULL);
}


