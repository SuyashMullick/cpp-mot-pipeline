include(FetchContent)
FetchContent_Declare(
  Catch2
  GIT_REPOSITORY https://github.com/catchorg/Catch2.git
  GIT_TAG        v3.4.0
)
FetchContent_MakeAvailable(Catch2)

add_executable(mot_tests test_main.cpp)
target_link_libraries(mot_tests PRIVATE mot_core Catch2::Catch2WithMain)

include(CTest)
include(Catch)
catch_discover_tests(mot_tests)
