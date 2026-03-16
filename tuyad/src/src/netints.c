#include <syslog.h>
#include <strings.h>
#include <libubox/blobmsg_json.h>
#include <libubus.h>
#include <netints.h>
#include <tuyalink_core.h>
#include <cJSON.h>

static const struct blobmsg_policy netint_status_policy[__MAX_NETINT_STATUS] = {
        [IPV4_ADDRESS] = {.name = "ipv4-address", .type = BLOBMSG_TYPE_ARRAY},
        [NETINT_DEV] = {.name = "device", .type = BLOBMSG_TYPE_STRING},
};

static const struct blobmsg_policy ifa_policy[__MAX_IFA] = {
        [IFA_ADDR] = {.name = "address", .type = BLOBMSG_TYPE_STRING},
        [IFA_MASK] = {.name = "mask", .type = BLOBMSG_TYPE_INT32},
};

static const struct blobmsg_policy netdev_stats_policy[__MAX_NETDEV_STATUS] = {
        [STATISTICS] = {.name = "statistics", .type = BLOBMSG_TYPE_TABLE},
};

static const struct blobmsg_policy dev_statistics_policy[__MAX_DEV_STATISTICS] = {
        [RX_BYTES] = {.name = "rx_bytes", .type = BLOBMSG_TYPE_INT64},
        [TX_BYTES] = {.name = "tx_bytes", .type = BLOBMSG_TYPE_INT64},
};

void netint_status_cb(struct ubus_request *req, int type, struct blob_attr *msg)
{
        (void)type;
        if (req == NULL) {
                syslog(LOG_ERR, "netint_status_cb got NULL request reference");
                return;
        }
        if (msg == NULL) {
                syslog(LOG_ERR, "netint_status_cb got NULL message reference");
                return;
        }
        struct cJSON *netint = (struct cJSON *)req->priv;
        struct blob_attr *netint_status[__MAX_NETINT_STATUS];
        struct blob_attr *ifa[__MAX_IFA];
        blobmsg_parse(netint_status_policy, __MAX_NETINT_STATUS, netint_status, blob_data(msg), blob_len(msg));
        if (netint_status[NETINT_DEV] == NULL) {
                syslog(LOG_ERR, "No device name received on netint_status_cb");
                return;
        }
        if (netint_status[IPV4_ADDRESS] == NULL) {
                syslog(LOG_ERR, "No address data received on netint_status_cb");
                return;
        }
        cJSON_AddStringToObject(netint, "name", blobmsg_get_string(netint_status[NETINT_DEV]));

        size_t rem;
        struct blob_attr *cur;
        struct cJSON *addresses = cJSON_CreateArray();
        if (addresses == NULL) {
                syslog(LOG_ERR, "Failed to allocate memory for IP addresses");
                return EXIT_FAILURE;
        }
        struct cJSON *address = NULL;
        blobmsg_for_each_attr(cur, netint_status[IPV4_ADDRESS], rem)
        {
                address = cJSON_CreateObject();
                if (address == NULL) {
                        syslog(LOG_ERR, "Failed to allocate memory for IP address");
                        break;
                }
                if ((blobmsg_parse(ifa_policy, __MAX_IFA, ifa, blobmsg_data(cur), blobmsg_data_len(cur))) != EXIT_SUCCESS) {
                        syslog(LOG_ERR, "Failed to parse interface address entry");
                        continue;
                }
                cJSON_AddStringToObject(address, "ip", blobmsg_get_string(ifa[IFA_ADDR]));
                cJSON_AddNumberToObject(address, "mask", blobmsg_get_u32(ifa[IFA_MASK]));
                cJSON_AddItemToArray(addresses, address);
        }
        cJSON_AddItemToObject(netint, "addresses", addresses);
}


void netdev_status_cb(struct ubus_request *req, int type, struct blob_attr *msg)
{
        (void)type;
        if (req == NULL) {
                syslog(LOG_ERR, "netint_status_cb got NULL request reference");
                return;
        }
        if (msg == NULL) {
                syslog(LOG_ERR, "netint_status_cb got NULL message reference");
                return;
        }
        struct cJSON *netint = (struct cJSON *)req->priv;
        char *name = cJSON_GetStringValue(cJSON_GetObjectItemCaseSensitive(netint, "name"));
        if (name == NULL) {
                return;
        }
        struct blob_attr *tb[__MAX_NETDEV];
        struct blob_attr *stats[__MAX_NETDEV_STATUS];
        struct blob_attr *statistics[__MAX_DEV_STATISTICS];
        struct blobmsg_policy device_policy[__MAX_NETDEV] = {
                [NETDEV_NAME] = {.name = name, .type = BLOBMSG_TYPE_TABLE}
        };
        blobmsg_parse(device_policy, __MAX_NETDEV, tb, blob_data(msg), blob_len(msg));
        blobmsg_parse(netdev_stats_policy, __MAX_NETDEV_STATUS, stats, blobmsg_data(tb[NETDEV_NAME]), blobmsg_len(tb[NETDEV_NAME]));
        blobmsg_parse(dev_statistics_policy, __MAX_DEV_STATISTICS, statistics, blobmsg_data(stats[STATISTICS]), blobmsg_len(stats[STATISTICS]));
        char buffer[32];
        snprintf(buffer, sizeof(buffer), "%lu", blobmsg_get_u64(statistics[RX_BYTES]));
        cJSON_AddStringToObject(netint, "received_bytes", buffer);
        snprintf(buffer, sizeof(buffer), "%lu", blobmsg_get_u64(statistics[TX_BYTES]));
        cJSON_AddStringToObject(netint, "transmited_data", buffer);
}

int get_netint(struct ubus_context *ubus_ctx, struct cJSON *netint, char *interface, int len)
{
        if (ubus_ctx == NULL) {
                syslog(LOG_ERR, "get_netint got NULL ubus context reference");
                return EXIT_FAILURE;
        }
        if (netint == NULL) {
                syslog(LOG_ERR, "get_netint got NULL cjson reference");
                return EXIT_FAILURE;
        }
        if (interface == NULL || len < 1) {
                syslog(LOG_ERR, "get_netint got no interface name");
                return EXIT_FAILURE;
        }
        uint32_t id;
        char path[32];
        snprintf(path, sizeof(path), "network.interface.%.*s", len, interface);
        if (ubus_lookup_id(ubus_ctx, path, &id) != EXIT_SUCCESS) {
                syslog(LOG_ERR, "Failed to lookup ubus id for '%s'", path);
                return EXIT_FAILURE;
        }
        if (ubus_invoke(ubus_ctx, id, "status", NULL, netint_status_cb, netint, 3000) != EXIT_SUCCESS) {
                syslog(LOG_ERR, "Failed to read '%s' status from ubus", path);
                return EXIT_FAILURE;
        }
        if (ubus_lookup_id(ubus_ctx, "network.device", &id) != EXIT_SUCCESS) {
                syslog(LOG_ERR, "Failed to lookup ubus id for 'network.device'");
                return EXIT_FAILURE;
        }
        if (ubus_invoke(ubus_ctx, id, "status", NULL, netdev_status_cb, netint, 3000) != EXIT_SUCCESS) {
                syslog(LOG_ERR, "Failed to read device status from ubus");
                return EXIT_FAILURE;
        }
        return EXIT_SUCCESS;
}

int get_netints(struct ubus_context *ubus_ctx, struct cJSON *netints)
{
        if (ubus_ctx == NULL) {
                syslog(LOG_ERR, "get_netints got NULL ubus context reference");
                return EXIT_FAILURE;
        }
        if (netints == NULL) {
                syslog(LOG_ERR, "get_netints got NULL array reference");
                return EXIT_FAILURE;
        }
        struct cJSON *netint = cJSON_CreateObject();
        get_netint(ubus_ctx, netint, "lan", sizeof("lan"));
        char *netint_str = cJSON_PrintUnformatted(netint);
        cJSON_AddItemToArray(netints, cJSON_CreateString(netint_str));
        free(netint_str);
        cJSON_Delete(netint);

        netint = cJSON_CreateObject();
        get_netint(ubus_ctx, netint, "wan", sizeof("wan"));
        netint_str = cJSON_PrintUnformatted(netint);
        cJSON_AddItemToArray(netints, cJSON_CreateString(netint_str));
        free(netint_str);
        cJSON_Delete(netint);
        return EXIT_SUCCESS;
}

int send_netints(struct ubus_context *ubus_ctx, tuya_mqtt_context_t *client)
{
        if (ubus_ctx == NULL) {
                syslog(LOG_ERR, "send_netints got NULL ubus context reference");
                return EXIT_FAILURE;
        }
        if (client == NULL) {
                syslog(LOG_ERR, "send_netints got NULL client reference");
                return EXIT_FAILURE;
        }
        struct cJSON *netints = cJSON_CreateArray();
        if (netints == NULL) {
                syslog(LOG_ERR, "send_netints failed to allocate netints");
                return EXIT_FAILURE;
        }
        if (get_netints(ubus_ctx, netints) != EXIT_SUCCESS) {
                syslog(LOG_ERR, "Failed to get network interfaces on send_netints");
                return EXIT_FAILURE;
        }
        struct cJSON *msg = cJSON_CreateObject();
        if (msg == NULL) {
                syslog(LOG_ERR, "Failed to allocate message on send_netints");
                return EXIT_FAILURE;
        }
        cJSON_AddItemToObject(msg, "network_interfaces", netints);
        char *msg_str = cJSON_PrintUnformatted(msg);
        tuyalink_thing_property_report(client, NULL, msg_str);
        free(msg_str);
        cJSON_Delete(msg);
        return EXIT_SUCCESS;
}