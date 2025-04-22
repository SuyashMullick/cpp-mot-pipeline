# Collect sources
file(GLOB MOT_SOURCES 
    "*.cpp"
)

# Core library target
add_library(mot_core ${MOT_SOURCES})

# Public include directories
target_include_directories(mot_core PUBLIC 
    ${CMAKE_SOURCE_DIR}/include
    ${OpenCV_INCLUDE_DIRS}
)

# Link OpenCV
target_link_libraries(mot_core PUBLIC ${OpenCV_LIBS})

# Optional ONNX Runtime
if(USE_ONNXRUNTIME)
    target_compile_definitions(mot_core PUBLIC USE_ONNXRUNTIME)
    # Placeholder for actual ONNX Runtime linking if we implement it fully later
endif()
