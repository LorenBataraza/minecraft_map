idf_component_register(
    SRCS "lodepng.c"
    INCLUDE_DIRS "include"
)

target_compile_definitions(${COMPONENT_LIB} PRIVATE
    LODEPNG_NO_COMPILE_ENCODER=1
    LODEPNG_NO_COMPILE_DISK=1
    LODEPNG_NO_COMPILE_ANCILLARY_CHUNKS=1
)

target_compile_options(${COMPONENT_LIB} PRIVATE 
    -Wno-array-bounds
    -Wno-stringop-overflow
    -O2
)
