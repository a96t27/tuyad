#ifndef ESPD_INVOKES_H
#define ESPD_INVOKES_H

#include <libubus.h>
#include <cjson/cJSON.h>

enum {
        RESPONSE_SUCCESS,
        RESPONSE_MSG,
        RESPONSE_DATA,
        __MAX_RESPONSE,
};

enum {
        DEVICES,
        __MAX_DATA_DEVICES
};

enum {
        DEVICE_PORT,
        VENDOR_ID,
        PRODUCT_ID,
        __MAX_DEVICE
};

int espd_invoke_devices(struct ubus_context *ubus_ctx, struct cJSON **response);


#endif