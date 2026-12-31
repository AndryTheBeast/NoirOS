file(GLOB CORE ../../../core/*.cpp ../../../core/apps/*.cpp)
file(GLOB PORT *.cpp)
idf_component_register(SRCS ${PORT} ${CORE} INCLUDE_DIRS . ../../../core
  REQUIRES esp_driver_spi esp_driver_i2c esp_driver_gpio esp_driver_usb_serial_jtag spi_flash esp_adc esp_timer esp_pm nvs_flash app_update esp_wifi esp_netif esp_event esp_http_client esp-tls mbedtls fatfs esp_driver_sdspi sdmmc bt esp_eth)
target_compile_options(${COMPONENT_LIB} PRIVATE $<$<COMPILE_LANGUAGE:CXX>:-std=gnu++20 -fno-exceptions -fno-rtti -fno-threadsafe-statics>
  -Wno-misleading-indentation -Wno-parentheses -Wno-missing-field-initializers $<$<COMPILE_LANGUAGE:CXX>:-Wno-volatile>
  -Werror=frame-larger-than=1600) # the task has 8 KB of stack. One page that took 8.6 KB at once brought the real X3 down
target_compile_definitions(${COMPONENT_LIB} PRIVATE X3_DEVICE)
if(X3_EMULATOR)
  target_compile_definitions(${COMPONENT_LIB} PRIVATE X3_EMULATOR)
endif()
set_source_files_properties(${CORE} PROPERTIES COMPILE_OPTIONS "-Os;-Wno-misleading-indentation;-Wno-parentheses;-Wno-missing-field-initializers;-Wno-unused-parameter")
