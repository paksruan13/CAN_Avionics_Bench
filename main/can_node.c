#include <stdio.h>
#include "freertos/FreeRTOS.h"
#include "freertos/queue.h"
#include "esp_err.h"
#include "esp_twai.h"
#include "esp_twai_onchip.h"
#include "can_messages.h"
#include <string.h>
#include "freertos/task.h"
#include "driver/gpio.h"

static twai_node_handle_t node;
static QueueHandle_t rx_queue; // can_msg_t items, filled by RX ISR

//ISR
static bool IRAM_ATTR on_rx(
    twai_node_handle_t handle,
    const twai_rx_done_event_data_t *edata,
    void *user_ctx) 
    {
        uint8_t buf[8];
        twai_frame_t f = { .buffer = buf, .buffer_len = sizeof buf };

        if(twai_node_receive_from_isr(handle, &f) != ESP_OK) return false; //take waiting frame and fill in f.header

        can_msg_t msg = { 0 };
        size_t len = f.header.dlc;
        if(len > sizeof msg.data) len = sizeof msg.data;

        msg.id = f.header.id;
        msg.dlc = (uint8_t)len;
        memcpy(msg.data, buf, len); //copy data from buf to msg

        BaseType_t woken = pdFALSE;
        xQueueSendFromISR((QueueHandle_t)user_ctx, &msg, &woken);
        return woken == pdTRUE;
}

static void hb_task(void *arg) { //tx 
    uint8_t seq = 0;
    while(1) {
        hb_t hb = { .seq = seq++, .state = NODE_SAFE, .fault_flags = 0 };
        can_msg_t msg;
        
        if(can_pack_hb(CAN_ID_HB_CONTROLLER, &hb, &msg) != 0) {
            printf("hb pack failed\n");
        } else {
            twai_frame_t frame = {
                .header.id = msg.id,
                .header.dlc = msg.dlc,
                .buffer = msg.data,
                .buffer_len = msg.dlc,
            };

            esp_err_t err = twai_node_transmit(node, &frame, 100);
            if(err != ESP_OK) {
                printf("hb transmit failed: %s\n", esp_err_to_name(err));
            }
        }
        vTaskDelay(pdMS_TO_TICKS(100));
    }
}

static void rx_print_task(void *arg) { //rx
    can_msg_t msg;
    hb_t hb;

    while(1) {
        if(xQueueReceive(rx_queue, &msg, portMAX_DELAY) == pdTRUE) {
            if(can_unpack_hb(&msg, &hb) == 0) {
                printf("rx id=0x%03lx seq=%u state=%u flags=%u\n",
                        (unsigned long)msg.id, hb.seq, hb.state, hb.fault_flags);
            } else {
                printf("rx unrecognized frame id=0x%03lx dlc=%u\n", (unsigned long)msg.id, msg.dlc);
            }
        }
    }
}

void can_node_init(void) {
    rx_queue = xQueueCreate(10, sizeof(can_msg_t));

    twai_onchip_node_config_t cfg = {
        .io_cfg = {
            .tx = GPIO_NUM_21,
            .rx = GPIO_NUM_22,
            .quanta_clk_out = GPIO_NUM_NC,
            .bus_off_indicator = GPIO_NUM_NC,
        },
        .bit_timing.bitrate = 500000,
        .tx_queue_depth = 5,
        .fail_retry_cnt = -1, //if a send fails, retry forever
        .flags = {
            .enable_loopback = true, //temp true with lone node
            .enable_self_test = true, //temp true with lone node
        }
    };

    //create controller
    ESP_ERROR_CHECK(twai_new_node_onchip(&cfg, &node));

    //run interrupt when rx done
    twai_event_callbacks_t cbs = {
        .on_rx_done = on_rx,
    };

    //hook cbs to received frame
    ESP_ERROR_CHECK(twai_node_register_event_callbacks(node, &cbs, rx_queue));

    //controller on, frames flow and ISR fires
    ESP_ERROR_CHECK(twai_node_enable(node));

    xTaskCreate(rx_print_task, "rx_print", 4096, NULL, 4, NULL);
    xTaskCreate(hb_task, "hb", 4096, NULL, 5, NULL);
}

