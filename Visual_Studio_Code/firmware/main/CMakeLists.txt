idf_component_register(SRCS "main.c" "registro_rapido.c" INCLUDE_DIRS "." REQUIRES flysky motores imu led_estado telemetria esp_timer lqr actualizacion control_sombra control_actitud lwip)
