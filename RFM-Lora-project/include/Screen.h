#ifndef SCREEN_H
#define SCREEN_H

#include <Arduino.h>
#include <LovyanGFX.hpp>

//create inherited LGFX class to configure ILI9341
class LGFX : public lgfx::LGFX_Device {
    private:
        lgfx::Panel_ILI9341 _panel_instance; //panel (ILI9341) settings
        lgfx::Bus_SPI _bus_instance; //SPI bus settings

    public:
        LGFX(void) {
            {
                auto cfg = _bus_instance.config();
                cfg.spi_host = SPI3_HOST;
                cfg.spi_mode = 0;
                cfg.freq_write = 27000000;
                cfg.freq_read = 16000000;
                cfg.spi_3wire = false;
                cfg.use_lock = true;
                cfg.dma_channel = SPI_DMA_CH_AUTO;

                //set SPI pins
                cfg.pin_sclk = 19;
                cfg.pin_mosi = 18;
                cfg.pin_miso = 17;
                cfg.pin_dc = 13;
                _bus_instance.config(cfg);
                _panel_instance.setBus(&_bus_instance);
            }

            {
                auto cfg = _panel_instance.config();
                cfg.pin_cs = 16;
                cfg.pin_rst = -1; //handle reset in pin extender class
                cfg.pin_busy = -1;
                cfg.panel_width = 240;
                cfg.panel_height = 320;
                cfg.offset_x = 0;
                cfg.offset_y = 0;
                cfg.readable = true;
                cfg.invert = false;
                cfg.rgb_order = false;
                cfg.dlen_16bit = false;
                cfg.bus_shared = true;
                _panel_instance.config(cfg);
            }
            setPanel(&_panel_instance);
        }
};

#endif