# CMakeList.txt : CMake project for Bèvar Méjo c++ library, include source and define
# project specific logic here.
#

# PUGIXML library
# IF(DEFINED ENV{PUGIXML_ROOT})
#     set( PUGIXML_ROOT "$ENV{PUGIXML_ROOT}/src" CACHE PATH "Path to the rootfolder to pugiXML" )
#     message(STATUS "PUGIXML_ROOT environmental variable found, using ${PUGIXML_ROOT}" )
# ELSE()
#     set( PUGIXML_ROOT "${PROJECT_SOURCE_DIR}/../pugixml/src" CACHE PATH "Path to the rootfolder of PUGIXML")
#     message(STATUS "PUGIXML_ROOT environmental variable NOT found, using ${PUGIXML_ROOT}" )
# ENDIF()

set(BEME_UTILS
        "${PROJECT_SOURCE_DIR}/src/utility/unique_string_sequence.cpp"
)

# ==============================
# WDS
# ==============================
set(WDS_INC_ROOT    
        "${PROJECT_SOURCE_DIR}/include/beme/wds" 
        CACHE PATH "Path to the rootfolder of the WDS"
)
set(WDS_SRC_ROOT
        "${PROJECT_SOURCE_DIR}/src/wds" 
        CACHE PATH "Path to the rootfolder of the WDS"
)

set(BEME_WDS_BASE_ELEMENTS
        "${WDS_SRC_ROOT}/element.cpp"
        "${WDS_SRC_ROOT}/elements/network_element.cpp"
        "${WDS_SRC_ROOT}/elements/curve.cpp"
        "${WDS_SRC_ROOT}/elements/pattern.cpp"
)
set(BEME_WDS_NODES
        "${WDS_SRC_ROOT}/elements/network_elements/node.cpp"
        "${WDS_SRC_ROOT}/elements/network_elements/nodes/junction.cpp"
        "${WDS_SRC_ROOT}/elements/network_elements/nodes/tank.cpp"
        "${WDS_SRC_ROOT}/elements/network_elements/nodes/reservoir.cpp"
        "${WDS_SRC_ROOT}/elements/network_elements/nodes/source.cpp"
        
)
set(BEME_WDS_LINKS   
        "${WDS_SRC_ROOT}/elements/network_elements/link.cpp"
        "${WDS_SRC_ROOT}/elements/network_elements/links/dimensioned_link.cpp"
        "${WDS_SRC_ROOT}/elements/network_elements/links/pipe.cpp"
        "${WDS_SRC_ROOT}/elements/network_elements/links/pump.cpp"
)

set(BEME_WDS_UTIL
        "${WDS_SRC_ROOT}/utility/global_times.cpp"
        "${WDS_SRC_ROOT}/utility/time_series.cpp"
)

set(BEME_WDS
        "${WDS_SRC_ROOT}/water_distribution_system.cpp" 
        "${WDS_SRC_ROOT}/utility/epanet/water_distribution_system.cpp"
        ${BEME_WDS_BASE_ELEMENTS}
        ${BEME_WDS_NODES}
        ${BEME_WDS_LINKS}
        ${BEME_WDS_UTIL}
)

# ==============================
# SIMULATION
# ==============================
set(BEME_SIMULATION
        "${PROJECT_SOURCE_DIR}/src/simulation/hyd_sim_settings.cpp"
        "${PROJECT_SOURCE_DIR}/src/simulation/solvers/epanet/hydraulic.cpp"
        "${PROJECT_SOURCE_DIR}/src/simulation/solvers/epanet/water_demand_modelling.cpp"
)

# ==============================
# EVALUATION
# ==============================
set(BEME_EVALUATION
        "${PROJECT_SOURCE_DIR}/src/evaluation/metrics/hydraulic_functions.cpp"
)


# ==============================
# PROBLEM
# ==============================
set(BEME_PROBLEM
        "${PROJECT_SOURCE_DIR}/src/problem/decision_variable.cpp"
        "${PROJECT_SOURCE_DIR}/src/problem/wds_problem.cpp"
        "${PROJECT_SOURCE_DIR}/src/problem/wds_problem_detail.cpp"
)

# ==============================
# BEME PROBLEMS, e.g., Anytown, Hanoi, etc.
# ==============================
set(BEME_PROBLEMS
        "${PROJECT_SOURCE_DIR}/src/problems/anytown.cpp"
        "${PROJECT_SOURCE_DIR}/src/problems/hanoi.cpp"
)

add_library(bemelib 
        "${PROJECT_SOURCE_DIR}/src/hydraulic_functions.cpp"
        ${BEME_IO}
        ${BEME_UTILS}
        ${BEME_WDS}
        ${BEME_SIMULATION}
        ${BEME_EVALUATION}
        ${BEME_PROBLEM}
        ${BEME_PROBLEMS}
)

# Since we use a lot of switch statements and enum to build the anytown class,
# warn if I forget about something.
if(CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
        target_compile_options(bemelib PRIVATE -Wswitch-enum)
endif()

target_compile_definitions(bemelib PUBLIC BEME_OUT_STYLE=${_BEME_OUT_STYLE_SELECTED})
            
set_property(TARGET bemelib PROPERTY CXX_STANDARD 17)

target_link_libraries(bemelib PUBLIC Pagmo::pagmo epanet nlohmann_json::nlohmann_json)

target_include_directories(bemelib PUBLIC
                            "${PROJECT_SOURCE_DIR}/include"
)

target_include_directories(bemelib PRIVATE
                        "${PROJECT_SOURCE_DIR}/include/beme"
                        "${PROJECT_SOURCE_DIR}/include/beme/io"
                        "${PROJECT_SOURCE_DIR}/include/beme/utility"
                        "${PROJECT_SOURCE_DIR}/include/beme/wds"
                        "${PROJECT_SOURCE_DIR}/include/beme/simulation"
                        "${PROJECT_SOURCE_DIR}/include/beme/evaluation"
                        "${PROJECT_SOURCE_DIR}/include/beme/problem"
)
