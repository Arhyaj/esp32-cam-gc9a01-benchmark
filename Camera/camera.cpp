#include "camera.h"
#include "esp_camera.h"
#include "esp_log.h"

esp_err_t init_camera() {
    camera_config_t config{};
    config.pin_pwdn = PWDN_GPIO_NUM;
    config.pin_reset = RESET_GPIO_NUM;
    config.pin_xclk = XCLK_GPIO_NUM;
    config.pin_sccb_sda = SIOD_GPIO_NUM; // If pin_sccb_sda is -1, sccb will use the already initialized i2c port specified by `sccb_i2c_port`.
    config.pin_sccb_scl = SIOC_GPIO_NUM;
    config.sccb_i2c_port = 0;

    config.pin_d7 = Y9_GPIO_NUM;
    config.pin_d6 = Y8_GPIO_NUM;
    config.pin_d5 = Y7_GPIO_NUM;
    config.pin_d4 = Y6_GPIO_NUM;
    config.pin_d3 = Y5_GPIO_NUM;
    config.pin_d2 = Y4_GPIO_NUM;
    config.pin_d1 = Y3_GPIO_NUM;
    config.pin_d0 = Y2_GPIO_NUM;
    config.pin_vsync = VSYNC_GPIO_NUM;
    config.pin_href = HREF_GPIO_NUM;
    config.pin_pclk = PCLK_GPIO_NUM;

    config.xclk_freq_hz = 13500000;
    config.ledc_timer = LEDC_TIMER_0;
    config.ledc_channel = LEDC_CHANNEL_0;
    config.pixel_format = PIXFORMAT_RGB565; 
    config.frame_size = FRAMESIZE_240X240;
    
    config.fb_location = CAMERA_FB_IN_PSRAM;
    config.jpeg_quality = 12; 
    config.fb_count = 2; 
    config.grab_mode = CAMERA_GRAB_WHEN_EMPTY;
    
    esp_err_t ret = esp_camera_init(&config);
    if (ESP_OK == ret) {
        ESP_LOGI("CAMERA", "Camera initialized successfully");
        sensor_t *s = esp_camera_sensor_get();
        if (!s) return ESP_FAIL;
        ESP_LOGI("CAMERA", "Sensor %s (PID 0x%04X)",
                 s->id.PID == OV3660_PID ? "OV3660" :
                 s->id.PID == OV2640_PID ? "OV2640" : "otro", unsigned(s->id.PID));
        if (s->id.PID == OV2640_PID) {

            const int CLKRC_REG = 0x111;
            const int CLKRC_MASK = 0x3F;

            int previous = s->get_reg(s, CLKRC_REG, 0xFF);

            ESP_LOGI("CAMERA", "CLKRC anterior: 0x%02X",
                    previous);

            int result = s->set_reg(s, CLKRC_REG,
                                    CLKRC_MASK, 0);

            if (result != 0) {
                ESP_LOGE("CAMERA", "Error modificando CLKRC");
                return ESP_FAIL;
            }

            int current = s->get_reg(s, CLKRC_REG, 0xFF);

            ESP_LOGI("CAMERA", "CLKRC nuevo: 0x%02X",
                    current);
        }
        if (s->id.PID == OV3660_PID) {
            s->set_vflip(s, 1);  
            s->set_hmirror(s, 1);   
            s->set_brightness(s, 1);   
            s->set_saturation(s, -2);  
        }
    }
    return ret;
}
