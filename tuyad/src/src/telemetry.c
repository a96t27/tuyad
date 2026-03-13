#include <libubox/blobmsg_json.h>
#include <libubus.h>
#include <syslog.h>
#include <telemetry.h>
#include <cJSON.h>



static const struct blobmsg_policy memory_policy[__MAX_MEMORY] = {
        [TOTAL_MEMORY] = {.name = "total", .type = BLOBMSG_TYPE_INT64},
        [FREE_MEMORY] = {.name = "free", .type = BLOBMSG_TYPE_INT64},
};

static const struct blobmsg_policy system_status_policy[__MAX_SYSTEM_STATUS] = {
        [LOAD_DATA] = {.name = "load", .type = BLOBMSG_TYPE_ARRAY},
        [MEMORY_DATA] = {.name = "memory", .type = BLOBMSG_TYPE_TABLE},
        [UPTIME_DATA] = {.name = "uptime", .type = BLOBMSG_TYPE_INT32},
};

static void system_status_cb(struct ubus_request *req, int type, struct blob_attr *msg)
{
        syslog(LOG_DEBUG, "Inside system_status_cb");
        struct cJSON *telemetry = (struct cJSON *)req->priv;
        int loads[__LOAD_MAX] = { 0 };
        struct blob_attr *system_status[__MAX_SYSTEM_STATUS];
        struct blob_attr *memory[__MAX_MEMORY];
        blobmsg_parse(system_status_policy, __MAX_SYSTEM_STATUS, system_status, blob_data(msg), blob_len(msg));
        if (!system_status[MEMORY_DATA]) {
                syslog(LOG_ERR, "No memory data received");
                return;
        } else if (!system_status[LOAD_DATA]) {
                syslog(LOG_ERR, "No load data received");
                return;
        } else if (!system_status[UPTIME_DATA]) {
                syslog(LOG_ERR, "No uptime data received");
                return;
        }
        char buffer[32];
        snprintf(buffer, sizeof(buffer), "%d", blobmsg_get_u32(system_status[UPTIME_DATA]));
        cJSON_AddStringToObject(telemetry, "uptime", buffer);
        long number_of_processors = sysconf(_SC_NPROCESSORS_ONLN);
        if (number_of_processors < 1) {
                syslog(LOG_ERR, "Failed to get number of processors");
                return;
        }
        int len = blobmsg_check_array(system_status[LOAD_DATA], BLOBMSG_TYPE_INT32);
        syslog(LOG_DEBUG, "Got load array with len: %d", len);
        if (len < 3) {
                syslog(LOG_ERR, "Failed to get load data");
                return;
        }
        struct blob_attr *cur;
        size_t rem;
        int i = 0;
        blobmsg_for_each_attr(cur, system_status[LOAD_DATA], rem)
        {
                loads[i++] = blobmsg_get_u32(cur);
        }
        syslog(LOG_DEBUG, "Loads: %d, number of processors: %ld", loads[0], number_of_processors);
        double cpu_usage = (loads[0] / 65536.0) * 100; // Number from docs: https://openwrt.org/docs/guide-developer/ubus/system
        snprintf(buffer, sizeof(buffer), "%.2f", cpu_usage);
        cJSON_AddStringToObject(telemetry, "cpu_usage", buffer);
        blobmsg_parse(memory_policy, __MAX_MEMORY, memory, blobmsg_data(system_status[MEMORY_DATA]), blobmsg_len(system_status[MEMORY_DATA]));
        if (memory == NULL) {
                syslog(LOG_ERR, "Failed to read memory");
                return EXIT_FAILURE;
        }
        snprintf(buffer, sizeof(buffer), "%ld", blobmsg_get_u64(memory[TOTAL_MEMORY]));
        cJSON_AddStringToObject(telemetry, "total_memory", buffer);
        snprintf(buffer, sizeof(buffer), "%ld", blobmsg_get_u64(memory[FREE_MEMORY]));
        cJSON_AddStringToObject(telemetry, "free_memory", buffer);
}

int get_telemetry(struct ubus_context *ubus_ctx, struct cJSON **telemetry)
{
        syslog(LOG_DEBUG, "Inside get_telemetry");
        if (telemetry == NULL) {
                syslog(LOG_ERR, "get_telemetry got NULL telemetry reference");
                return EXIT_FAILURE;
        }
        *telemetry = cJSON_CreateObject();
        if (*telemetry == NULL) {
                syslog(LOG_ERR, "Failed to allocate cJSON object");
                return EXIT_FAILURE;
        }
        uint32_t id;
        if (ubus_lookup_id(ubus_ctx, "system", &id) != EXIT_SUCCESS) {
                syslog(LOG_ERR, "Failed to lookup ubus id for 'system'");
                return EXIT_FAILURE;
        }
        if (ubus_invoke(ubus_ctx, id, "info", NULL, system_status_cb, *telemetry, 3000) != EXIT_SUCCESS) {
                syslog(LOG_ERR, "Failed to read system status from ubus");
                return EXIT_FAILURE;
        }
        return EXIT_SUCCESS;
}

int send_telemetry(struct ubus_context *ubus_ctx, tuya_mqtt_context_t *client)
{
        if (ubus_ctx == NULL) {
                syslog(LOG_ERR, "send_telemetry got NULL ubus context reference");
        }
        if (client == NULL) {
                syslog(LOG_ERR, "send_telemetry got NULL tuya client reference");
        }
        struct cJSON *telemetry;
        if (get_telemetry(ubus_ctx, &telemetry) != EXIT_SUCCESS) {
                syslog(LOG_ERR, "Failed to get telemetry");
                return EXIT_FAILURE;
        }
        struct cJSON *msg = cJSON_CreateObject();
        if (msg != NULL) {
                cJSON_AddItemToObject(msg, "telemetry", telemetry);
                tuyalink_thing_property_report(client, NULL, cJSON_PrintUnformatted(msg));
                cJSON_Delete(msg);
                return EXIT_SUCCESS;
        }
        cJSON_Delete(telemetry);
        return EXIT_FAILURE;
}