add_executable(mot_run main.cpp)

target_link_libraries(mot_run PRIVATE 
    mot_core 
    CLI11::CLI11
    ${OpenCV_LIBS}
)
