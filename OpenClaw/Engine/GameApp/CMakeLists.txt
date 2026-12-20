cmake_minimum_required(VERSION 3.2)

if(WIN32)
    target_sources(openclaw PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/Online.cpp ${CMAKE_CURRENT_SOURCE_DIR}/Internet.cpp)
endif()

target_sources(openclaw
    PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}/BaseGameApp.h
    ${CMAKE_CURRENT_SOURCE_DIR}/PvP.h
    ${CMAKE_CURRENT_SOURCE_DIR}/Coop.h
    ${CMAKE_CURRENT_SOURCE_DIR}/ScarletVoice.h
    ${CMAKE_CURRENT_SOURCE_DIR}/BaseGameLogic.h
    ${CMAKE_CURRENT_SOURCE_DIR}/CommandHandler.h
    ${CMAKE_CURRENT_SOURCE_DIR}/CrashHandler.h
    ${CMAKE_CURRENT_SOURCE_DIR}/GameSaves.h
    ${CMAKE_CURRENT_SOURCE_DIR}/MainLoop.h
    ${CMAKE_CURRENT_SOURCE_DIR}/BaseGameApp.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/BaseGameLogic.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/CommandHandler.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/CrashHandler.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/GameSaves.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/MainLoop.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/ScarletVoice.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/DebugProbe.h
    ${CMAKE_CURRENT_SOURCE_DIR}/DebugProbe.cpp
)
