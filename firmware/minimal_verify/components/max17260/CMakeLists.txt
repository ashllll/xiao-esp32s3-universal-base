idf_component_register(
    SRCS "max17260_codec.c" "max17260.c"
    INCLUDE_DIRS "include"
    REQUIRES esp_driver_i2c freertos
)
