#include <assert.h>
#include <stdio.h>
#include <string.h>
#include "can_messages.h"

static void test_pack_controller_bytes(void) {
    hb_t hb = { .seq = 7, .state = NODE_ARMED, .fault_flags = 0 };
    can_msg_t msg;

    assert(can_pack_hb(CAN_ID_HB_CONTROLLER, &hb, &msg) == 0);
    assert(msg.id == 0x081);
    assert(msg.dlc == 3);

    const uint8_t expected[8] = { 7, 1, 0, 0, 0, 0, 0, 0 }; //expected result, seq 7, armed 1...
    assert(memcmp(msg.data, expected, 8) == 0);
}

static void test_pack_jetson(void) {
    hb_t hb = { .seq = 3, .state = NODE_SAFE, .fault_flags = 0 };
    can_msg_t msg;

    assert(can_pack_hb(CAN_ID_HB_JETSON, &hb, &msg) == 0);
    assert(msg.id == 0x080);
    assert(msg.dlc == 2);

    const uint8_t expected[8] = { 3, 0, 0, 0, 0, 0, 0, 0 };
    assert(memcmp(msg.data, expected, 8) == 0);
}

static void test_round_trip(void) {
    const uint32_t ids[] = { CAN_ID_HB_JETSON, CAN_ID_HB_CONTROLLER, CAN_ID_HB_ACTUATOR };
    const uint8_t seqs[] = { 0, 255 };

    for(size_t i = 0; i < sizeof ids / sizeof ids[0]; i++){
        for(size_t j = 0; j < sizeof seqs / sizeof seqs[0]; j++){
            uint8_t flags = (ids[i] == CAN_ID_HB_JETSON) ? 0 : 0x5A; //jetson doesn't have fault flags
            hb_t in = { .seq = seqs[j], .state = NODE_ARMED, .fault_flags = flags };
            hb_t out;
            can_msg_t msg;

            assert(can_pack_hb(ids[i], &in, &msg) == 0);
            assert(can_unpack_hb(&msg, &out) == 0);
            assert(out.seq == in.seq);
            assert(out.state == in.state);
            assert(out.fault_flags == in.fault_flags);
        }
    }
}

static void test_unpack_wrong_dlc(void) {
    hb_t hb = { .seq = 7, .state = NODE_ARMED, .fault_flags = 0 };
    can_msg_t msg;
    assert(can_pack_hb(CAN_ID_HB_CONTROLLER, &hb, &msg) == 0);

    msg.dlc = 2; //controller heartbeat
    hb_t out = { .seq = 9, .state = 9, .fault_flags = 9 };
    assert(can_unpack_hb(&msg, &out) == -1);
    assert(out.seq == 9 && out.state == 9 && out.fault_flags == 9);
}

static void test_bad_id_and_null(void) {
    hb_t hb = { .seq = 1, .state = NODE_SAFE, .fault_flags = 0 };
    can_msg_t msg;
    hb_t out;

    // 0x100 for sim state, not a heartbeat
    assert(can_pack_hb(0x100, &hb, &msg) == -1);

    memset(&msg, 0, sizeof msg);
    msg.id = 0x100;
    msg.dlc = 3;
    assert(can_unpack_hb(&msg, &out) == -1);

    assert(can_pack_hb(CAN_ID_HB_CONTROLLER, NULL, &msg) == -1);
    assert(can_pack_hb(CAN_ID_HB_CONTROLLER, &hb, NULL) == -1);
    assert(can_unpack_hb(NULL, &out) == -1);
    assert(can_unpack_hb(&msg, NULL) == -1);
}

int main(void) {
    test_pack_controller_bytes();
    test_pack_jetson();
    test_round_trip();
    test_unpack_wrong_dlc();
    test_bad_id_and_null();
    printf("All tests passed\n");
    return 0;
}