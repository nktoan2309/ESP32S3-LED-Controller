idf_component_register(
  SRCS "main.c" "app_fsm.c" "effect_engine.c" "button.c" "app_timer.c"
       "console.c" "uart_cmd.c" "command_queue.c" "storage.c" "storage_nvs.c"
       "screen.c" "scanner.c" "led_pwm.c"
  INCLUDE_DIRS "."
  PRIV_REQUIRES btl_button_core btl_effect_core esp_driver_gpio esp_driver_spi esp_driver_ledc esp_driver_gptimer
                esp_driver_uart esp_timer esp_system freertos nvs_flash soc log)
