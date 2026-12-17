#include <cstdio>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "esp_heap_caps.h"
#include "esp_timer.h"
#include "esp_camera.h"
#include "camera.h"
#include "screen.h"
#include "stream.hpp"
#include "display_config.hpp"
#include "esp_memory_utils.h"

static constexpr int mode = 0;
static uint8_t* internalImage = nullptr;

static void benchmark(void* arg) {
    auto& lcd = *static_cast<Screen*>(arg);
    uint8_t* buf[2];
    spi_transaction_t tx[2]{};
    for (int i=0; i<2; ++i) {
        buf[i] = static_cast<uint8_t*>(heap_caps_malloc(DisplayConfig::BLOCK_SIZE, MALLOC_CAP_DMA | MALLOC_CAP_INTERNAL));
        ESP_ERROR_CHECK(buf[i] ? ESP_OK : ESP_ERR_NO_MEM);
        tx[i].length = DisplayConfig::BLOCK_SIZE * 8;
        tx[i].tx_buffer = buf[i];
    }
    const char* names[] = {"camera","serial","overlap"};
    printf("mode,frames,seconds,fps,get_ms,output_ms,errors,max_interval_ms,long_intervals\n");
    if constexpr (DisplayConfig::INTERNAL_MEMORY_TEST) {

        internalImage = static_cast<uint8_t*>(heap_caps_malloc(DisplayConfig::TEST_BUFFER_SIZE, MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT));

        ESP_ERROR_CHECK(internalImage ? ESP_OK : ESP_ERR_NO_MEM);
        for (int i = 0; i < DisplayConfig::TEST_BUFFER_SIZE; ++i) {
            internalImage[i] = static_cast<uint8_t>(i % DisplayConfig::BLOCK_SIZE);
        }
        ESP_LOGI("MEMORY", "Direccion: %p", 
            static_cast<void*>(internalImage));

        ESP_LOGI("MEMORY", "Memoria interna: %s",
                esp_ptr_internal(internalImage) ? "SI" : "NO");

        ESP_LOGI("MEMORY", "Memoria DRAM: %s",
                esp_ptr_in_dram(internalImage) ? "SI" : "NO");
                
        ESP_LOGI("MEMORY", "Memoria externa: %s",
            esp_ptr_external_ram(internalImage) ? "SI" : "NO");

        ESP_LOGI("MEMORY", "Tamano: %u bytes", static_cast<unsigned>(DisplayConfig::TEST_BUFFER_SIZE));

        ESP_LOGI("MEMORY", "Bloques de prueba: %d", DisplayConfig::TEST_BLOCKS);
    }
    while(true) {
        int n=0, errors=0;
        int64_t previousTimestamp = 0;
        int64_t maxInterval = 0;
        int longIntervals = 0;
        int64_t gapTimeUs[16] = {};
        int64_t gapDurationUs[16] = {};
        int64_t start=esp_timer_get_time(), get=0, out=0;
        bool warm=true;
        while (true) {
            auto a=esp_timer_get_time();
            auto fb=esp_camera_fb_get();
            auto b=esp_timer_get_time();
            if (!fb || fb->format!=PIXFORMAT_RGB565 || fb->width!=DisplayConfig::WIDTH ||
                fb->height!=DisplayConfig::HEIGHT || fb->len<DisplayConfig::WIDTH*DisplayConfig::HEIGHT*DisplayConfig::BYTES_PER_PIXEL) {
                ++errors;
                vTaskDelay(pdMS_TO_TICKS(30));
            } else {
                int64_t timestamp = static_cast<int64_t>(fb->timestamp.tv_sec) * 1000000LL + fb->timestamp.tv_usec;

                if (!warm && previousTimestamp != 0) {
                    int64_t interval = timestamp - previousTimestamp;

                    if (interval > maxInterval)
                        maxInterval = interval;

                    if (interval > 50000) {
                        if (longIntervals < 16) {
                            gapTimeUs[longIntervals] = timestamp - start;
                            gapDurationUs[longIntervals] = interval;
                        }
                        ++longIntervals;
                    }
                }

                if (!warm)
                    previousTimestamp = timestamp;
                if (mode) {
                    lcd.SetWindows(0,0,DisplayConfig::WIDTH-1,DisplayConfig::HEIGHT-1);
                    auto dev=lcd.beginPixels();
                    stream240(fb->buf,fb->width,fb->height,buf,mode,internalImage,[&](int i){
                        ESP_ERROR_CHECK(spi_device_queue_trans(dev,&tx[i],portMAX_DELAY));
                    },[&](){
                        spi_transaction_t* done=nullptr;
                        ESP_ERROR_CHECK(spi_device_get_trans_result(dev,&done,portMAX_DELAY));
                    });
                }
                ++n;
                get+=b-a;
                out+=esp_timer_get_time()-b;
            }
            if (fb) esp_camera_fb_return(fb);
            auto now=esp_timer_get_time();
            if (warm && now-start>=2000000) {
                warm=false;
                n=errors=0;
                get=out=0;
                start=now;
            } else if (!warm && now-start>=30000000) {
                double sec=(now-start)/1e6;
                printf("%s,%d,%.3f,%.2f,%.3f,%.3f,%d,%.3f,%d\n",
                        names[mode], n, sec, n/sec,
                        n ? get/1e3/n : 0.,
                        n ? out/1e3/n : 0.,
                        errors,
                        maxInterval / 1000.0,
                        longIntervals);
                for (int i = 0; i < longIntervals && i < 16; ++i) {
                    printf("GAP,%d,%.3f,%.3f\n",
                           i + 1,
                           gapTimeUs[i] / 1000000.0,
                           gapDurationUs[i] / 1000.0);
                }
                break;
            }
        }
    }
}

extern "C" void app_main() {
    ESP_ERROR_CHECK(init_camera());
    static spi_host_device_t host=HSPI_HOST;
    static Screen lcd(&host);
    if (mode != 0) {
        lcd.spiInit(13,14,15,2,12,4);
        lcd.LCDInit(Screen::DEGREE_0);
        lcd.SetBackLight(0);
    }
    ESP_ERROR_CHECK(xTaskCreatePinnedToCore(benchmark,"bench",8192,&lcd,5,nullptr,1)
                    ==pdPASS ? ESP_OK : ESP_ERR_NO_MEM);
}