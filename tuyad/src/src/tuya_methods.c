#include <tuya_cacert.h>

#include <stdio.h>
#include <stdlib.h>
#include <sys/types.h>
#include <ifaddrs.h>
#include <time.h>
#include <unistd.h>
#include <signal.h>
#include <argp.h>
#include <cJSON.h>
#include <tuya_log.h>
#include <tuya_error_code.h>
#include <system_interface.h>
#include <mqtt_client_interface.h>
#include <tuyalink_core.h>
#include <syslog.h>
#include <string.h>
#include <espd_invokes.h>
#include <tuyad_context.h>



int on_get_devices(struct tuyad_context *ctx)
{
        struct cJSON *response = NULL;
        int ret = EXIT_SUCCESS;
        if (espd_invoke_devices(ctx->ubus_ctx, &response) != EXIT_SUCCESS) {
                tuyalink_thing_property_report(ctx->tuya_ctx, NULL, "{'success': false, 'msg': 'Failed to get devices}");
                ret = EXIT_FAILURE;
                goto err;
        }
        if (response == NULL) {
                tuyalink_thing_property_report(ctx->tuya_ctx, NULL, "{'success': false, 'msg': 'got no response from espd'}");
                return EXIT_FAILURE;
        }
        char *msg_str = cJSON_Print(response);
        tuyalink_thing_property_report(ctx->tuya_ctx, NULL, msg_str);

        free(msg_str);
err:
        if (response != NULL)
                cJSON_Delete(response);
        return ret;
}


int on_switch_state(struct tuyad_context *ctx, struct cJSON *input_params)
{
        struct cJSON *response = NULL;
        int ret = EXIT_SUCCESS;
        if (espd_invoke_switch(ctx->ubus_ctx, input_params, &response) != EXIT_SUCCESS) {
                tuyalink_thing_property_report(ctx->tuya_ctx, NULL, "{'success': false, 'msg': 'Failed to switch}");
                ret = EXIT_FAILURE;
                goto err;
        }
        if (response == NULL) {
                tuyalink_thing_property_report(ctx->tuya_ctx, NULL, "{'success': false, 'msg': 'got no response from espd'}");
                return EXIT_FAILURE;
        }

        char *msg_str = cJSON_Print(response);
        tuyalink_thing_property_report(ctx->tuya_ctx, NULL, msg_str);

        free(msg_str);
err:
        if (response != NULL)
                cJSON_Delete(response);
        return ret;
}


int on_get_sensor(struct tuyad_context *ctx, struct cJSON *input_params)
{
        struct cJSON *response = NULL;
        int ret = EXIT_SUCCESS;
        if (espd_invoke_get(ctx->ubus_ctx, input_params, &response) != EXIT_SUCCESS) {
                tuyalink_thing_property_report(ctx->tuya_ctx, NULL, "{'success': false, 'msg': 'Failed to get sensor data}");
                ret = EXIT_FAILURE;
                goto err;
        }
        if (response == NULL) {
                tuyalink_thing_property_report(ctx->tuya_ctx, NULL, "{'success': false, 'msg': 'got no response from espd'}");
                return EXIT_FAILURE;
        }
        char *msg_str = cJSON_Print(response);
        tuyalink_thing_property_report(ctx->tuya_ctx, NULL, msg_str);

        free(msg_str);
err:
        if (response != NULL)
                cJSON_Delete(response);
        return ret;
}

int execute_action(struct tuyad_context *ctx, char *action_code, struct cJSON *input_params)
{
        if (action_code == NULL) {
                return EXIT_FAILURE;
        }
        int res = EXIT_FAILURE;
        if (strcmp(action_code, "espd_get_devices") == 0) {
                res = on_get_devices(ctx);
        } else if (strcmp(action_code, "espd_switch_state") == 0) {
                res = on_switch_state(ctx, input_params);
        } else if (strcmp(action_code, "espd_get_sensor") == 0) {
                res = on_get_sensor(ctx, input_params);
        }
        return res;
}


void on_messages(tuya_mqtt_context_t *context, void *user_data, const tuyalink_message_t *msg)
{
        (void)context;
        struct cJSON *json = NULL;
        switch (msg->type) {
        case THING_TYPE_ACTION_EXECUTE:
                json = cJSON_Parse(msg->data_string);
                if (json == NULL) {
                        break;
                }
                struct cJSON *action_code_json = cJSON_GetObjectItemCaseSensitive(json, "actionCode");
                if (action_code_json == NULL) {
                        break;
                }
                char *actionCode = cJSON_GetStringValue(action_code_json);
                if (actionCode == NULL) {
                        syslog(LOG_ERR, "Failed to get action code");
                        break;
                }
                struct cJSON *input_params = cJSON_GetObjectItemCaseSensitive(json, "inputParams");
                if (execute_action(user_data, actionCode, input_params) == EXIT_SUCCESS) {
                        syslog(LOG_INFO, "Successfully executed '%s' action", actionCode);
                } else {
                        syslog(LOG_ERR, "Failed to execute '%s' action", actionCode);
                }
                break;

        default:
                break;
        }
        if (json != NULL)
                cJSON_Delete(json);
}

int init_connection(tuya_mqtt_context_t *client, char *device_id, char *device_secret)
{

        const tuya_mqtt_config_t config = {
                .host = "m1.tuyacn.com",
                .port = 8883,
                .cacert = tuya_cacert_pem,
                .cacert_len = sizeof(tuya_cacert_pem),
                .device_id = device_id,
                .device_secret = device_secret,
                .keepalive = 100,
                .timeout_ms = 2000,
                .on_connected = NULL,
                .on_disconnect = NULL,
                .on_messages = on_messages
        };
        return tuya_mqtt_init(client, &config);
}