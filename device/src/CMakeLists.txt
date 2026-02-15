# Main component CMakeLists.txt for VestiCore
# This is the ESP-IDF "main" component containing application source files

# Get all source files recursively
file(GLOB_RECURSE SOURCES 
    "*.cpp"
    "*.c"
)

# Exclude test files from the build
list(FILTER SOURCES EXCLUDE REGEX ".*audio_test_main\\.cpp$")
list(FILTER SOURCES EXCLUDE REGEX ".*battery_test\\.cpp$")
list(FILTER SOURCES EXCLUDE REGEX ".*power_button_test\\.cpp$")

# Register the component with ESP-IDF
idf_component_register(
    SRCS ${SOURCES}
    INCLUDE_DIRS "." 
                 "commands" 
                 "commands/CMD"
                 "compat"
                 "config"
                 "feedback"
                 "hardware"
                 "processing"
                 "storage"
                 "streaming"
                 "system"
                 "types"
    REQUIRES driver
             nvs_flash
             esp_timer
             esp_system
             freertos
             bt
             esp_adc
             spi_flash
             json
)
