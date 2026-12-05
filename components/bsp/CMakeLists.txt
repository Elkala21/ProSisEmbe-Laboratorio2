idf_component_register(SRCS "src/bsp.c"
                            "src/buttons.c"
                            "src/rgb_led.c"
                            "src/serial_line.c"
                            "src/status_led.c"
                       INCLUDE_DIRS "include"
                       PRIV_INCLUDE_DIRS "src"
                       PRIV_REQUIRES esp_driver_gpio
                                     esp_driver_ledc
                                     esp_driver_uart)
