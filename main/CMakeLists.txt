idf_component_register(SRCS "can_avi_bench.c" "can_node.c"
                    INCLUDE_DIRS "." "../common"
                    REQUIRES esp_driver_gpio esp_driver_twai)
