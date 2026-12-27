cmake_minimum_required(VERSION 2.8)

if(NOT DEFINED CMAKE_TOOLCHAIN_FILE)
  if(DEFINED ENV{VITASDK})
    set(CMAKE_TOOLCHAIN_FILE "$ENV{VITASDK}/share/vita.toolchain.cmake" CACHE PATH "toolchain file")
  else()
    message(FATAL_ERROR "Please define VITASDK to point to your SDK path!")
  endif()
endif()

project(PSVshell)
include("$ENV{VITASDK}/share/vita.cmake" REQUIRED)

set(CMAKE_C_FLAGS "${CMAKE_C_FLAGS} -Wl,-q -Wall -O3 -std=gnu99")
set(CMAKE_EXE_LINKER_FLAGS "${CMAKE_EXE_LINKER_FLAGS} -nostdlib")
set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} -std=c++11 -fno-rtti -fno-exceptions")

link_directories(
  ${CMAKE_CURRENT_BINARY_DIR}
)

add_executable(${PROJECT_NAME}
  src/main.c
  src/gui.c
  src/perf.c
  src/activity.c
  src/oc.c
  src/profile.c
)

option(PSVS_DISCOVERY "Enable manual GPU module discovery" OFF)
if(PSVS_DISCOVERY)
  target_sources(${PROJECT_NAME} PRIVATE src/discovery.c)
  target_compile_definitions(${PROJECT_NAME} PRIVATE PSVS_DISCOVERY)
  target_link_libraries(${PROJECT_NAME} SceSysrootForDriver_stub)
endif()

target_link_libraries(${PROJECT_NAME}
  gcc
  taihenForKernel_stub
  taihenModuleUtils_stub
  SceThreadmgrForDriver_stub
  SceSysclibForDriver_stub
  SceSysmemForDriver_stub
  SceProcessmgrForDriver_stub
  SceSysrootForKernel_stub
  SceAppMgrForDriver_stub
  ScePowerForDriver_stub
  SceCtrlForDriver_stub
  SceIofilemgrForDriver_stub
  SceSblAIMgrForDriver_stub
)

vita_create_self(${PROJECT_NAME}.skprx ${PROJECT_NAME}
  UNSAFE
  CONFIG ${CMAKE_SOURCE_DIR}/${PROJECT_NAME}.yml
)

# vita_create_stubs(stubs ${PROJECT_NAME} ${CMAKE_SOURCE_DIR}/${PROJECT_NAME}.yml KERNEL)
