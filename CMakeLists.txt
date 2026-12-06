cmake_minimum_required(VERSION 3.15)
project(2D_rigid_body)

# Устанавливаем стандарт C++17 (требование SFML 3)
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Указываем путь к вашей локальной SFML
set(SFML_DIR "${CMAKE_CURRENT_SOURCE_DIR}/libs/SFML/lib/cmake/SFML")

# Ищем SFML без указания конкретной версии, чтобы избежать конфликта проверок
find_package(SFML CONFIG REQUIRED COMPONENTS Graphics Window System)

# Добавляем пути к заголовочным файлам
include_directories("${CMAKE_CURRENT_SOURCE_DIR}/libs/SFML/include")

# Указываем путь к папке с исходниками (в вашем случае это 2D_rigid_body)
set(SRC_DIR ${CMAKE_CURRENT_SOURCE_DIR}/2D_rigid_body)

# Создаем исполняемый файл
add_executable(${PROJECT_NAME} 
    ${SRC_DIR}/2D_rigid_body.cpp
)

# Линкуем библиотеки SFML 3
target_link_libraries(${PROJECT_NAME} 
    SFML::Graphics
    SFML::Window
    SFML::System
)

# Копируем DLL из SFML/bin в папку сборки, чтобы exe запускался
add_custom_command(TARGET ${PROJECT_NAME} POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_if_different
        "${CMAKE_SOURCE_DIR}/libs/SFML/bin/sfml-graphics-3.dll"
        "${CMAKE_SOURCE_DIR}/libs/SFML/bin/sfml-graphics-d-3.dll"
        "${CMAKE_SOURCE_DIR}/libs/SFML/bin/sfml-window-3.dll"
        "${CMAKE_SOURCE_DIR}/libs/SFML/bin/sfml-window-d-3.dll"
        "${CMAKE_SOURCE_DIR}/libs/SFML/bin/sfml-system-3.dll"
        "${CMAKE_SOURCE_DIR}/libs/SFML/bin/sfml-system-d-3.dll"
        "$<TARGET_FILE_DIR:${PROJECT_NAME}>"
)