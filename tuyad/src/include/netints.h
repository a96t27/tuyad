#include <libubox/blobmsg_json.h>
#include <libubus.h>
#include <tuyalink_core.h>

#ifndef NETINTS_H
#define NETINTS_H
#define NETINT_NAME_LIMIT 32
#define IP_ADDR_LIMIT 16
#define ADDR_LIMIT 5


enum {
        NETDEV_NAME,
        __MAX_NETDEV
};

enum {
        STATISTICS,
        __MAX_NETDEV_STATUS
};

enum {
        RX_BYTES,
        TX_BYTES,
        __MAX_DEV_STATISTICS,
};

enum {
        IPV4_ADDRESS,
        NETINT_DEV,
        __MAX_NETINT_STATUS
};

enum {
        IFA_ADDR,
        IFA_MASK,
        __MAX_IFA
};

int send_netints(struct ubus_context *ubus_ctx, tuya_mqtt_context_t *client);
void netint_status_cb(struct ubus_request *req, int type, struct blob_attr *msg);
void netdev_status_cb(struct ubus_request *req, int type, struct blob_attr *msg);
int get_netint(struct ubus_context *ubus_ctx, struct blob_buf *buf, char *interface, int len);
int get_netints(struct ubus_context *ubus_ctx, struct blob_buf *buf);
int send_netints(struct ubus_context *ubus_ctx, tuya_mqtt_context_t *client);

struct NetAddr {
        char ip[IP_ADDR_LIMIT];
        uint32_t mask;
};

struct NetInt {
        char name[NETINT_NAME_LIMIT];
        struct NetAddr addresses[ADDR_LIMIT];
        int address_count;
        uint32_t received_data;
        uint32_t transmited_data;
};

#endif