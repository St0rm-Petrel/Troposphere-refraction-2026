set(PROJECT_SOURCES
        water_vapour_test.cpp
        without_curvature_test.cpp
        with_curvature_test.cpp
        main.cpp
        seg_model_test.cpp
        exp_model_test.cpp
        linear_interpolation_test.cpp
        angle_calculator_test.cpp
        angle_analyt_test.cpp
        refraction_plots_test.cpp
        reverse_solve_test.cpp
)

if(${QT_VERSION_MAJOR} GREATER_EQUAL 6)
    qt_add_executable(tests
        MANUAL_FINALIZATION
        ${PROJECT_SOURCES}
    ) 
# Define target properties for Android with Qt 6 as:
#    set_property(TARGET tests APPEND PROPERTY QT_ANDROID_PACKAGE_SOURCE_DIR
#                 ${CMAKE_CURRENT_SOURCE_DIR}/android)
# For more information, see https://doc.qt.io/qt-6/qt-add-executable.html#target-creation
else()
    if(ANDROID)
        add_library(tests SHARED
            ${PROJECT_SOURCES}
        )
# Define properties for Android with Qt 5 after find_package() calls as:
#    set(ANDROID_PACKAGE_SOURCE_DIR "${CMAKE_CURRENT_SOURCE_DIR}/android")
    else()
        add_executable(tests
            ${PROJECT_SOURCES}
        )
    endif()
endif()

target_compile_definitions(tests PRIVATE TEST_PLOTS)
target_compile_definitions(tests PRIVATE QCUSTOMPLOT_USE_LIBRARY)

target_link_libraries(tests PRIVATE
    lib
    Qt${QT_VERSION_MAJOR}::Widgets
    QCustomPlot::QCustomPlot
    Boost::unit_test_framework
    Boost::locale
)

set_target_properties(tests PROPERTIES
    MACOSX_BUNDLE_GUI_IDENTIFIER my.example.com
    MACOSX_BUNDLE_BUNDLE_VERSION ${PROJECT_VERSION}
    MACOSX_BUNDLE_SHORT_VERSION_STRING ${PROJECT_VERSION_MAJOR}.${PROJECT_VERSION_MINOR}
)

if(QT_VERSION_MAJOR EQUAL 6)
    qt_finalize_executable(tests)
endif()
