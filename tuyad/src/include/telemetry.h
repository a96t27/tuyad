#ifndef TELEMETRY_H
#define TELEMETRY_H

#define TELEMETRY_SEND_RATE 60

struct Telemetry {
        long free_memory;
        long total_memory;
        float cpu_usage;
        long long uptime;
};

int get_telemetry(struct Telemetry *telemetry);
int telemetry2json(struct Telemetry *telemetry, struct cJSON **result);
int send_telemetry(tuya_mqtt_context_t *client);

#endif