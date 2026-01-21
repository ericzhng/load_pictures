
set_source_files_properties(${PROJECT_SOURCE_DIR}/vendor/glad/src/glad.c PROPERTIES LANGUAGE C)
set_source_files_properties(${CMAKE_CURRENT_SOURCE_DIR}/src/process_image.c PROPERTIES LANGUAGE C)

add_library(utility STATIC
    ${PROJECT_SOURCE_DIR}/vendor/glad/src/glad.c
    ${CMAKE_CURRENT_SOURCE_DIR}/src/process_image.c
)

target_include_directories(utility PUBLIC 
    "${PROJECT_SOURCE_DIR}/vendor/glad/include"
    "${PROJECT_SOURCE_DIR}/png_loader/include"
)

target_compile_definitions(utility PUBLIC LODEPNG_COMPILE_DISK LODEPNG_COMPILE_ALLOCATORS)
