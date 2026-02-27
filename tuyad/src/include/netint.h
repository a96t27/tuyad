#include <linux/if_link.h>
#include <cJSON.h>

#ifndef NETINT_H
#define NETINT_H

#define NAME_SIZE 64
#define IP_SIZE 20
#define NETINT_BUFFER_SIZE 1024

struct cJSON *new_netint_obj(char *name);
int netint_set_addr(struct cJSON *netints, char *name, char *addr, char *mask);
int netint_set_stats(struct cJSON *netints, char *name, struct rtnl_link_stats *stats);
struct cJSON *get_netints();
int send_netints(tuya_mqtt_context_t *client);
int netinst2str(struct cJSON *netints, int size, char *buffer);

#endif