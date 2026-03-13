#ifndef UBUS_TELEMETRY_H
#define UBUS_TELEMETRY_H

#include <libubox/blobmsg_json.h>
#include <libubus.h>
#include <tuyalink_core.h>

#define __LOAD_MAX 3

enum {
        FREE_MEMORY,
        TOTAL_MEMORY,
        __MAX_MEMORY,
};

enum {
        LOAD_DATA,
        MEMORY_DATA,
        UPTIME_DATA,
        __MAX_SYSTEM_STATUS,
};


int get_telemetry(struct ubus_context *ubus_ctx, struct cJSON **telemetry);
int send_telemetry(struct ubus_context *ubus_ctx, tuya_mqtt_context_t *client);


#endif