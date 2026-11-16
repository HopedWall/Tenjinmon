# Dead or Alive 3 (original Xbox), statically recompiled

cmake_minimum_required(VERSION 3.25)
project(game LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# the SDK: sdk/ here, two folders up inside the SDK's templates, a checkout beside this repository, else downloaded
if(EXISTS ${CMAKE_CURRENT_SOURCE_DIR}/sdk/cmake/XbeRecomp.cmake)
    set(SDK ${CMAKE_CURRENT_SOURCE_DIR}/sdk)
elseif(EXISTS ${CMAKE_CURRENT_SOURCE_DIR}/../../cmake/XbeRecomp.cmake)
    set(SDK ${CMAKE_CURRENT_SOURCE_DIR}/../..)
elseif(EXISTS ${CMAKE_CURRENT_SOURCE_DIR}/../XboxXBE-Recomp/cmake/XbeRecomp.cmake)
    set(SDK ${CMAKE_CURRENT_SOURCE_DIR}/../XboxXBE-Recomp)
else()
    include(FetchContent)
    FetchContent_Declare(xbe_sdk GIT_REPOSITORY https://github.com/TGP482/XboxXBE-Recomp.git GIT_TAG main)
    FetchContent_MakeAvailable(xbe_sdk)
    set(SDK ${xbe_sdk_SOURCE_DIR})
endif()
include(${SDK}/cmake/XbeRecomp.cmake)

file(GLOB XBE_HOST_SOURCES CONFIGURE_DEPENDS src/*/*.cpp)
list(FILTER XBE_HOST_SOURCES EXCLUDE REGEX "/src/game(_eu|_pp)?/")

# One executable per release of the game, each from its own default.xbe: assets (USA), assets_eu (Europe) and
# assets_pp (the DOA3++ mod).
# A release whose xbe is not there is left out. Arguments: target, assets folder, config, hooks folder (= the
# config's out folder under generated).
function(add_release target assets config game_dir)
    if(NOT EXISTS ${CMAKE_CURRENT_SOURCE_DIR}/${assets}/default.xbe)
        return()
    endif()
    set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS config/${config})
    file(STRINGS config/${config} partitions REGEX "^partitions *=")
    string(REGEX MATCH "[0-9]+" partitions "${partitions}")
    add_xbe_image(${target} ../${assets}/default.xbe ${config} ${partitions} ${game_dir})
endfunction()
add_release(DOA3 assets game.toml game)
add_release(DOA3EU assets_eu game_eu.toml game_eu)
add_release(DOA3PP assets_pp game_pp.toml game_pp)
