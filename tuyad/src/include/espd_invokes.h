#ifndef ESPD_INVOKES_H
#define ESPD_INVOKES_H

#include <libubus.h>
#include <cjson/cJSON.h>
#define DEVICE_BUF_SIZE 512

enum {
        RESPONSE_SUCCESS,
        RESPONSE_MSG,
        RESPONSE_DATA,
        __MAX_RESPONSE,
};

enum {
        DEVICES,
        __MAX_DATA_DEVICES,
};

enum {
        DEVICE_PORT,
        VENDOR_ID,
        PRODUCT_ID,
        __MAX_DEVICE,
};

enum {
        HUMIDITY,
        TEMPERATURE,
        __MAX_DATA_GET,
};

int espd_invoke_devices(struct ubus_context *ubus_ctx, struct cJSON **response);
int espd_invoke_switch(struct ubus_context *ubus_ctx, struct cJSON *input_params, struct cJSON **response);
int espd_invoke_get(struct ubus_context *ubus_ctx, struct cJSON *input_params, struct cJSON **response);
void espd_devices_cb(struct ubus_request *req, int type, struct blob_attr *msg);
void espd_switch_cb(struct ubus_request *req, int type, struct blob_attr *msg);
void espd_get_cb(struct ubus_request *req, int type, struct blob_attr *msg);
int espd_parse_switch_input_params(struct cJSON *input_params, struct blob_buf *msg, int *new_state);
int espd_parse_get_input_params(struct cJSON *input_params, struct blob_buf *msg);
int get_device_string(char *buf, int buf_size, char *port, int port_size, char *vid, int vid_size, char *pid, int pid_size);

#endif