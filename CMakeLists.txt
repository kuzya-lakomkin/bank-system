cmake_minimum_required(VERSION 3.16)
project(bank_system)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)
set(CMAKE_AUTOUIC ON)

# Поиск Qt6
find_package(Qt6 REQUIRED COMPONENTS 
    Core 
    Widgets 
    Sql
    Gui
    PrintSupport
)

# Добавление исходных файлов
set(SOURCES
    main.cpp
    src/Bank.cpp
    src/FileManager.cpp
    src/Database.cpp
    src/BankDAO.cpp
    src/AuthManager.cpp
    src/User.cpp
    src/SqlManager.cpp
    src/MainWindow.cpp
    src/DialogAuth.cpp
)

set(HEADERS
    src/Bank.h
    src/FileManager.h
    src/Database.h
    src/BankDAO.h
    src/AuthManager.h
    src/User.h
    src/SqlManager.h
    src/MainWindow.h
    src/DialogAuth.h
)

# Добавление ресурсов (если есть)
set(RESOURCES "")
if(EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/resources/icons.qrc")
    list(APPEND RESOURCES resources/icons.qrc)
else()
    message(WARNING "Файл ресурсов resources/icons.qrc не найден — собираем без ресурсов.")
endif()

# Создание исполняемого файла
add_executable(${PROJECT_NAME} ${SOURCES} ${HEADERS} ${RESOURCES})

# Настройка путей для include файлов
target_include_directories(${PROJECT_NAME} PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}
    ${CMAKE_CURRENT_SOURCE_DIR}/src
)

# Подключение библиотек Qt
target_link_libraries(${PROJECT_NAME}
    Qt6::Core
    Qt6::Widgets
    Qt6::Sql
    Qt6::Gui
    Qt6::PrintSupport
)

# Копирование SQL файла в директорию сборки
configure_file(init.sql ${CMAKE_CURRENT_BINARY_DIR}/init.sql COPYONLY)

# Проверка существования PostgreSQL
find_package(PostgreSQL)
if(PostgreSQL_FOUND)
    message(STATUS "PostgreSQL найден, версия: ${PostgreSQL_VERSION}")
    target_link_libraries(${PROJECT_NAME} PostgreSQL::PostgreSQL)
else()
    message(WARNING "PostgreSQL не найден. Функции базы данных могут не работать.")
endif()

# Установка путей установки
install(TARGETS ${PROJECT_NAME} DESTINATION /usr/local/bin)
install(FILES init.sql DESTINATION /usr/local/share/bank_system)

message(STATUS "Конфигурация завершена успешно")
