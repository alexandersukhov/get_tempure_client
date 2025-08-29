#ifndef MAIN_WIFI_H_
#define MAIN_WIFI_H_

#include <string.h>
#include <time.h>
#include <stdlib.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "freertos/event_groups.h"
#include "driver/gpio.h"
#include "esp_system.h"
#include "esp_log.h"
#include "esp_event.h"
#include "esp_wifi.h"
#include "esp_netif.h"
#include "nvs_flash.h"
#include "esp_log.h"
#include "esp_http_client.h"
#include "dht.h"

#include "lwip/err.h"
#include "lwip/sys.h"

#include "esp_sntp.h"

void wifi_init_sta(void);
void http_post_with_bearer_json(void);
void http_get_fresh_token(void);

#endif /* MAIN_WIFI_H_ */