# find_package(Python 3 REQUIRED COMPONENTS Interpreter Development.Module)

# # Python_add_library applies Python's extension-module naming rules.
#         WITH_SOABI
# Python_add_library(pyRover MODULE WITH_SOABI
#     pyRover.cpp
# )

# target_compile_features(pyRover PRIVATE cxx_std_17)
# target_compile_options(pyRover PRIVATE -Wall -Wextra -Wpedantic)
# target_link_libraries(pyRover PRIVATE
#     UniversalCAN::universalcan
# )

# # universalcan is a static library and must contain position-independent code
# # when it is linked into the pyRover shared module.
# set_property(TARGET universalcan PROPERTY POSITION_INDEPENDENT_CODE ON)

# set_target_properties(pyRover PROPERTIES
#     LIBRARY_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/python"
# )
