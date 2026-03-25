#ifndef TUYAD_CONTEXT_H
#define TUYAD_CONTEXT_H
#include <libubus.h>
#include <tuyalink_core.h>

struct tuyad_context {
        struct tuya_mqtt_context *tuya_ctx;
        struct ubus_context *ubus_ctx;
};

#endif