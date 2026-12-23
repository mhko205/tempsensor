#include "pico/stdlib.h"
#include "driver_st7789_basic.h"
#include "hardware/pwm.h"
#include <stdio.h>
#include <stdint.h>
#include <string.h>

/* All application display configuration lives in this block. */
#define DISPLAY_ORIENTATION 'R'       /* U=up, R=clockwise, D=down, L=counterclockwise */
#define DISPLAY_COLUMN 160
#define DISPLAY_ROW 128
#define DISPLAY_BRIGHTNESS 32       /* 0=off, 128=half, 255=full */
#define DISPLAY_FONT ST7789_FONT_COMIC_SANS
#define DISPLAY_TITLE_FONT ST7789_FONT_COMIC_SANS
#define DISPLAY_FONT_HEIGHT 16
#define DISPLAY_CHARACTER_SPACING -3 /* pixels between characters; use negative values to tighten */
#define DISPLAY_FONT_THICKNESS 2      /* 1=normal, 2=bold, 3=extra bold */

#if DISPLAY_ORIENTATION == 'R'
#define DISPLAY_ACCESS (ST7789_ORDER_PAGE_BOTTOM_TO_TOP | ST7789_ORDER_COLUMN_LEFT_TO_RIGHT | ST7789_ORDER_PAGE_COLUMN_REVERSE | ST7789_ORDER_LINE_TOP_TO_BOTTOM | ST7789_ORDER_COLOR_RGB | ST7789_ORDER_REFRESH_LEFT_TO_RIGHT)
#elif DISPLAY_ORIENTATION == 'L'
#define DISPLAY_ACCESS (ST7789_ORDER_PAGE_TOP_TO_BOTTOM | ST7789_ORDER_COLUMN_RIGHT_TO_LEFT | ST7789_ORDER_PAGE_COLUMN_REVERSE | ST7789_ORDER_LINE_TOP_TO_BOTTOM | ST7789_ORDER_COLOR_RGB | ST7789_ORDER_REFRESH_LEFT_TO_RIGHT)
#elif DISPLAY_ORIENTATION == 'D'
#define DISPLAY_ACCESS (ST7789_ORDER_PAGE_BOTTOM_TO_TOP | ST7789_ORDER_COLUMN_RIGHT_TO_LEFT | ST7789_ORDER_PAGE_COLUMN_NORMAL | ST7789_ORDER_LINE_TOP_TO_BOTTOM | ST7789_ORDER_COLOR_RGB | ST7789_ORDER_REFRESH_LEFT_TO_RIGHT)
#else
#define DISPLAY_ACCESS (ST7789_ORDER_PAGE_TOP_TO_BOTTOM | ST7789_ORDER_COLUMN_LEFT_TO_RIGHT | ST7789_ORDER_PAGE_COLUMN_NORMAL | ST7789_ORDER_LINE_TOP_TO_BOTTOM | ST7789_ORDER_COLOR_RGB | ST7789_ORDER_REFRESH_LEFT_TO_RIGHT)
#endif

#define DHT_PIN 14
#define BACKLIGHT_GPIO 5
#define SENSOR_TEMP_Y 45
#define SENSOR_HUMIDITY_Y 80
#define SENSOR_VALUE_X 52
#define COLOR_BLACK 0x0000
#define DISPLAY_TEXT_COLOR 0xFFFF

/* Screen text configuration. Edit these strings to change the display text. */
#define DISPLAY_TITLE                 "thighmometer"
#define DISPLAY_TEMPERATURE_LABEL     "Temp:"
#define DISPLAY_HUMIDITY_LABEL        "Humi:"
#define DISPLAY_TEMPERATURE_EMPTY     "--.- C"
#define DISPLAY_HUMIDITY_EMPTY        "--.-%"
#define DISPLAY_TEMPERATURE_ERROR     "ERR.- C"
#define DISPLAY_HUMIDITY_ERROR        "ERR.-%"
#define DISPLAY_TEMPERATURE_FORMAT    "%5.1f C"
#define DISPLAY_HUMIDITY_FORMAT       "%5.1f%%"

static void backlight_init(void)
{
    uint slice;

    gpio_set_function(BACKLIGHT_GPIO, GPIO_FUNC_PWM);
    slice = pwm_gpio_to_slice_num(BACKLIGHT_GPIO);
    pwm_set_wrap(slice, 255);
    pwm_set_chan_level(slice, pwm_gpio_to_channel(BACKLIGHT_GPIO), 255);
    pwm_set_enabled(slice, true);
}

static void backlight_set(uint8_t brightness)
{
    uint slice = pwm_gpio_to_slice_num(BACKLIGHT_GPIO);

    pwm_set_chan_level(slice, pwm_gpio_to_channel(BACKLIGHT_GPIO), brightness);
}


bool wait_for_level(bool level, uint32_t timeout_us)
{
    uint64_t start = time_us_64();


    while (gpio_get(DHT_PIN) != level)
    {
        if (time_us_64() - start > timeout_us)
        {
            return false;
        }
    }


    return true;
}


bool dht22_read(float *temperature, float *humidity)
{
    uint8_t data[5] = {0, 0, 0, 0, 0};


    // Tell the DHT22 that we want a reading
    gpio_set_dir(DHT_PIN, GPIO_OUT);
    gpio_put(DHT_PIN, 0);
    sleep_ms(2);


    // Release the data line and allow the DHT22 to respond
    gpio_set_dir(DHT_PIN, GPIO_IN);


    // Wait for the DHT22 response
    if (!wait_for_level(0, 100)) return false;
    if (!wait_for_level(1, 100)) return false;
    if (!wait_for_level(0, 100)) return false;


    // Read the 40 data bits sent by the DHT22
    for (int bit = 0; bit < 40; bit++)
    {
        // Each bit begins with the signal going HIGH
        if (!wait_for_level(1, 100)) return false;


        uint64_t start = time_us_64();


        // The length of this HIGH pulse determines whether
        // the bit is a 0 or a 1
        if (!wait_for_level(0, 100)) return false;


        uint64_t duration = time_us_64() - start;


        int byte_index = bit / 8;
        int bit_index = 7 - (bit % 8);


        if (duration > 50)
        {
            data[byte_index] |= (1 << bit_index);
        }
    }


    // Verify the checksum
    uint8_t checksum =
        data[0] + data[1] + data[2] + data[3];


    if (checksum != data[4])
    {
        printf("Checksum error!\n");
        return false;
    }


    // Convert humidity bytes into a number
    uint16_t humidity_raw =
        ((uint16_t)data[0] << 8) |
        data[1];


    // Convert temperature bytes into a number
    uint16_t temperature_raw =
        ((uint16_t)data[2] << 8) |
        data[3];


    *humidity = humidity_raw / 10.0f;


    // Check whether the temperature is negative
    if (temperature_raw & 0x8000)
    {
        temperature_raw &= 0x7FFF;
        *temperature = -(temperature_raw / 10.0f);
    }
    else
    {
        *temperature = temperature_raw / 10.0f;
    }


    return true;
}


int main()
{
    stdio_init_all();
    sleep_ms(200);

    backlight_init();
    backlight_set(DISPLAY_BRIGHTNESS);
    st7789_basic_set_display_config(DISPLAY_COLUMN, DISPLAY_ROW, DISPLAY_ACCESS);

    if (st7789_basic_init() != 0)
    {
        printf("ST7789 initialization failed.\n");
    }
    else
    {
        st7789_basic_string_style(0, 8, DISPLAY_TITLE, (uint16_t)strlen(DISPLAY_TITLE), DISPLAY_TEXT_COLOR, DISPLAY_TITLE_FONT, DISPLAY_CHARACTER_SPACING, DISPLAY_FONT_THICKNESS);
        st7789_basic_string_style(4, SENSOR_TEMP_Y, DISPLAY_TEMPERATURE_LABEL, (uint16_t)strlen(DISPLAY_TEMPERATURE_LABEL), DISPLAY_TEXT_COLOR, DISPLAY_FONT, DISPLAY_CHARACTER_SPACING, DISPLAY_FONT_THICKNESS);
        st7789_basic_string_style(4, SENSOR_HUMIDITY_Y, DISPLAY_HUMIDITY_LABEL, (uint16_t)strlen(DISPLAY_HUMIDITY_LABEL), DISPLAY_TEXT_COLOR, DISPLAY_FONT, DISPLAY_CHARACTER_SPACING, DISPLAY_FONT_THICKNESS);
        st7789_basic_string_style(SENSOR_VALUE_X, SENSOR_TEMP_Y, DISPLAY_TEMPERATURE_EMPTY, (uint16_t)strlen(DISPLAY_TEMPERATURE_EMPTY), DISPLAY_TEXT_COLOR, DISPLAY_FONT, DISPLAY_CHARACTER_SPACING, DISPLAY_FONT_THICKNESS);
        st7789_basic_string_style(SENSOR_VALUE_X, SENSOR_HUMIDITY_Y, DISPLAY_HUMIDITY_EMPTY, (uint16_t)strlen(DISPLAY_HUMIDITY_EMPTY), DISPLAY_TEXT_COLOR, DISPLAY_FONT, DISPLAY_CHARACTER_SPACING, DISPLAY_FONT_THICKNESS);
    }


    gpio_init(DHT_PIN);
    gpio_set_dir(DHT_PIN, GPIO_IN);


    printf("DHT22 test starting...\n");


    // Give the DHT22 time to stabilize
    sleep_ms(2000);


  static char prev_temperature_text[32] = "";
    static char prev_humidity_text[32] = "";

    while (true)
    {
        float temperature;
        float humidity;

        if (dht22_read(&temperature, &humidity))
        {
            char temperature_text[32];
            char humidity_text[32];

            snprintf(temperature_text, sizeof(temperature_text), DISPLAY_TEMPERATURE_FORMAT, temperature);
            snprintf(humidity_text, sizeof(humidity_text), DISPLAY_HUMIDITY_FORMAT, humidity);

            // Only redraw temperature if it changed
            if (strcmp(temperature_text, prev_temperature_text) != 0)
            {
                if (st7789_basic_rect(SENSOR_VALUE_X, SENSOR_TEMP_Y - 2, DISPLAY_COLUMN - 1, SENSOR_TEMP_Y + DISPLAY_FONT_HEIGHT + 1, COLOR_BLACK) == 0)
                {
                    st7789_basic_string_style(SENSOR_VALUE_X, SENSOR_TEMP_Y, temperature_text, (uint16_t)strlen(temperature_text), DISPLAY_TEXT_COLOR, DISPLAY_FONT, DISPLAY_CHARACTER_SPACING, DISPLAY_FONT_THICKNESS);
                    strcpy(prev_temperature_text, temperature_text);
                }
            }

            // Only redraw humidity if it changed
            if (strcmp(humidity_text, prev_humidity_text) != 0)
            {
                if (st7789_basic_rect(SENSOR_VALUE_X, SENSOR_HUMIDITY_Y - 2, DISPLAY_COLUMN - 1, SENSOR_HUMIDITY_Y + DISPLAY_FONT_HEIGHT + 1, COLOR_BLACK) == 0)
                {
                    st7789_basic_string_style(SENSOR_VALUE_X, SENSOR_HUMIDITY_Y, humidity_text, (uint16_t)strlen(humidity_text), DISPLAY_TEXT_COLOR, DISPLAY_FONT, DISPLAY_CHARACTER_SPACING, DISPLAY_FONT_THICKNESS);
                    strcpy(prev_humidity_text, humidity_text);
                }
            }

            // Machine-readable JSON output for your Python script
            printf("{\"temp\": %.1f, \"humidity\": %.1f, \"status\": \"ok\"}\n", temperature, humidity);
        }
        else
        {
            // Only redraw error text if it wasn't already showing an error
            if (strcmp(prev_temperature_text, DISPLAY_TEMPERATURE_ERROR) != 0 ||
                strcmp(prev_humidity_text, DISPLAY_HUMIDITY_ERROR) != 0)
            {
                st7789_basic_rect(SENSOR_VALUE_X, SENSOR_TEMP_Y - 2, DISPLAY_COLUMN - 1, SENSOR_TEMP_Y + DISPLAY_FONT_HEIGHT + 1, COLOR_BLACK);
                st7789_basic_rect(SENSOR_VALUE_X, SENSOR_HUMIDITY_Y - 2, DISPLAY_COLUMN - 1, SENSOR_HUMIDITY_Y + DISPLAY_FONT_HEIGHT + 1, COLOR_BLACK);
                st7789_basic_string_style(SENSOR_VALUE_X, SENSOR_TEMP_Y, DISPLAY_TEMPERATURE_ERROR, (uint16_t)strlen(DISPLAY_TEMPERATURE_ERROR), DISPLAY_TEXT_COLOR, DISPLAY_FONT, DISPLAY_CHARACTER_SPACING, DISPLAY_FONT_THICKNESS);
                st7789_basic_string_style(SENSOR_VALUE_X, SENSOR_HUMIDITY_Y, DISPLAY_HUMIDITY_ERROR, (uint16_t)strlen(DISPLAY_HUMIDITY_ERROR), DISPLAY_TEXT_COLOR, DISPLAY_FONT, DISPLAY_CHARACTER_SPACING, DISPLAY_FONT_THICKNESS);

                strcpy(prev_temperature_text, DISPLAY_TEMPERATURE_ERROR);
                strcpy(prev_humidity_text, DISPLAY_HUMIDITY_ERROR);
            }

            printf("{\"temp\": null, \"humidity\": null, \"status\": \"error\"}\n");
        }

        // DHT22 should not be read more frequently than about once every 2 seconds
        sleep_ms(2000);
    }
}

