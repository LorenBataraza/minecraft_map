idf_component_register(
    SRCS "minecraft_processor.c" 
    INCLUDE_DIRS "include" "${CMAKE_SOURCE_DIR}/include"
    REQUIRES driver
)

# Optimize for speed - image processing is CPU intensive
target_compile_options(${COMPONENT_LIB} PRIVATE -O2)
