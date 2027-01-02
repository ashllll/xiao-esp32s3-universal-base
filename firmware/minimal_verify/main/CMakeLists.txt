idf_component_register(
    SRCS "main.c" "board_verify.c" "cli_cmds.c"
    INCLUDE_DIRS "."
    REQUIRES
        base_board
        tmp102
        max17260
        esp_driver_i2c
        esp_driver_gpio
        esp_driver_uart
        esp_driver_spi
        esp_adc
        console
        spi_flash
        esp_psram
        esp_system
)
