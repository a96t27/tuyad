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

#include <tuya_cacert.h>
#include <netint.h>
#include <telemetry.h>

void on_connected(tuya_mqtt_context_t *context, void *user_data)
{
        (void)user_data;
        (void)context;
        // TY_LOGI("on connected");
}

void on_disconnect(tuya_mqtt_context_t *context, void *user_data)
{
        (void)user_data;
        (void)context;
        // TY_LOGI("on disconnect");
}

int on_save_msg(cJSON *input_params)
{
        if (input_params == NULL) {
                return EXIT_FAILURE;
        }
        cJSON *txtJSON = cJSON_GetObjectItemCaseSensitive(input_params, "txt");
        if (txtJSON == NULL) {
                return EXIT_FAILURE;
        }
        char *txt = cJSON_GetStringValue(txtJSON);
        if (txt == NULL) {
                return EXIT_FAILURE;
        }
        FILE *file = fopen("/tmp/tuya_action.log", "a");
        fprintf(file, "%s\n", txt);
        fclose(file);
        return EXIT_SUCCESS;
}

int execute_action(char *action_code, cJSON *input_params)
{
        if (action_code == NULL) {
                return EXIT_FAILURE;
        }
        int res = EXIT_FAILURE;
        if (strcmp(action_code, "save_msg") == 0) {
                res = on_save_msg(input_params);
        }
        return res;
}


void on_messages(tuya_mqtt_context_t *context, void *user_data, const tuyalink_message_t *msg)
{
        (void)context;
        (void)user_data;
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
                if (execute_action(actionCode, input_params) == EXIT_SUCCESS) {
                        syslog(LOG_INFO, "Succesfuly executed '%s' action", actionCode);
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
                .on_connected = on_connected,
                .on_disconnect = on_disconnect,
                .on_messages = on_messages
        };
        return tuya_mqtt_init(client, &config);
}