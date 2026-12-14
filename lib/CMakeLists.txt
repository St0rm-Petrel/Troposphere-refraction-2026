set(PROJECT_SOURCES
        water_vapour.cpp
        water_vapour.h
        atm_model.h
        exp_atm_model.h
        exp_atm_model_descend.h
        seg_atm_model.cpp
        seg_atm_model.h
        gost_atm_model.cpp
        gost_atm_model.h
        linear_interpolation.cpp
        linear_interpolation.h
        refraction_model.h
        refraction_model.cpp
        angle_diff_calculator.h
        angle_diff_calculator.cpp
        angle_comp_calculator.h
        angle_comp_calculator.cpp
        angle_analyt_calculator.h
        angle_analyt_calculator.cpp
        integration_model.h
        integration_model.cpp
)

add_library(lib STATIC ${PROJECT_SOURCES})

target_include_directories(lib PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})
