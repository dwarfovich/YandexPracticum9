cmake_minimum_required(VERSION 3.30)
project(MandelbrotFractal  VERSION 1.0.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

if(WIN32)
    list(PREPEND CMAKE_PREFIX_PATH
        "C:/Dev/vcpkg/installed/x64-windows"
    )
endif()

if(CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
    # Не больше одной ошибки за раз
    add_compile_options(-fmax-errors=1)
endif()

if(MSVC)
    # stdexec требует корректного значения __cplusplus и стандартного препроцессора,
    # а количество секций в объектных файлах с sender/receiver шаблонами превышает лимит по умолчанию
    add_compile_options(/Zc:__cplusplus /Zc:preprocessor /permissive- /bigobj /utf-8)
endif()

# Ищем необходимые библиотеки (устанавливаются через vcpkg)
#find_package(GTest REQUIRED)
find_package(GTest CONFIG REQUIRED)
find_package(SFML 3 COMPONENTS Graphics Window System REQUIRED)
find_package(Threads REQUIRED)

# stdexec — header-only библиотека. Забираем только исходники: SOURCE_SUBDIR указывает
# на папку без CMakeLists.txt, поэтому её собственные CMake-скрипты не выполняются
include(FetchContent)
FetchContent_Declare(
    stdexec
    GIT_REPOSITORY https://github.com/NVIDIA/stdexec.git
    GIT_TAG main # This will always pull the latest code from the `main` branch. You may also use a specific release version or tag
    GIT_SHALLOW TRUE
    SOURCE_SUBDIR include
)
FetchContent_MakeAvailable(stdexec)

add_library(stdexec_headers INTERFACE)
target_include_directories(stdexec_headers SYSTEM INTERFACE "${stdexec_SOURCE_DIR}/include")
target_link_libraries(stdexec_headers INTERFACE Threads::Threads)
add_library(STDEXEC::stdexec ALIAS stdexec_headers)

file(GLOB HEADER_FILES "${CMAKE_SOURCE_DIR}/include/*.hpp")
file(GLOB SRC_FILES "${CMAKE_SOURCE_DIR}/src/*.cpp")
list(REMOVE_ITEM SRC_FILES "${CMAKE_SOURCE_DIR}/src/main.cpp")

# Создаём статическую библиотеку
add_library(${PROJECT_NAME}_imp STATIC "${CMAKE_SOURCE_DIR}/src/main.cpp" ${SRC_FILES} ${HEADER_FILES})

# Добавляем в проект используемые сторонние PRIVATE
target_include_directories(${PROJECT_NAME}_imp PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}/include
)
target_link_libraries(${PROJECT_NAME}_imp
    PUBLIC
        STDEXEC::stdexec
        SFML::Graphics
        SFML::Window
        SFML::System
)

# Создаём исполняемый таргет и линкуем к нему статическую библиотеку
add_executable(${PROJECT_NAME} "${CMAKE_SOURCE_DIR}/src/main.cpp")
target_link_libraries(${PROJECT_NAME} PUBLIC ${PROJECT_NAME}_imp)

# Чтобы сгенерированное решение открывалось в Visual Studio сразу на приложении, а не на ALL_BUILD
set_property(DIRECTORY "${CMAKE_SOURCE_DIR}" PROPERTY VS_STARTUP_PROJECT ${PROJECT_NAME})

#
# Тесты
#
# Рекурсивно ищем все используемые в тестах .cpp файлы
file(GLOB TEST_SRC_FILES "${CMAKE_SOURCE_DIR}/tests/*.cpp")

add_executable(${PROJECT_NAME}_tests "${TEST_SRC_FILES}")
target_link_libraries(${PROJECT_NAME}_tests PRIVATE
    ${PROJECT_NAME}_imp
    GTest::gtest
    GTest::gtest_main)

target_include_directories(${PROJECT_NAME}_tests PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}/include)

# Включаем тестирование
enable_testing()
add_test(NAME ${PROJECT_NAME}_tests COMMAND ${PROJECT_NAME}_tests)
