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
#include <linux/if_link.h>
#include <linux/if.h>
#include <netdb.h>
#include <syslog.h>
#include <string.h>
#include <cJSON.h>

#include "netint.h"

struct cJSON *new_netint_obj(char *name)
{
        if (name == NULL) {
                return NULL;
        }
        struct cJSON *obj = cJSON_CreateObject();
        cJSON_AddStringToObject(obj, "name", name);

        return obj;
}

int netint_set_addr(struct cJSON *netints, char *name, char *addr, char *mask)
{
        if (netints == NULL || name == NULL || addr == NULL || mask == NULL) {
                return EXIT_FAILURE;
        }
        struct cJSON *obj = cJSON_GetObjectItemCaseSensitive(netints, name);
        if (obj == NULL) {
                if ((obj = new_netint_obj(name)) == NULL) {
                        return EXIT_FAILURE;
                }
                cJSON_AddItemToObject(netints, name, obj);
        }
        cJSON_AddStringToObject(obj, "ip_address", addr);
        cJSON_AddStringToObject(obj, "mask", addr);
        return EXIT_SUCCESS;
}

int netint_set_stats(struct cJSON *netints, char *name, struct rtnl_link_stats *stats)
{
        if (netints == NULL || name == NULL || stats == NULL) {
                return EXIT_FAILURE;
        }
        struct cJSON *obj = cJSON_GetObjectItemCaseSensitive(netints, name);
        if (obj == NULL) {
                if ((obj = new_netint_obj(name)) == NULL) {
                        return EXIT_FAILURE;
                }
                cJSON_AddItemToObject(netints, name, obj);
        }
        cJSON_AddNumberToObject(obj, "received_data", stats->rx_bytes);
        cJSON_AddNumberToObject(obj, "transmited_data", stats->tx_bytes);
        return EXIT_SUCCESS;
}

struct cJSON *get_netints()
{
        struct ifaddrs *ifa;
        struct rtnl_link_stats *stats;
        if (getifaddrs(&ifa) != EXIT_SUCCESS) {
                return NULL;
        }
        struct cJSON *netints = cJSON_CreateObject();
        char addr[IP_SIZE];
        char mask[IP_SIZE];

        for (struct ifaddrs *cur_ifa = ifa; cur_ifa != NULL; cur_ifa = cur_ifa->ifa_next) {
                if (cur_ifa->ifa_addr == NULL) {
                        continue;
                }
                int family = cur_ifa->ifa_addr->sa_family;
                if (cur_ifa->ifa_flags & IFF_LOOPBACK) {
                        continue;
                }
                if (family == AF_INET) {
                        struct sockaddr_in *sa = (struct sockaddr_in *)cur_ifa->ifa_addr;
                        strncpy(addr, inet_ntoa(sa->sin_addr), IP_SIZE);
                        struct sockaddr_in *sm = (struct sockaddr_in *)cur_ifa->ifa_netmask;
                        strncpy(mask, inet_ntoa(sm->sin_addr), IP_SIZE);
                        if (netint_set_addr(netints, cur_ifa->ifa_name, addr, mask) != EXIT_SUCCESS) {
                                syslog(LOG_DEBUG, "failed to set address");
                        }
                } else if (family == AF_PACKET) {
                        if (netint_set_stats(netints, cur_ifa->ifa_name, stats) != EXIT_SUCCESS) {
                                syslog(LOG_DEBUG, "failed to set stats");
                        }
                }
        }
        freeifaddrs(ifa);
        return netints;
}

int netinst2str(struct cJSON *netints, int size, char *buffer)
{
        if (netints == NULL || !cJSON_IsObject(netints)) {
                return EXIT_FAILURE;
        }
        struct cJSON *array = cJSON_CreateArray();
        if (array == NULL) {
                return EXIT_FAILURE;
        }
        struct cJSON *netint;
        char *str;
        cJSON_ArrayForEach(netint, netints)
        {
                if ((str = cJSON_PrintUnformatted(netint)) != NULL) {
                        cJSON_AddItemToArray(array, cJSON_CreateString(str));
                        free(str);
                }

        }
        struct cJSON *obj = cJSON_CreateObject();
        if (obj == NULL) {
                return EXIT_FAILURE;
        }
        cJSON_AddItemToObject(obj, "network_interfaces", array);
        if ((str = cJSON_PrintUnformatted(obj)) != NULL) {
                strncpy(buffer, str, size);
                free(str);
        }
        cJSON_Delete(obj);
        return EXIT_SUCCESS;
}

int send_netints(tuya_mqtt_context_t *client)
{
        struct cJSON *netints = get_netints();
        if (netints == NULL) {
                syslog(LOG_ERR, "Failed to get network interfaces");
                return EXIT_FAILURE;
        }
        char msg[NETINT_BUFFER_SIZE];
        if ((netinst2str(netints, sizeof(msg), msg)) != EXIT_SUCCESS) {
                syslog(LOG_ERR, "Failed generate json with network interfaces");
                return EXIT_FAILURE;
        }
        tuyalink_thing_property_report(client, NULL, msg);
        cJSON_Delete(netints);
        return EXIT_SUCCESS;
}
