#ifndef CAN_MESSAGES_H
#define CAN_MESSAGES_H

#include <stdint.h>
#include <stddef.h>
#include <string.h>

#ifdef __cplusplus
extern "C" {
#endif

// IDs and DLCs
#define CAN_ID_HB_JETSON        0x080
#define CAN_ID_HB_CONTROLLER    0x081
#define CAN_ID_HB_ACTUATOR      0x082
#define CAN_DLC_HB_JETSON       2
#define CAN_DLC_HB_NODE         3

// raw frame
typedef struct { uint32_t id; uint8_t dlc; uint8_t data[8]; } can_msg_t;

// node states
typedef enum { NODE_SAFE = 0, NODE_ARMED = 1, NODE_FIRED = 2 } node_state_t;

// deocded msg
typedef struct { uint8_t seq; uint8_t state; uint8_t fault_flags; } hb_t;

// pack/unpack, 0 on success, negative on error
static inline int can_pack_hb(uint32_t id, const hb_t *in, can_msg_t *out) {
    if(in == NULL || out == NULL) return -1;

    memset(out, 0, sizeof *out);
    out -> id = id;
    switch(id) {
        case CAN_ID_HB_JETSON:
            out -> dlc = CAN_DLC_HB_JETSON;
            out -> data[0] = in -> seq;
            out -> data[1] = in -> state;
            break;
        case CAN_ID_HB_CONTROLLER:
        case CAN_ID_HB_ACTUATOR:
            out -> dlc = CAN_DLC_HB_NODE;
            out -> data[0] = in -> seq;
            out -> data[1] = in -> state;
            out -> data[2] = in -> fault_flags;
            break;
        default:
            return -1;
    }
    return 0;
}

static inline int can_unpack_hb(const can_msg_t *in, hb_t *out) {
    if(in == NULL || out == NULL) return -1;
    switch(in -> id) {
        case CAN_ID_HB_JETSON:
            if(in -> dlc != CAN_DLC_HB_JETSON) return -1;
            out -> seq = in -> data[0];
            out -> state = in -> data[1];
            out -> fault_flags = 0;
            break;
        case CAN_ID_HB_CONTROLLER:
        case CAN_ID_HB_ACTUATOR:
            if(in -> dlc != CAN_DLC_HB_NODE) return -1;
            out -> seq = in -> data[0];
            out -> state = in -> data[1];
            out -> fault_flags = in -> data[2];
            break;
        default:
            return -1;
    }
    return 0;
}

#ifdef __cplusplus
}
#endif

#endif