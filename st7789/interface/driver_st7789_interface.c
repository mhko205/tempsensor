#include "driver_st7789_interface.h"

#include "pico/stdlib.h"
#include "hardware/spi.h"

#include <stdio.h>
#include <stdarg.h>

#define SPI_PORT spi0

#define PIN_RST  0
#define PIN_CS   1
#define PIN_SCK  2
#define PIN_MOSI 3
#define PIN_DC   4


uint8_t st7789_interface_spi_init(void)
{
    spi_init(SPI_PORT, 20 * 1000 * 1000);

    gpio_set_function(PIN_SCK, GPIO_FUNC_SPI);
    gpio_set_function(PIN_MOSI, GPIO_FUNC_SPI);

    gpio_init(PIN_CS);
    gpio_set_dir(PIN_CS, GPIO_OUT);
    gpio_put(PIN_CS, 1);

    return 0;
}


uint8_t st7789_interface_spi_deinit(void)
{
    spi_deinit(SPI_PORT);

    gpio_deinit(PIN_CS);

    return 0;
}


uint8_t st7789_interface_spi_write_cmd(uint8_t *buf, uint16_t len)
{
    gpio_put(PIN_CS, 0);

    spi_write_blocking(SPI_PORT, buf, len);

    gpio_put(PIN_CS, 1);

    return 0;
}


void st7789_interface_delay_ms(uint32_t ms)
{
    sleep_ms(ms);
}


void st7789_interface_debug_print(const char *const fmt, ...)
{
    va_list args;

    va_start(args, fmt);
    vprintf(fmt, args);
    va_end(args);
}


uint8_t st7789_interface_cmd_data_gpio_init(void)
{
    gpio_init(PIN_DC);
    gpio_set_dir(PIN_DC, GPIO_OUT);
    gpio_put(PIN_DC, 1);

    return 0;
}


uint8_t st7789_interface_cmd_data_gpio_deinit(void)
{
    gpio_deinit(PIN_DC);

    return 0;
}


uint8_t st7789_interface_cmd_data_gpio_write(uint8_t value)
{
    gpio_put(PIN_DC, value);

    return 0;
}


uint8_t st7789_interface_reset_gpio_init(void)
{
    gpio_init(PIN_RST);
    gpio_set_dir(PIN_RST, GPIO_OUT);
    gpio_put(PIN_RST, 1);

    return 0;
}


uint8_t st7789_interface_reset_gpio_deinit(void)
{
    gpio_deinit(PIN_RST);

    return 0;
}


uint8_t st7789_interface_reset_gpio_write(uint8_t value)
{
    gpio_put(PIN_RST, value);

    return 0;
}