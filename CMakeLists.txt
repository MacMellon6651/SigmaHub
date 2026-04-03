cmake_minimum_required(VERSION 3.14)
project(Project_Sigmav2)

set(CMAKE_CXX_STANDARD 17)

# 1. ОБЯЗАТЕЛЬНО: Включаем авто-обработку мета-объектов и РЕСУРСОВ
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON) # Это критически важно для работы с :/
set(CMAKE_AUTOUIC ON)

# Укажи путь к OpenCV
set(OpenCV_DIR "${CMAKE_CURRENT_SOURCE_DIR}/opencv/build")

find_package(Qt6 COMPONENTS Widgets  Network REQUIRED)
find_package(OpenCV REQUIRED)

include_directories(${OpenCV_INCLUDE_DIRS})

# Копирование папки assets остается для фонов (если ты их грузишь через applicationDirPath)
file(COPY "${CMAKE_CURRENT_SOURCE_DIR}/assets" DESTINATION "${CMAKE_CURRENT_BINARY_DIR}")

add_subdirectory(external/QHotkey)

# 2. Добавь сюда файл resources.qrc
add_executable(Project_Sigmav2
    main.cpp
    mainwindow.cpp
    mainwindow.h
    appicon.rc
    resources.qrc # Добавь его сюда!
)

set_target_properties(Project_Sigmav2 PROPERTIES WIN32_EXECUTABLE TRUE)

target_link_libraries(Project_Sigmav2 PRIVATE 
    Qt6::Widgets
    Qt6::Network 
    qhotkey
    ${OpenCV_LIBS} # Не забудь добавить библиотеки OpenCV сюда
)

# В конец CMakeLists.txt
if(MSVC)
    # Для Visual Studio: убираем отладочную информацию из релиза
    set(CMAKE_EXE_LINKER_FLAGS_RELEASE "${CMAKE_EXE_LINKER_FLAGS_RELEASE} /INCREMENTAL:NO /OPT:REF /OPT:ICF")
else()
    # Для MinGW: "раздеваем" бинарник (Strip)
    set(CMAKE_EXE_LINKER_FLAGS_RELEASE "${CMAKE_EXE_LINKER_FLAGS_RELEASE} -s -Wl,--gc-sections")
endif()