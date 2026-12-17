#include <screen.h>
//#include "esp_rom_sys.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "display_config.hpp"

void Screen::spiInit(uint8_t GPIO_MOSI,uint8_t GPIO_SCLK,
	uint8_t _GPIO_CS, uint8_t _GPIO_DC, uint8_t GPIO_RST, uint8_t _GPIO_BL)
{
	esp_err_t ret;
	GPIO_DC = (gpio_num_t)_GPIO_DC;
	GPIO_BL	= (gpio_num_t)_GPIO_BL;

	ESP_LOGI(TAG, "GPIO_CS=%d", _GPIO_CS);
	if (_GPIO_CS >= 0)
	{
		gpio_reset_pin((gpio_num_t)_GPIO_CS);
		gpio_set_direction((gpio_num_t)_GPIO_CS, GPIO_MODE_OUTPUT);
		gpio_set_level((gpio_num_t)_GPIO_CS, 0);
	}

	ESP_LOGI(TAG, "GPIO_DC=%d", GPIO_DC);
	if (GPIO_DC >= 0)
	{
		gpio_reset_pin(GPIO_DC);
		gpio_set_direction(GPIO_DC, GPIO_MODE_OUTPUT);
		gpio_set_level(GPIO_DC, 0);
	}

	ESP_LOGI(TAG, "GPIO_RST=%d", GPIO_RST);
	if (GPIO_RST >= 0)
	{
		gpio_reset_pin((gpio_num_t)GPIO_RST);
		gpio_set_direction((gpio_num_t)GPIO_RST, GPIO_MODE_OUTPUT);
		gpio_set_level((gpio_num_t)GPIO_RST, 1);
		vTaskDelay(pdMS_TO_TICKS(100));
		gpio_set_level((gpio_num_t)GPIO_RST, 0);
		vTaskDelay(pdMS_TO_TICKS(100));
		gpio_set_level((gpio_num_t)GPIO_RST, 1);
		vTaskDelay(pdMS_TO_TICKS(100));
	}

	ESP_LOGI(TAG, "GPIO_BL=%d", GPIO_BL);
	if (GPIO_BL >= 0)
	{
		// gpio_pad_select_gpio(GPIO_BL);
		gpio_reset_pin(GPIO_BL);
		gpio_set_direction(GPIO_BL, GPIO_MODE_OUTPUT);
		gpio_set_level(GPIO_BL, 0);
	}
	
	ESP_LOGI(TAG, "GPIO_MOSI=%d", GPIO_MOSI);
	ESP_LOGI(TAG, "GPIO_SCLK=%d", GPIO_SCLK);
	spi_bus_config_t buscfg = {
		.mosi_io_num = GPIO_MOSI,
		.miso_io_num = -1,
		.sclk_io_num = GPIO_SCLK,
		.quadwp_io_num = -1,
		.quadhd_io_num = -1,
		.max_transfer_sz =DisplayConfig::BLOCK_SIZE,
		.isr_cpu_id = ESP_INTR_CPU_AFFINITY_1
	};

	ret = spi_bus_initialize(*spiHost, &buscfg, SPI_DMA_CH_AUTO);
	ESP_LOGD(TAG, "spi_bus_initialize=%d", ret);
	assert(ret == ESP_OK);

	spi_device_interface_config_t devcfg;
	memset(&devcfg, 0, sizeof(devcfg));
	
	devcfg.clock_speed_hz = SPI_MASTER_FREQ_40M; 
	devcfg.mode = 3;                               
	devcfg.queue_size = 7;
	devcfg.flags = SPI_DEVICE_NO_DUMMY;
	devcfg.post_cb = post_cb;

	if (_GPIO_CS >= 0)
	{
		devcfg.spics_io_num = _GPIO_CS;
	}
	else
	{
		devcfg.spics_io_num = -1;
	}

	ret = spi_bus_add_device(*spiHost, &devcfg, &spiHandle);
	ESP_LOGD(TAG, "spi_bus_add_device=%d", ret);
	assert(ret == ESP_OK);
	

}

bool Screen::spiWrite(uint8_t *_data, size_t DataLength)
{
	spi_transaction_t t;
	esp_err_t ret;

	if(_data != NULL)
	{
		memset(&t, 0, sizeof(spi_transaction_t));
		t.length = DataLength * 8;
		t.tx_buffer = _data;
		t.user = this;
	}


	ret = spi_device_transmit(spiHandle, &t);
	
	if(ret != ESP_OK)
	{
		ESP_LOGE(TAG, "spi_device_transmit failed: %d", ret);
	}

	assert(ret == ESP_OK);
	return true;
}

void Screen::DCPin(bool _status){
	_status ? gpio_set_level(GPIO_DC, 1) : gpio_set_level(GPIO_DC, 0);
}

bool Screen::WriteCommand(uint8_t _reg)
{
    DCPin(false);
    return spiWrite(&_reg, 1);
    
}

bool Screen::WriteData(uint8_t* _data, uint32_t _len)
{
    DCPin(true);
	return spiWrite(_data, _len);
}

bool Screen::WriteDataByte(uint8_t Data)
{
	return WriteData(&Data, 1);
}

bool Screen::WriteDataWord(uint16_t Data)
{
	uint8_t buff[2];
	buff[0] = Data >> 8 & 0xFF;
	buff[1] = Data & 0xFF;
    return WriteData(buff, 2);
}

void Screen::InitReg(Orientation_t _orientation)
{
	WriteCommand(0xEF);
	WriteCommand(0xEB);
	WriteDataByte(0x14);

  	WriteCommand(0xFE);
	WriteCommand(0xEF);

	WriteCommand(0xEB);
	WriteDataByte(0x14);

	WriteCommand(0x84);
	WriteDataByte(0x40);

	WriteCommand(0x85);
	WriteDataByte(0xFF);

	WriteCommand(0x86);
	WriteDataByte(0xFF);

	WriteCommand(0x87);
	WriteDataByte(0xFF);

	WriteCommand(0x88);
	WriteDataByte(0x0A);

	WriteCommand(0x89);
	WriteDataByte(0x21);

	WriteCommand(0x8A);
	WriteDataByte(0x00);

	WriteCommand(0x8B);
	WriteDataByte(0x80);

	WriteCommand(0x8C);
	WriteDataByte(0x01);

	WriteCommand(0x8D);
	WriteDataByte(0x01);

	WriteCommand(0x8E);
	WriteDataByte(0xFF);

	WriteCommand(0x8F);
	WriteDataByte(0xFF);


	WriteCommand(0xB6);
	WriteDataByte(0x00);
	WriteDataByte(0x20);

	WriteCommand(0x36);
	switch (_orientation)
	    {
	        case DEGREE_0:
	        	WriteDataByte(0x08);
	            break;
	        case DEGREE_90:
	        	WriteDataByte(0x28);
	            break;
	        case DEGREE_180:
	        	WriteDataByte(0x48);
	            break;
	        case DEGREE_270:
	        	WriteDataByte(0x88);
	            break;
	    }
	//LCD_1IN28_SendData_8Bit(0x08);//Set as vertical screen

	WriteCommand(0x3A);
	switch (colorMode)
	    {
	        case BIT_12:
	        	WriteDataByte(0x03);
	            break;
	        case BIT_16:
	        	WriteDataByte(0x05);
	            break;
	        case BIT_18:
	        	WriteDataByte(0x06);
	            break;
	    }
	//LCD_1IN28_SendData_8Bit(0x05);


	WriteCommand(0x90);
	WriteDataByte(0x08);
	WriteDataByte(0x08);
	WriteDataByte(0x08);
	WriteDataByte(0x08);

	WriteCommand(0xBD);
	WriteDataByte(0x06);

	WriteCommand(0xBC);
	WriteDataByte(0x00);

	WriteCommand(0xFF);
	WriteDataByte(0x60);
	WriteDataByte(0x01);
	WriteDataByte(0x04);

	WriteCommand(0xC3);
	WriteDataByte(0x13);
	WriteCommand(0xC4);
	WriteDataByte(0x13);

	WriteCommand(0xC9);
	WriteDataByte(0x22);

	WriteCommand(0xBE);
	WriteDataByte(0x11);

	WriteCommand(0xE1);
	WriteDataByte(0x10);
	WriteDataByte(0x0E);	
	WriteCommand(0xDF);
	WriteDataByte(0x21);
	WriteDataByte(0x0c);
	WriteDataByte(0x02);

	WriteCommand(0xF0);
	WriteDataByte(0x45);
	WriteDataByte(0x09);
	WriteDataByte(0x08);
	WriteDataByte(0x08);
	WriteDataByte(0x26);
 	WriteDataByte(0x2A);

 	WriteCommand(0xF1);
 	WriteDataByte(0x43);
 	WriteDataByte(0x70);
 	WriteDataByte(0x72);
 	WriteDataByte(0x36);
 	WriteDataByte(0x37);
 	WriteDataByte(0x6F);


 	WriteCommand(0xF2);
 	WriteDataByte(0x45);
 	WriteDataByte(0x09);
 	WriteDataByte(0x08);
 	WriteDataByte(0x08);
 	WriteDataByte(0x26);
 	WriteDataByte(0x2A);

 	WriteCommand(0xF3);
 	WriteDataByte(0x43);
 	WriteDataByte(0x70);
 	WriteDataByte(0x72);
 	WriteDataByte(0x36);
 	WriteDataByte(0x37);
 	WriteDataByte(0x6F);

	WriteCommand(0xED);
	WriteDataByte(0x1B);
	WriteDataByte(0x0B);
	WriteCommand(0xAE);
	WriteDataByte(0x77);

	WriteCommand(0xCD);
	WriteDataByte(0x63);


	WriteCommand(0x70);
	WriteDataByte(0x07);
	WriteDataByte(0x07);
	WriteDataByte(0x04);
	WriteDataByte(0x0E);
	WriteDataByte(0x0F);
	WriteDataByte(0x09);
	WriteDataByte(0x07);
	WriteDataByte(0x08);
	WriteDataByte(0x03);

	WriteCommand(0xE8);
	WriteDataByte(0x34);

	WriteCommand(0x62);
	WriteDataByte(0x18);
	WriteDataByte(0x0D);
	WriteDataByte(0x71);
	WriteDataByte(0xED);
	WriteDataByte(0x70);
	WriteDataByte(0x70);
	WriteDataByte(0x18);
	WriteDataByte(0x0F);
	WriteDataByte(0x71);
	WriteDataByte(0xEF);
	WriteDataByte(0x70);
	WriteDataByte(0x70);
	WriteCommand(0x63);
	WriteDataByte(0x18);
	WriteDataByte(0x11);
	WriteDataByte(0x71);
	WriteDataByte(0xF1);
	WriteDataByte(0x70);
	WriteDataByte(0x70);
	WriteDataByte(0x18);
	WriteDataByte(0x13);
	WriteDataByte(0x71);
	WriteDataByte(0xF3);
	WriteDataByte(0x70);
	WriteDataByte(0x70);

	WriteCommand(0x64);
	WriteDataByte(0x28);
	WriteDataByte(0x29);
	WriteDataByte(0xF1);
	WriteDataByte(0x01);
	WriteDataByte(0xF1);
	WriteDataByte(0x00);
	WriteDataByte(0x07);
	WriteCommand(0x66);
	WriteDataByte(0x3C);
	WriteDataByte(0x00);
	WriteDataByte(0xCD);
	WriteDataByte(0x67);
	WriteDataByte(0x45);
	WriteDataByte(0x45);
	WriteDataByte(0x10);
	WriteDataByte(0x00);
	WriteDataByte(0x00);
	WriteDataByte(0x00);

	WriteCommand(0x67);
	WriteDataByte(0x00);
	WriteDataByte(0x3C);
	WriteDataByte(0x00);
	WriteDataByte(0x00);
	WriteDataByte(0x00);
	WriteDataByte(0x01);
	WriteDataByte(0x54);
	WriteDataByte(0x10);
	WriteDataByte(0x32);
	WriteDataByte(0x98);

	WriteCommand(0x74);
	WriteDataByte(0x10);
	WriteDataByte(0x85);
	WriteDataByte(0x80);
	WriteDataByte(0x00);
	WriteDataByte(0x00);
	WriteDataByte(0x4E);
	WriteDataByte(0x00);
    WriteCommand(0x98);
	WriteDataByte(0x3e);
	WriteDataByte(0x07);

	WriteCommand(0x35);
	WriteCommand(0x21);

	WriteCommand(0x11);
	//HAL_Delay(120);
	WriteCommand(0x29);
	//HAL_Delay(20);

}

void Screen::LCDInit(Orientation_t _orientation)
{

    //Hardware reset
    //Reset();

    //Set the initialization register
	LCD_H = LCD_1IN28_HEIGHT;
	LCD_W = LCD_1IN28_WIDTH;
    InitReg(_orientation);
}

void Screen::InitDma(uint8_t Nrows, uint8_t Nbuffers){
	// Allocate DMA buffer ONCE
	rows=Nrows;
	buf_size = LCD_H * rows * 2;
	
	
    if (!dma_buf1) {

        dma_buf1 = (uint8_t*)heap_caps_malloc(
            buf_size,
            MALLOC_CAP_DMA
        );

        if (!dma_buf1) {
            ESP_LOGE(TAG, "DMA alloc failed");
            vTaskDelete(NULL);
            return;
        }
    }
}

void Screen::SetWindows(uint16_t Xstart, uint16_t Ystart, uint16_t Xend, uint16_t Yend)
{
    WriteCommand(0x2A);
    WriteDataByte(0x00);
    WriteDataByte(Xstart);
	WriteDataByte(0x00);
    WriteDataByte(Xend);

    //set the Y coordinates
    WriteCommand(0x2B);
    WriteDataByte(0x00);
	WriteDataByte(Ystart);
	WriteDataByte(0x00);
    WriteDataByte(Yend);
}

void Screen::Clear(uint16_t Color)
{
    uint32_t screenSize = LCD_1IN28_HEIGHT * LCD_1IN28_WIDTH;

    const uint32_t rowsPerBuffer = 8;
    const uint32_t bufferSize =
        LCD_1IN28_WIDTH * rowsPerBuffer * 2;

    uint8_t *buffer = (uint8_t*)heap_caps_malloc(

        bufferSize,
        MALLOC_CAP_DMA
    );

    if (!buffer) {
        ESP_LOGE(TAG, "DMA buffer alloc failed!");
        return;
    }

    // Fill buffer
    for (uint32_t i = 0; i < bufferSize; i += 2) {
        buffer[i]     = (Color >> 8) & 0xFF;
        buffer[i + 1] = Color & 0xFF;
    }

    SetWindows(0, 0, 239, 239);
    WriteCommand(0x2C);

    uint32_t pixelsWritten = 0;

    while (pixelsWritten < screenSize) {

        uint32_t pixelsToWrite =
            screenSize - pixelsWritten;

        uint32_t bytesToWrite =
            (pixelsToWrite > LCD_1IN28_WIDTH * rowsPerBuffer) ? bufferSize : pixelsToWrite * 2;

        WriteData(buffer, bytesToWrite);

        pixelsWritten += bytesToWrite / 2;
    }

    free(buffer);
}

void Screen::SetBackLight(uint16_t Value)
{
	gpio_set_level(GPIO_BL, Value);
}

void Screen::WriteFrameBufferDma(uint16_t imgH, uint16_t imgW, uint8_t *buffer){
	
	uint16_t x0 = (imgH - LCD_H)/2;
	uint16_t y0 = (imgW - LCD_W)/2;
	uint16_t w = LCD_H;
	uint16_t h = LCD_W;


    SetWindows(0, 0, 239, 239);
    WriteCommand(0x2C);

    for (int y = 0; y < h; y += rows)
	{

        int copy_rows = (y + rows > h) ?  h - y : rows;

        uint8_t *dst = dma_buf1;

        for (int r = 0; r < copy_rows; r++) {

            uint16_t *src =(uint16_t*)buffer +(y0 + y + r) * imgW + x0;
            memcpy(dst, src, w * 2);

            dst += w * 2;
        }

        WriteData(dma_buf1, copy_rows * w * 2);
    }
}

void Screen::WriteColor(uint8_t *Color,uint32_t len){

	WriteData(Color,len);

}

void Screen::WritePixel(uint16_t x, uint16_t y, uint16_t color){

	//begin_Write();
	uint8_t buffer[2];
	buffer[0] = (color >> 8) & 0xFF;
	buffer[1] = color & 0xFF;
	WriteCommand(0x2C);
	WriteData(buffer,2);
	//end_Write();
}

void Screen::WriteImage(uint16_t _x, uint16_t _y, uint16_t width, uint16_t height, const unsigned char *image){
	for(uint16_t y =0;y < height ;y++){
		for (uint16_t x = 0; x < width;x++) {
			if(_x+x < 240  &&  _y+y < 240)
			{
				//uint16_t pixelColor = image[y * width + x];
				uint16_t pixelColor = (*(image + y*width*2 + x*2+1))<<8 | (*(image + y*width*2 + x*2));
				//while(isBusy);
				WritePixel(_x + x,_y + y, pixelColor);
			}
		}
	}
}