zephyr_library()
zephyr_library_sources(pio_ir_nec.c)
zephyr_include_directories(.)

# Locate the pioasm tool shipped with the Raspberry Pi Pico SDK/toolchain
# (installed by `west`/pico-sdk-tools) so the .pio source can be assembled
# into a c-sdk style header at build time.
file(GLOB PIOASM_CANDIDATES
	"$ENV{HOME}/.pico-sdk/tools/*/pioasm/pioasm"
	"${HAL_RPI_PICO_MODULE_DIR}/tools/pioasm/pioasm"
)

find_program(PIOASM_EXECUTABLE NAMES pioasm)

if(NOT PIOASM_EXECUTABLE AND PIOASM_CANDIDATES)
	list(GET PIOASM_CANDIDATES 0 PIOASM_EXECUTABLE)
endif()

if(NOT PIOASM_EXECUTABLE)
	message(FATAL_ERROR
		"pioasm executable not found. Install the Raspberry Pi Pico SDK tools "
		"(pico-sdk-tools) or add pioasm to PATH.")
endif()

set(NEC_PIO_SOURCE ${CMAKE_CURRENT_SOURCE_DIR}/pio/nec_receive.pio)
set(NEC_PIO_HEADER ${CMAKE_CURRENT_BINARY_DIR}/pio/nec_receive.pio.h)

add_custom_command(
	OUTPUT ${NEC_PIO_HEADER}
	COMMAND ${CMAKE_COMMAND} -E make_directory ${CMAKE_CURRENT_BINARY_DIR}/pio
	COMMAND ${PIOASM_EXECUTABLE} -o c-sdk ${NEC_PIO_SOURCE} ${NEC_PIO_HEADER}
	DEPENDS ${NEC_PIO_SOURCE}
	COMMENT "Generating nec_receive.pio.h"
)

add_custom_target(nec_receive_pio_h DEPENDS ${NEC_PIO_HEADER})
add_dependencies(${ZEPHYR_CURRENT_LIBRARY} nec_receive_pio_h)

zephyr_include_directories(${CMAKE_CURRENT_BINARY_DIR})
