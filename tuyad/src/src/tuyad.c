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
#include <ctype.h>
#include <tuya_methods.h>
#include <libubox/blobmsg_json.h>
#include <libubus.h>
#include <telemetry.h>
#include <netints.h>
#include <uci.h>


#define ARG_SIZE 50
#define TELEMETRY_SEND_RATE 12

static int running = 1;

void sig_handler(int sigint);
static error_t parse_opt(int key, char *arg, struct argp_state *state);
void main_loop(tuya_mqtt_context_t *client, struct ubus_context *ubus_ctx);
int is_empty(int size, char *str);

struct arguments {
        char deviceId[ARG_SIZE];
        char deviceSecret[ARG_SIZE];
        char productId[ARG_SIZE];
        int daemon;
};

static char doc[] = "Tuyad - a daemon that communicates with the Tuya cloud";

static char args_doc[] = "";

static struct argp_option options[] = {
        {"daemon", 'd', 0, 0, "Run as daemon", 0},
        {"product-id", 'p', "PRODUCT_ID", 0, "Pass the product id.", 0},
        {"device-id", 'i', "DEVICE_ID", 0, "Pass the device id.", 0},
        {"secret", 's', "DEVICE_SECRET", 0, "Pass the device secret.", 0},
        {0}
};

static struct argp argp = { options, parse_opt, args_doc, doc, NULL, NULL, NULL };


int main(int argc, char **argv)
{
        setlogmask(LOG_UPTO(LOG_DEBUG));
        signal(SIGINT, sig_handler);
        signal(SIGTERM, sig_handler);
        signal(SIGQUIT, sig_handler);
        signal(SIGABRT, SIG_IGN);
        signal(SIGILL, SIG_IGN);
        signal(SIGFPE, SIG_IGN);
        signal(SIGHUP, SIG_IGN);
        signal(SIGIO, SIG_IGN);
        signal(SIGUSR1, SIG_IGN);
        signal(SIGUSR2, SIG_IGN);

        log_set_quiet(1);

        openlog("tuyad", LOG_CONS | LOG_PID | LOG_NDELAY | LOG_PERROR, LOG_USER);


        struct arguments arguments = {
                .daemon = 0,
                .deviceId = "",
                .deviceSecret = "",
                .productId = "",
        };
        argp_parse(&argp, argc, argv, 0, 0, &arguments);

        if (strncmp(arguments.deviceId, "", ARG_SIZE) == 0 || strncmp(arguments.deviceSecret, "", ARG_SIZE == 0)) {
                syslog(LOG_CRIT, "Failed to start, device ID and/or secret are not specified");
                argp_usage(NULL);
                goto err_no_init;
        }

        if (arguments.daemon) {
                if (daemon(0, 0) != EXIT_SUCCESS) {
                        syslog(LOG_CRIT, "Unable to start the daemon process");
                        goto err_no_init;
                }
        }

        syslog(LOG_INFO, "Starting tuyad with pid: %d", getpid());

        struct ubus_context *ubus_ctx;
        ubus_ctx = ubus_connect(NULL);
        if (ubus_ctx == NULL) {
                syslog(LOG_CRIT, "Failed to connect to ubus");
                goto err_no_ubus;

        }

        tuya_mqtt_context_t client_instance;
        int ret = 0;
        if ((ret = init_connection(&client_instance, arguments.deviceId, arguments.deviceSecret)) != OPRT_OK) {
                syslog(LOG_CRIT, "Failed to initiate the connection with tuya cloud");
                goto err_no_init;
        }
        syslog(LOG_INFO, "Initiated the connection with tuya cloud");

        if ((ret = tuya_mqtt_connect(&client_instance)) != OPRT_OK) {
                syslog(LOG_CRIT, "Failed to connect with tuya cloud");
                goto err_no_con;
        }
        syslog(LOG_INFO, "Connected with tuya cloud");

        main_loop(&client_instance, ubus_ctx);

        tuya_mqtt_disconnect(&client_instance);
        syslog(LOG_DEBUG, "Tuyad disconnected");
err_no_con:
        tuya_mqtt_deinit(&client_instance);
        syslog(LOG_DEBUG, "Tuyad deinitiated");
err_no_init:
        ubus_free(ubus_ctx);
        syslog(LOG_DEBUG, "Freed ubus context");
err_no_ubus:
        syslog(LOG_INFO, "Tuyad process finished");
        closelog();
        return ret;
}

int is_empty(int size, char *str)
{
        for (int i = 0; i < size && str[i] != '\0'; i++) {
                if (!isspace(str[i])) {
                        return 0;
                }
        }
        return 1;
}

void main_loop(tuya_mqtt_context_t *client, struct ubus_context *ubus_ctx)
{
        long last_sent = 0;
        time_t cur_time;

        while (running) {
                time(&cur_time);
                tuya_mqtt_loop(client);
                if (cur_time - last_sent > TELEMETRY_SEND_RATE) {
                        syslog(LOG_INFO, "Trying to send telemetry from tuyad");
                        send_telemetry(ubus_ctx, client);
                        send_netints(ubus_ctx, client);
                        syslog(LOG_INFO, "Sent telemetry from tuyad");
                        last_sent = cur_time;
                }
        }
}

static error_t parse_opt(int key, char *arg, struct argp_state *state)
{
        struct arguments *arguments = state->input;
        switch (key) {
        case 'd':
                arguments->daemon = 1;
                break;
        case 'i':
                if (is_empty(ARG_SIZE, arg)) {
                        return ARGP_ERR_UNKNOWN;
                }
                strncpy(arguments->deviceId, arg, ARG_SIZE);
                break;
        case 'p':
                if (is_empty(ARG_SIZE, arg)) {
                        return ARGP_ERR_UNKNOWN;
                }
                strncpy(arguments->productId, arg, ARG_SIZE);
                break;
        case 's':
                if (is_empty(ARG_SIZE, arg)) {
                        return ARGP_ERR_UNKNOWN;
                }
                strncpy(arguments->deviceSecret, arg, ARG_SIZE);
                break;
        case ARGP_KEY_ARG:
                if (state->arg_num > 0)
                        argp_usage(state);
                break;
        case ARGP_KEY_END:
                if (state->arg_num > 0)
                        argp_usage(state);
                break;
        default:
                return ARGP_ERR_UNKNOWN;
                break;
        }
        return 0;
}


void sig_handler(int sigint)
{
        syslog(LOG_DEBUG, "Catched signal %d", sigint);
        running = 0;
}