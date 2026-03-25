
#ifndef TUYA_METHODS_H
#define TUYA_METHODS_H

#include <tuyalink_core.h>
#include <tuyad_context.h>


void on_connected(tuya_mqtt_context_t *context, void *user_data);
void on_disconnect(tuya_mqtt_context_t *context, void *user_data);
void on_messages(tuya_mqtt_context_t *context, void *user_data, const tuyalink_message_t *msg);
int on_save_msg(cJSON *input_params);
int execute_action(struct tuyad_context *ctx, char *action_code, cJSON *input_params);
int init_connection(tuya_mqtt_context_t *client, char *device_id, char *device_secret);

#endif