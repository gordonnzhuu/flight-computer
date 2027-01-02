cmake_minimum_required(VERSION 3.22)
project(flight-computer C)

# Add new .c files to this list.
add_executable(flight-computer
    src/main.c
    src/startup.c
    src/drivers/i2c.c
    src/drivers/uart.c
    src/drivers/systick.c
)

target_include_directories(flight-computer PRIVATE src/board src/drivers)
target_include_directories(flight-computer SYSTEM PRIVATE cmsis/core cmsis/device)
target_compile_definitions(flight-computer PRIVATE STM32F446xx)

set_target_properties(flight-computer PROPERTIES
    SUFFIX .elf
    LINK_DEPENDS ${CMAKE_SOURCE_DIR}/link.ld
)
target_compile_options(flight-computer PRIVATE -Wall -Wextra -Werror -ffreestanding)
target_link_options(flight-computer PRIVATE -nostdlib -T ${CMAKE_SOURCE_DIR}/link.ld)

add_custom_target(flash
    COMMAND openocd -f board/st_nucleo_f4.cfg -c "program flight-computer.elf verify reset exit"
    WORKING_DIRECTORY ${CMAKE_BINARY_DIR}
    DEPENDS flight-computer
    USES_TERMINAL
    VERBATIM
)