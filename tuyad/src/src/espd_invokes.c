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


static struct blobmsg_policy data_get_policy[__MAX_DATA_GET] = {
        [HUMIDITY] = {.name = "humidity", .type = BLOBMSG_TYPE_DOUBLE},
        [TEMPERATURE] = {.name = "temperature", .type = BLOBMSG_TYPE_DOUBLE},
};

int get_device_string(char *buf, int buf_size, char *port, int port_size, char *vid, int vid_size, char *pid, int pid_size)
{
        if (buf == NULL || port == NULL || vid == NULL || pid == NULL) {
                return EXIT_FAILURE;
        }
        int ret = snprintf(buf, buf_size, "{'port':'%.*s','product_id':'%.*s', 'vendor_id': '%.*s'}", port_size, port, pid_size, pid, vid_size, vid);
        if (ret < 1 || ret >buf_size) {
                return EXIT_FAILURE;
        }
        return EXIT_SUCCESS;
}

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
        char device_str[DEVICE_BUF_SIZE] = { 0 };
        char *port = NULL;
        char *vid = NULL;
        char *pid = NULL;
        size_t rem;
        struct blob_attr *cur;
        struct blob_attr *device[__MAX_DEVICE];
        blobmsg_for_each_attr(cur, data[DEVICES], rem)
        {
                blobmsg_parse(device_policy, __MAX_DEVICE, device, blobmsg_data(cur), blobmsg_len(cur));
                port = blobmsg_get_string(device[DEVICE_PORT]);
                vid = blobmsg_get_string(device[VENDOR_ID]);
                pid = blobmsg_get_string(device[PRODUCT_ID]);
                if (get_device_string(device_str, sizeof(device_str), port, strlen(port), vid, strlen(vid), pid, strlen(pid)) != EXIT_SUCCESS) {
                        continue;
                }

                cJSON_AddItemToArray(devices_json, cJSON_CreateString(device_str));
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

void espd_switch_cb(struct ubus_request *req, int type, struct blob_attr *msg)
{

        (void)type;
        if (req == NULL || msg == NULL) {
                syslog(LOG_ERR, "espd_switch_cb got NULL request or message");
                return;
        }
        struct cJSON **response = req->priv;
        *response = cJSON_CreateObject();
        struct blob_attr *tb[__MAX_RESPONSE];
        blobmsg_parse(response_policy, __MAX_RESPONSE, tb, blobmsg_data(msg), blobmsg_len(msg));
        cJSON_AddBoolToObject(*response, "success", blobmsg_get_bool(tb[RESPONSE_SUCCESS]));
        cJSON_AddStringToObject(*response, "msg", blobmsg_get_string(tb[RESPONSE_MSG]));

}

int espd_parse_switch_input_params(struct cJSON *input_params, struct blob_buf *msg, int *new_state)
{
        if (input_params == NULL || msg == NULL || new_state == NULL) {
                return EXIT_FAILURE;
        }
        blobmsg_buf_init(msg);

        struct cJSON *port_json = cJSON_GetObjectItemCaseSensitive(input_params, "port");
        if (port_json == NULL) {
                return EXIT_FAILURE;
        }
        char *port = cJSON_GetStringValue(port_json);
        if (port_json == NULL) {
                return EXIT_FAILURE;
        }
        blobmsg_add_string(msg, "port", port);

        struct cJSON *pin_json = cJSON_GetObjectItemCaseSensitive(input_params, "pin");
        if (pin_json == NULL) {
                return EXIT_FAILURE;
        }
        int pin = (int)cJSON_GetNumberValue(pin_json);
        blobmsg_add_u32(msg, "pin", pin);

        struct cJSON *state_json = cJSON_GetObjectItemCaseSensitive(input_params, "new_state");
        if (state_json == NULL) {
                return EXIT_FAILURE;
        }
        *new_state = cJSON_IsTrue(state_json);

        return EXIT_SUCCESS;
}

int espd_invoke_switch(struct ubus_context *ubus_ctx, struct cJSON *input_params, struct cJSON **response)
{
        if (ubus_ctx == NULL) {
                syslog(LOG_ERR, "espd_invoke_switch got no ubus context");
                return EXIT_FAILURE;
        }
        if (input_params == NULL) {
                syslog(LOG_ERR, "espd_invoke_switch got no input params");
                return EXIT_FAILURE;
        }

        struct blob_buf buf = { 0 };
        int state = 0;
        int ret = EXIT_SUCCESS;
        if (espd_parse_switch_input_params(input_params, &buf, &state) != EXIT_SUCCESS) {
                syslog(LOG_ERR, "Failed to parse arguments for espd");
                ret = EXIT_FAILURE;
                goto err;
        }

        uint32_t id;
        if (ubus_lookup_id(ubus_ctx, "espd", &id) != EXIT_SUCCESS) {
                syslog(LOG_ERR, "Failed to get ubus id for espd");
                ret = EXIT_FAILURE;
                goto err;
        }
        if (ubus_invoke(ubus_ctx, id, state ? "on" : "off", buf.head, espd_switch_cb, response, 3000) != EXIT_SUCCESS) {
                syslog(LOG_ERR, "Failed to invoke switch");
                ret = EXIT_FAILURE;
                goto err;
        }
        cJSON_AddBoolToObject(*response, "espd_state", state);
err:
        blob_buf_free(&buf);
        return ret;
}


void espd_get_cb(struct ubus_request *req, int type, struct blob_attr *msg)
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
        struct blob_attr *data[__MAX_DATA_GET];

        blobmsg_parse(data_get_policy, __MAX_DATA_GET, data, blobmsg_data(tb[RESPONSE_DATA]), blobmsg_len(tb[RESPONSE_DATA]));
        if (data == NULL) {
                return;
        }
        struct cJSON *sensor_data_json = cJSON_CreateObject();
        char buf[7] = { 0 };
        if (data[TEMPERATURE] != NULL) {
                snprintf(buf, sizeof(buf), "%.2f", blobmsg_get_double(data[TEMPERATURE]));
                cJSON_AddStringToObject(sensor_data_json, "temperature", buf);

        }
        if (data[HUMIDITY] != NULL) {
                snprintf(buf, sizeof(buf), "%.2f", blobmsg_get_double(data[HUMIDITY]));
                cJSON_AddStringToObject(sensor_data_json, "humidity", buf);
        }
        cJSON_AddItemToObject(*response, "espd_dht11_data", sensor_data_json);

        return UBUS_STATUS_OK;
}

int espd_parse_get_input_params(struct cJSON *input_params, struct blob_buf *msg)
{
        if (input_params == NULL || msg == NULL) {
                return EXIT_FAILURE;
        }
        blobmsg_buf_init(msg);

        struct cJSON *port_json = cJSON_GetObjectItemCaseSensitive(input_params, "port");
        if (port_json == NULL) {
                return EXIT_FAILURE;
        }
        char *port = cJSON_GetStringValue(port_json);
        if (port == NULL) {
                return EXIT_FAILURE;
        }
        blobmsg_add_string(msg, "port", port);

        struct cJSON *pin_json = cJSON_GetObjectItemCaseSensitive(input_params, "pin");
        if (pin_json == NULL) {
                return EXIT_FAILURE;
        }
        int pin = (int)cJSON_GetNumberValue(pin_json);
        blobmsg_add_u32(msg, "pin", pin);

        struct cJSON *sensor_json = cJSON_GetObjectItemCaseSensitive(input_params, "sensor");
        if (sensor_json == NULL) {
                return EXIT_FAILURE;
        }
        char *sensor = cJSON_GetStringValue(sensor_json);
        if (sensor == NULL) {
                return EXIT_FAILURE;
        }
        blobmsg_add_string(msg, "sensor", sensor);

        struct cJSON *model_json = cJSON_GetObjectItemCaseSensitive(input_params, "model");
        if (model_json == NULL) {
                return EXIT_FAILURE;
        }
        char *model = cJSON_GetStringValue(model_json);
        if (model == NULL) {
                return EXIT_FAILURE;
        }
        blobmsg_add_string(msg, "model", model);


        return EXIT_SUCCESS;
}


int espd_invoke_get(struct ubus_context *ubus_ctx, struct cJSON *input_params, struct cJSON **response)
{
        if (ubus_ctx == NULL) {
                syslog(LOG_ERR, "espd_invoke_get_sensor got no ubus context");
                return EXIT_FAILURE;
        }
        if (input_params == NULL) {
                syslog(LOG_ERR, "espd_invoke_get_sensor got no input params");
                return EXIT_FAILURE;
        }
        if (response == NULL) {
                syslog(LOG_ERR, "espd_invoke_get_sensor got no response");
                return EXIT_FAILURE;
        }

        struct blob_buf buf = { 0 };
        int ret = EXIT_SUCCESS;
        if (espd_parse_get_input_params(input_params, &buf) != EXIT_SUCCESS) {
                syslog(LOG_ERR, "Failed to parse arguments for espd");
                ret = EXIT_FAILURE;
                goto err;
        }

        uint32_t id;
        if (ubus_lookup_id(ubus_ctx, "espd", &id) != EXIT_SUCCESS) {
                syslog(LOG_ERR, "Failed to get ubus id for espd");
                ret = EXIT_FAILURE;
                goto err;
        }
        if (ubus_invoke(ubus_ctx, id, "get", buf.head, espd_get_cb, response, 3000) != EXIT_SUCCESS) {
                syslog(LOG_ERR, "Failed to invoke get");
                ret = EXIT_FAILURE;
        }
err:
        blob_buf_free(&buf);
        return ret;
}