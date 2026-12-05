# [TEMP] Component checks for the selected hosted-play ports. Native host execution
# only; these targets are never a substitute for the Android build or gameplay.
if(BF2_BUILD_LINUX AND NOT CMAKE_CROSSCOMPILING)
    find_package(Python3 QUIET COMPONENTS Interpreter)
endif()
if(BF2_BUILD_LINUX AND NOT CMAKE_CROSSCOMPILING AND Python3_Interpreter_FOUND)
    set(bf2_lookup_fixture "${CMAKE_CURRENT_BINARY_DIR}/control_point_lookup_check")
    add_custom_command(
        OUTPUT "${bf2_lookup_fixture}/lookup_actual.cpp" "${bf2_lookup_fixture}/lookup_collaborators.inl"
            "${bf2_lookup_fixture}/areas_actual.cpp" "${bf2_lookup_fixture}/area_collaborators.inl"
        BYPRODUCTS "${bf2_lookup_fixture}/lookup_source.json" "${bf2_lookup_fixture}/areas_source.json"
        COMMAND "${Python3_EXECUTABLE}" -B
            "${CMAKE_CURRENT_SOURCE_DIR}/Code/Tests/aidll/control_point_lookup_runtime.py"
            generate "${bf2_lookup_fixture}"
        DEPENDS
            Code/Tests/aidll/control_point_lookup_runtime.py
            Code/Tests/aidll/control_point_area_runtime.h
            Code/Tests/aidll/bf_game_counts_runtime.py
            Code/Tests/aidll/bf_game_counter_runtime.h
            "${BF2_ROOT}/AI/AIInterface/BFKnowledge/BFGame.cpp"
            "${BF2_ROOT}/AI/AIInterface/BFKnowledge/BFGame.h"
            "${BF2_ROOT}/Game/IGameLogic.h"
            "${BF2_ROOT}/Game/Objects/IObject.h"
            "${BF2_ROOT}/Game/Objects/Object.h"
            "${BF2_ROOT}/Game/Objects/Base/SimpleObject.h"
            "${BF2_ROOT}/Game/Objects/Base/Bundle.h"
            "${BF2_ROOT}/Game/Objects/Game/ControlPoint.h"
            "${BF2_ROOT}/Game/Objects/IObjectTemplate.h"
            "${BF2_ROOT}/Game/Objects/ObjectTemplate.h"
            "${BF2_ROOT}/Game/Objects/Base/SimpleObjectTemplate.h"
            "${BF2_ROOT}/Game/Objects/Base/BundleTemplate.h"
            "${BF2_ROOT}/Game/Objects/ControlPointTemplate.h"
            "${BF2_ROOT}/AI/AIDLL/AI/AIStrategicEntity/AIStrategicArea.cpp"
            "${BF2_ROOT}/AI/AIDLL/AI/AIStrategicEntity/AIStrategicArea.h"
            "${BF2_ROOT}/AI/AIDLL/AI/AIStrategicEntity/AIStrategicObject.h"
            "${BF2_ROOT}/AI/AIDLL/AI/AIStrategicEntity/AIStrategicObjectManager.cpp"
            "${BF2_ROOT}/AI/AIDLL/AI/AIStrategicEntity/AIStrategicObjectManager.h"
            "${BF2_ROOT}/AI/AIDLL/AI/Main/IAIPathfinding.h"
            "${BF2_ROOT}/AI/AIDLL/AI/AIStrategic/SAI.cpp"
            "${BF2_ROOT}/AI/AIDLL/AI/AIStrategic/SAI.h"
        VERBATIM)
    add_executable(bf2_control_point_lookup_check EXCLUDE_FROM_ALL
        Code/Tests/aidll/control_point_lookup_runtime.cpp
        Code/Tests/aidll/control_point_area_runtime.cpp
        "${bf2_lookup_fixture}/lookup_actual.cpp" "${bf2_lookup_fixture}/areas_actual.cpp"
        "${bf2_lookup_fixture}/lookup_collaborators.inl")
    bf2_configure_cpp_target(bf2_control_point_lookup_check)
    bf2_set_platform_compat(bf2_control_point_lookup_check)
    bf2_set_image(bf2_control_point_lookup_check 0)
    target_compile_definitions(bf2_control_point_lookup_check PRIVATE BF2_PLATFORM_POSIX=1 "BF2_EDX_PARAM=")
    target_include_directories(bf2_control_point_lookup_check PRIVATE "${bf2_lookup_fixture}")
    add_custom_target(bf2_end_of_round_check
        COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/Code/Tests/end_of_round_runtime.py"
            --output "${CMAKE_CURRENT_BINARY_DIR}/end_of_round_check" --cxx "${CMAKE_CXX_COMPILER}"
        VERBATIM)
    add_custom_target(bf2_hosted_end_of_round_data_check
        COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/Code/Tests/hosted_end_of_round_data.py"
            --output "${CMAKE_CURRENT_BINARY_DIR}/hosted_end_of_round_data_check" --cxx "${CMAKE_CXX_COMPILER}"
        VERBATIM)
    add_custom_target(bf2_direct_menu_input_check
        COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/Code/Tests/direct_menu_input.py"
            --output "${CMAKE_CURRENT_BINARY_DIR}/direct_menu_input_check" --cxx "${CMAKE_CXX_COMPILER}"
        VERBATIM)
    add_custom_target(bf2_commander_requests_check
        COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/Code/Tests/commander_requests_runtime.py"
            "${CMAKE_CURRENT_BINARY_DIR}/commander_requests_check" --cxx "${CMAKE_CXX_COMPILER}"
        VERBATIM)
    add_custom_target(bf2_radio_spam_check
        COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/Code/Tests/radio_spam_runtime.py"
            "${CMAKE_CURRENT_BINARY_DIR}/radio_spam_check" --cxx "${CMAKE_CXX_COMPILER}"
        VERBATIM)
    add_custom_target(bf2_hosted_play_checks
        COMMAND "$<TARGET_FILE:bf2_control_point_lookup_check>"
        DEPENDS bf2_control_point_lookup_check bf2_end_of_round_check
            bf2_hosted_end_of_round_data_check bf2_direct_menu_input_check
            bf2_commander_requests_check bf2_radio_spam_check
        VERBATIM)
    if(BUILD_TESTING)
        add_test(NAME bf2_control_point_lookup_check COMMAND bf2_control_point_lookup_check)
    endif()
endif()
