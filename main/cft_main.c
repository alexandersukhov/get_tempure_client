#include "cft_main.h"

void app_main(void)
{
    esp_err_t ret = nvs_flash_init();
    if (ret == ESP_ERR_NVS_NEW_VERSION_FOUND) {
        nvs_flash_erase();
        nvs_flash_init();
    }

    wifi_init_sta();
    
    //vTaskDelay(5000 / portTICK_PERIOD_MS);
    
    
    while(1) {
		vTaskDelay(3000 / portTICK_PERIOD_MS);
		http_post_with_bearer_json();
		//http_get_fresh_token();
		vTaskDelay(300000 / portTICK_PERIOD_MS); // каждые 5 минут
		//vTaskDelay(60000 / portTICK_PERIOD_MS); // каждые 60 секунд
	}
   
    
    
}
