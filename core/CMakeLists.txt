add_library(core)

target_sources(core
    PUBLIC
    FILE_SET cxx_modules TYPE CXX_MODULES FILES
    src/core.ixx
    PRIVATE
)

target_compile_features(core PUBLIC cxx_std_23)
