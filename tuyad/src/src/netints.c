#include <syslog.h>
#include <strings.h>
#include <libubox/blobmsg_json.h>
#include <libubus.h>
#include <netints.h>
#include <tuyalink_core.h>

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
        }
        if (msg == NULL) {
                syslog(LOG_ERR, "netint_status_cb got NULL message reference");
        }
        struct NetInt *net_int = (struct NetInt *)req->priv;
        struct blob_attr *netint_status[__MAX_NETINT_STATUS];
        struct blob_attr *ifa[__MAX_IFA];
        blobmsg_parse(netint_status_policy, __MAX_NETINT_STATUS, netint_status, blob_data(msg), blob_len(msg));
        if (!netint_status[NETINT_DEV]) {
                syslog(LOG_ERR, "No device name received on netint_status_cb");
                return;
        }
        if (!netint_status[IPV4_ADDRESS]) {
                syslog(LOG_ERR, "No address data received on netint_status_cb");
                return;
        }
        strncpy(net_int->name, blobmsg_get_string(netint_status[NETINT_DEV]), NETINT_NAME_LIMIT);

        size_t rem;
        struct blob_attr *cur;
        int i = 0;
        blobmsg_for_each_attr(cur, netint_status[IPV4_ADDRESS], rem)
        {

                if ((blobmsg_parse(ifa_policy, __MAX_IFA, ifa, blobmsg_data(cur), blobmsg_data_len(cur))) != EXIT_SUCCESS) {
                        syslog(LOG_ERR, "Failed to parse interface address entry (%d) on ", i);
                        continue;
                }
                strncpy(net_int->addresses[i].ip, blobmsg_get_string(ifa[IFA_ADDR]), IP_ADDR_LIMIT);
                net_int->addresses[i].mask = blobmsg_get_u32(ifa[IFA_MASK]);
                net_int->address_count = ++i;
                if (i >= ADDR_LIMIT) {
                        syslog(LOG_NOTICE, "Interface %s got more than %d addresses, some will be ignored", net_int->name, ADDR_LIMIT);
                        break;
                }
        }
}

void netdev_status_cb(struct ubus_request *req, int type, struct blob_attr *msg)
{
        struct NetInt *net_int = (struct NetInt *)req->priv;
        struct blob_attr *tb[__MAX_NETDEV];
        struct blob_attr *stats[__MAX_NETDEV_STATUS];
        struct blob_attr *statistics[__MAX_DEV_STATISTICS];
        struct blobmsg_policy device_policy[__MAX_NETDEV] = {
                [NETDEV_NAME] = {.name = net_int->name, .type = BLOBMSG_TYPE_TABLE}
        };
        blobmsg_parse(device_policy, __MAX_NETDEV, tb, blob_data(msg), blob_len(msg));
        blobmsg_parse(netdev_stats_policy, __MAX_NETDEV_STATUS, stats, blobmsg_data(tb[NETDEV_NAME]), blobmsg_len(tb[NETDEV_NAME]));
        blobmsg_parse(dev_statistics_policy, __MAX_DEV_STATISTICS, statistics, blobmsg_data(stats[STATISTICS]), blobmsg_len(stats[STATISTICS]));
        net_int->received_data = blobmsg_get_u64(statistics[RX_BYTES]);
        net_int->transmited_data = blobmsg_get_u64(statistics[TX_BYTES]);
}


int get_netint(struct ubus_context *ubus_ctx, struct blob_buf *buf, char *interface, int len)
{
        if (ubus_ctx == NULL) {
                syslog(LOG_ERR, "get_netint got NULL ubus context reference");
                return EXIT_FAILURE;
        }
        if (buf == NULL) {
                syslog(LOG_ERR, "get_netint got NULL buffer reference");
                return EXIT_FAILURE;
        }
        if (interface == NULL) {
                syslog(LOG_ERR, "get_netint got no interface name");
                return EXIT_FAILURE;
        }
        uint32_t id;
        struct NetInt netint = { 0 };
        char path[32];
        snprintf(path, sizeof(path), "network.interface.%.*s", len, interface);
        if (ubus_lookup_id(ubus_ctx, path, &id) != EXIT_SUCCESS) {
                syslog(LOG_ERR, "Failed to lookup ubus id for '%s'", path);
                return EXIT_FAILURE;
        }
        if (ubus_invoke(ubus_ctx, id, "status", NULL, netint_status_cb, &netint, 3000) != EXIT_SUCCESS) {
                syslog(LOG_ERR, "Failed to read '%s' status from ubus", path);
                return EXIT_FAILURE;
        }
        if (ubus_lookup_id(ubus_ctx, "network.device", &id) != EXIT_SUCCESS) {
                syslog(LOG_ERR, "Failed to lookup ubus id for 'network.device'");
                return EXIT_FAILURE;
        }
        if (ubus_invoke(ubus_ctx, id, "status", NULL, netdev_status_cb, &netint, 3000) != EXIT_SUCCESS) {
                syslog(LOG_ERR, "Failed to read device status from ubus");
                return EXIT_FAILURE;
        }
        struct blob_buf b = { 0 };
        blob_buf_init(&b, 0);
        blobmsg_add_string(&b, "name", netint.name);
        blobmsg_add_u32(&b, "transmited_data", netint.transmited_data);
        blobmsg_add_u32(&b, "received_data", netint.received_data);

        void *table_cookie = NULL;
        for (int i = 0; i < netint.address_count; i++) {
                table_cookie = blobmsg_open_table(&b, NULL);
                blobmsg_add_string(&b, "ip", netint.addresses[i].ip);
                blobmsg_add_u32(&b, "mask", netint.addresses[i].mask);
                blobmsg_close_table(&b, table_cookie);
        }
        memcpy(buf, &b, sizeof(*buf));
        return EXIT_SUCCESS;
}

int get_netints(struct ubus_context *ubus_ctx, struct blob_buf *buf)
{
        if (ubus_ctx == NULL) {
                syslog(LOG_ERR, "get_netints got NULL ubus context reference");
                return EXIT_FAILURE;
        }
        if (buf == NULL) {
                syslog(LOG_ERR, "get_netints got NULL buffer reference");
                return EXIT_FAILURE;
        }
        struct blob_buf b = { 0 };
        blob_buf_init(&b, 0);
        struct blob_buf netint = { 0 };
        void *array_cookie = blobmsg_open_array(&b, "network_interfaces");
        get_netint(ubus_ctx, &netint, "lan", sizeof("lan"));
        blobmsg_add_string(&b, NULL, blobmsg_format_json(netint.head, 1));
        get_netint(ubus_ctx, &netint, "wan", sizeof("wan"));
        blobmsg_add_string(&b, NULL, blobmsg_format_json(netint.head, 1));
        blobmsg_close_array(&b, array_cookie);
        memcpy(buf, &b, sizeof(*buf));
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
        struct blob_buf buf;
        if (get_netints(ubus_ctx, &buf) != EXIT_SUCCESS) {
                syslog(LOG_ERR, "Failed to get network interfaces on send_netints");
                return EXIT_FAILURE;
        }
        tuyalink_thing_property_report(client, NULL, blobmsg_format_json(buf.head, 1));
        return EXIT_SUCCESS;
}