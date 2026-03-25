#include <espd_invokes.h>
#include <libubus.h>
#include <libubox/blobmsg_json.h>
#include <cjson/cJSON.h>
#include <syslog.h>


static struct blobmsg_policy response_policy[__MAX_RESPONSE] = {
        [RESPONSE_SUCCESS] = {.name = "success", .type = BLOBMSG_TYPE_BOOL},
        [RESPONSE_MSG] = {.name = "msg", .type = BLOBMSG_TYPE_STRING},
        [RESPONSE_DATA] = {.name = "data", .type = BLOBMSG_TYPE_TABLE},
};

static struct blobmsg_policy data_devices_policy[__MAX_DATA_DEVICES] = {
        [DEVICES] = {.name = "devices", .type = BLOBMSG_TYPE_ARRAY},
};

static struct blobmsg_policy device_policy[__MAX_DEVICE] = {
        [DEVICE_PORT] = {.name = "port", .type = BLOBMSG_TYPE_STRING},
        [VENDOR_ID] = {.name = "vendor_id", .type = BLOBMSG_TYPE_STRING},
        [PRODUCT_ID] = {.name = "product_id", .type = BLOBMSG_TYPE_STRING},
};

void espd_devices_cb(struct ubus_request *req, int type, struct blob_attr *msg)
{
        (void)type;
        if (req == NULL || msg == NULL) {
                syslog(LOG_ERR, "espd_devices_cb got NULL request or message");
                return;
        }
        struct cJSON **response = req->priv;
        *response = cJSON_CreateObject();
        struct blob_attr *tb[__MAX_RESPONSE];
        blobmsg_parse(response_policy, __MAX_RESPONSE, tb, blobmsg_data(msg), blobmsg_len(msg));
        cJSON_AddBoolToObject(*response, "success", blobmsg_get_bool(tb[RESPONSE_SUCCESS]));
        cJSON_AddStringToObject(*response, "msg", blobmsg_get_string(tb[RESPONSE_MSG]));
        struct blob_attr *data[__MAX_DATA_DEVICES];
        blobmsg_parse(data_devices_policy, __MAX_DATA_DEVICES, data, blobmsg_data(tb[RESPONSE_DATA]), blobmsg_len(tb[RESPONSE_DATA]));

        struct cJSON *devices_json = cJSON_CreateArray();
        cJSON_AddItemToObject(*response, "espd_devices", devices_json);
        struct cJSON *device_json;
        char *device_str;
        size_t rem;
        struct blob_attr *cur;
        struct blob_attr *device[__MAX_DEVICE];
        blobmsg_for_each_attr(cur, data[DEVICES], rem)
        {
                device_json = cJSON_CreateObject();
                blobmsg_parse(device_policy, __MAX_DEVICE, device, blobmsg_data(cur), blobmsg_len(cur));
                cJSON_AddStringToObject(device_json, "port", blobmsg_get_string(device[DEVICE_PORT]));
                cJSON_AddStringToObject(device_json, "vendor_id", blobmsg_get_string(device[VENDOR_ID]));
                cJSON_AddStringToObject(device_json, "product_id", blobmsg_get_string(device[PRODUCT_ID]));
                device_str = cJSON_PrintUnformatted(device_json);
                cJSON_AddItemToArray(devices_json, cJSON_CreateString(device_str));
                free(device_str);
                cJSON_Delete(device_json);
        }
}

int espd_invoke_devices(struct ubus_context *ubus_ctx, struct cJSON **response)
{
        if (ubus_ctx == NULL) {
                syslog(LOG_ERR, "espd_invoke_devices got no ubus context");
                return EXIT_FAILURE;
        }
        uint32_t id;
        if (ubus_lookup_id(ubus_ctx, "espd", &id) != EXIT_SUCCESS) {
                syslog(LOG_ERR, "Failed to get ubus id for espd");
                return EXIT_FAILURE;
        }
        if (ubus_invoke(ubus_ctx, id, "devices", NULL, espd_devices_cb, response, 3000) != EXIT_SUCCESS) {
                syslog(LOG_ERR, "Failed to invoke devices");
                return EXIT_FAILURE;
        }
        return EXIT_SUCCESS;
}