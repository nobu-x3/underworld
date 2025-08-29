add_executable(Game src/main.cpp)
set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

target_link_libraries(Game
    PRIVATE
        core
)

target_compile_features(Game PRIVATE cxx_std_23)
