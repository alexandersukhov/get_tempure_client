#include "cft_wifi.h"

static const char *TAG = "HTTP_CLIENT";
static const char *BEARER_TOKEN = CONFIG_ESP_DATA_TOKEN;
static const char *token_TAG = "token handler";

void wifi_init_sta(void)
{
    esp_netif_init();
    esp_event_loop_create_default();
    esp_netif_create_default_wifi_sta();

    wifi_init_config_t cfg = WIFI_INIT_CONFIG_DEFAULT();
    esp_wifi_init(&cfg);

    wifi_config_t wifi_config = {
        .sta = {
            .ssid = CONFIG_ESP_WIFI_SSID,
            .password = CONFIG_ESP_WIFI_PASSWORD,
        },
    };

    ESP_ERROR_CHECK(esp_wifi_set_mode(WIFI_MODE_STA));
    ESP_ERROR_CHECK(esp_wifi_set_config(WIFI_IF_STA, &wifi_config));
    ESP_ERROR_CHECK(esp_wifi_set_ps(WIFI_PS_NONE));
    ESP_ERROR_CHECK(esp_wifi_start());
    ESP_ERROR_CHECK(esp_wifi_connect());

    ESP_LOGI(TAG, "Wi-Fi connection initiated HOOOORAUU");
}

char *http_response_buffer = NULL;
int response_len = 0;

esp_err_t http_token_event_handler(esp_http_client_event_t *evt)
{
    switch (evt->event_id) {
        case HTTP_EVENT_ON_DATA:
            // При получении данных — добавляем в буфер
            if (evt->data_len > 0) {
                int new_len = response_len + evt->data_len;
                char *new_buffer = (char *)realloc(http_response_buffer, new_len + 1);
                if (new_buffer == NULL) {
                    ESP_LOGE(TAG, "Не удалось выделить память");
                    return ESP_FAIL;
                }
                http_response_buffer = new_buffer;
                memcpy(http_response_buffer + response_len, evt->data, evt->data_len);
                response_len = new_len;
                http_response_buffer[response_len] = '\0'; // Завершаем строку
            }
            break;

        case HTTP_EVENT_ON_FINISH:
            // Сброс при завершении (если нужно повторить запрос)
            break;

        case HTTP_EVENT_ERROR:
        case HTTP_EVENT_ON_HEADER:
        case HTTP_EVENT_HEADER_SENT:
        case HTTP_EVENT_ON_CONNECTED:
        case HTTP_EVENT_DISCONNECTED:
        case HTTP_EVENT_REDIRECT:
            break;
    }
    ESP_LOGI(token_TAG, "char buffer with response---> %s", http_response_buffer);
    return ESP_OK;
}

esp_err_t http_event_handler(esp_http_client_event_t *evt)
{
    switch (evt->event_id) {
        case HTTP_EVENT_ON_DATA:
            ESP_LOGI(TAG, "RECEIVED DATA: %.*s", (int)evt->data_len, (char*)evt->data);
            break;
        default:
            break;
    }
    return ESP_OK;
}

void sntp_notification(struct timeval *tv)
{
	static const char *logTAG = "SNTP_notificator";
  	struct tm timeinfo;
	char strftime_buf[20];
	localtime_r(&tv->tv_sec, &timeinfo);
	if (timeinfo.tm_year < (1970 - 1900)) {
	  ESP_LOGI(logTAG, "Time synchronization failed!");
	} else {
	    // Post time event
	    // eventLoopPost(RE_TIME_EVENTS, RE_TIME_SNTP_SYNC_OK, nullptr, 0, portMAX_DELAY);
	    // Log
	  strftime(strftime_buf, sizeof(strftime_buf), "%d.%m.%Y %H:%M:%S", &timeinfo);
	  ESP_LOGI(logTAG, "Time synchronization completed, current time: %s", strftime_buf);
	  };
}

void http_get_fresh_token(void) 
{
	if (http_response_buffer) {
        free(http_response_buffer);
        http_response_buffer = NULL;
    }
	
	char *researcher_data = "{\"username\": \"oleg\",\"password\": \"oleg\"}";
	
	esp_http_client_config_t researcher_config = {
        .url = "http://192.168.1.31:6100/token",
        .event_handler = http_token_event_handler,
        .method = HTTP_METHOD_POST,
    };
    
    esp_http_client_handle_t researcher = esp_http_client_init(&researcher_config);
    
    esp_http_client_set_header(researcher, "Content-Type", "application/json");
    
    esp_http_client_set_post_field(researcher, researcher_data, strlen(researcher_data));
    
    esp_err_t err = esp_http_client_perform(researcher);
    
    if (err == ESP_OK) {
        int status_code = esp_http_client_get_status_code(researcher);
        ESP_LOGI(TAG, "SUCCESSFULLY SEND, CODE: %d", status_code);
    } else {
        ESP_LOGE(TAG, "ERROR!!!!!!!!!!: %s", esp_err_to_name(err));
    }
    esp_http_client_cleanup(researcher);
}



void http_post_with_bearer_json(void)
{	
	//добавляем дату 
    char post_data[256];
    //const char *post_data = "{\"time\": \"556\",\"temperature\": \"556\",\"humidity\": \"556\"}";
    
    char auth_header[512];
    snprintf(auth_header, sizeof(auth_header), "Bearer %s", BEARER_TOKEN);
    
    //инициализация NTP севрера для синхронизации по времени  	
	esp_sntp_setoperatingmode(ESP_SNTP_OPMODE_POLL);
	esp_sntp_set_time_sync_notification_cb(sntp_notification);
	esp_sntp_setservername(0, "pool.ntp.org");
	esp_sntp_setservername(1, "time.nist.gov");
	esp_sntp_init();
	
	setenv("TZ", "MSK-3", 1);
	tzset();
	
	time_t now;
	struct tm timeinfo;
	
	//ждем синхронизацию 
	while (time(&now) < 1000000000) {
        ESP_LOGI(TAG, "Time sync awaiting...");
        vTaskDelay(pdMS_TO_TICKS(2000)); //сон 2 секунды
    }
	
	char strftime_buf[64];
	
	//пишем дату в strftime_buf
		
	localtime_r(&now, &timeinfo);
	strftime(strftime_buf, sizeof(strftime_buf), "%d.%m.%y - %H:%M:%S", &timeinfo);
	
	//-------------------------------------------------------------------------------------------------------------
	//устанавливаем тип сенсора DHT22
	dht_sensor_type_t sensor_type = DHT_TYPE_AM2301;
	//25 пин
    gpio_num_t gpio_num25 = 25;
    gpio_num_t gpio_num26 = 26;
    
	float humidity25 = 0, temperature25 = 0;
	float humidity26 = 0, temperature26 = 0;

    // читаем данные с сенсора и пишем в переменные, объявленные выше
    esp_err_t result25 = dht_read_float_data(sensor_type, gpio_num25, &humidity25, &temperature25);
    esp_err_t result26 = dht_read_float_data(sensor_type, gpio_num26, &humidity26, &temperature26);
    
    if (result25 == ESP_OK && result26 == ESP_OK)
        {
            ESP_LOGI(TAG, "Humidity25: %.2f%% Temperature25: %.2f°C", humidity25, temperature25);
            ESP_LOGI(TAG, "Humidity26: %.2f%% Temperature26: %.2f°C", humidity26, temperature26);
        }
    else
        {
            ESP_LOGE(TAG, "Failed to read sensor data: %s or %s", esp_err_to_name(result25), esp_err_to_name(result26));
        }

    vTaskDelay(pdMS_TO_TICKS(2000)); // Delay for 2 seconds
	
	
	
	//добавляем время, температуру и влажность в post_data
    snprintf(
		post_data, sizeof(post_data), 
    	"{\"time\": \"%s\",\"temperature\": \"%.2f\",\"humidity\": \"%.2f\"}", 
    	strftime_buf, (temperature25+temperature26)/2, 
    	(humidity25+humidity26)/2
    );
    
	ESP_LOGI(TAG, "post data created");
	
    esp_http_client_config_t config = {
        .url = CONFIG_ESP_DATA_URL,
        .event_handler = http_event_handler,
        .method = HTTP_METHOD_POST,
    };

	ESP_LOGI(TAG, "config created");
	
    esp_http_client_handle_t client = esp_http_client_init(&config);

	ESP_LOGI(TAG, "client created");
	
    // Устанавливаем заголовки
    esp_http_client_set_header(client, "Authorization", auth_header);
    esp_http_client_set_header(client, "Content-Type", "application/json");
	
	ESP_LOGI(TAG, "headers created");
	
    // Устанавливаем тело запроса
    esp_http_client_set_post_field(client, post_data, strlen(post_data));

	ESP_LOGI(TAG, "headers post field");

    esp_err_t err = esp_http_client_perform(client);
    
    if (err == ESP_OK) {
        int status_code = esp_http_client_get_status_code(client);
        ESP_LOGI(TAG, "SUCCESSFULLY SEND, CODE: %d", status_code);
    } else {
        ESP_LOGE(TAG, "ERROR!!!!!!!!!!: %s", esp_err_to_name(err));
    }

    esp_http_client_cleanup(client);
}