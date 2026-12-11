idf_component_register(SRCS "main.c" "registro_rapido.c" INCLUDE_DIRS "." REQUIRES flysky motores imu led_estado telemetria esp_timer lqr actualizacion diego_sombra diego_control lwip)
