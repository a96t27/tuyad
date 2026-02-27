#include <stdlib.h>
#include <sys/sysinfo.h>
#include <unistd.h>
#include <tuyalink_core.h>
#include <tuya_log.h>
#include <arpa/inet.h>
#include <sys/socket.h>
#include <netdb.h>
#include <ifaddrs.h>
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <syslog.h>
#include "telemetry.h"


int get_telemetry(struct Telemetry *telemetry)
{
        if (telemetry == NULL) {
                return EXIT_FAILURE;
        }
        struct sysinfo info;
        if (sysinfo(&info) != EXIT_SUCCESS) {
                return EXIT_FAILURE;
        }
        telemetry->free_memory = info.freeram * info.mem_unit;
        telemetry->total_memory = info.totalram * info.mem_unit;
        telemetry->uptime = info.uptime;
        double load[1];
        getloadavg(load, 1);
        long number_of_processors = sysconf(_SC_NPROCESSORS_ONLN);
        telemetry->cpu_usage = load[0] * 100 / number_of_processors;
        return EXIT_SUCCESS;
}

int telemetry2json(struct Telemetry *telemetry, struct cJSON **result)
{
        if ((telemetry == NULL) || result == NULL) {
                return EXIT_FAILURE;
        }
        cJSON *json = cJSON_CreateObject();
        if (json == NULL) {
                return EXIT_FAILURE;
        }
        *result = json;
        cJSON *telemetry_json = cJSON_CreateObject();
        if (telemetry_json == NULL) {
                return EXIT_FAILURE;
        }
        cJSON_AddItemToObject(json, "telemetry", telemetry_json);
        char buffer[32] = "";

        snprintf(buffer, sizeof(buffer), "%ld", telemetry->free_memory);
        cJSON_AddStringToObject(telemetry_json, "free_memory", buffer);

        snprintf(buffer, sizeof(buffer), "%ld", telemetry->total_memory);
        cJSON_AddStringToObject(telemetry_json, "total_memory", buffer);

        snprintf(buffer, sizeof(buffer), "%lld", telemetry->uptime);
        cJSON_AddStringToObject(telemetry_json, "uptime", buffer);

        snprintf(buffer, sizeof(buffer), "%.1f", telemetry->cpu_usage);
        cJSON_AddStringToObject(telemetry_json, "cpu_usage", buffer);

        return EXIT_SUCCESS;
}

int send_telemetry(tuya_mqtt_context_t *client)
{
        struct Telemetry telemetry;
        if (get_telemetry(&telemetry) != EXIT_SUCCESS) {
                TY_LOGE("Failed to get telemetry");
                syslog(LOG_ERR, "Failed to get telemetry");
                return EXIT_FAILURE;
        }
        struct cJSON *json = NULL;
        if (telemetry2json(&telemetry, &json) != EXIT_SUCCESS) {
                TY_LOGE("Failed to generate telemetry json");
                syslog(LOG_ERR, "Failed to generate telemetry json");
                return EXIT_FAILURE;
        }
        char *msg;
        if (json != NULL) {
                msg = cJSON_PrintUnformatted(json);
        }
        if (msg != NULL) {
                tuyalink_thing_property_report(client, NULL, msg);
                free(msg);
        }
        if (json != NULL) {
                cJSON_Delete(json);
        }
        return EXIT_SUCCESS;
}

