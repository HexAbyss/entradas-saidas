cmake_minimum_required(VERSION 3.21)
project(EntradasSaidas VERSION 1.0.1 LANGUAGES CXX RC)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
find_package(Qt6 6.5 REQUIRED COMPONENTS Widgets Sql)

if(MSVC)
    add_compile_options(/utf-8 /W4)
endif()

add_library(nucleo STATIC src/dados.cpp src/relatorio.cpp src/janela.cpp src/atualizacao.cpp)
target_include_directories(nucleo PUBLIC src)
target_link_libraries(nucleo PUBLIC Qt6::Widgets Qt6::Sql PRIVATE winhttp bcrypt dwmapi uxtheme)
target_compile_definitions(nucleo PUBLIC APP_VERSION="${PROJECT_VERSION}")

# Sem isto, trocar o ícone não recompila o recurso do .exe.
set_source_files_properties(src/app.rc PROPERTIES OBJECT_DEPENDS ${CMAKE_CURRENT_SOURCE_DIR}/src/icone.ico)
add_executable(app WIN32 src/main.cpp src/app.rc)
set_target_properties(app PROPERTIES OUTPUT_NAME EntradasSaidas)
target_link_libraries(app PRIVATE nucleo)

enable_testing()
add_executable(testes tests/testes.cpp)
target_link_libraries(testes PRIVATE nucleo)
foreach(alvo app testes)
    qt_add_resources(${alvo} "${alvo}_recursos" PREFIX "/" BASE src FILES src/icone.ico)
endforeach()
add_test(NAME testes COMMAND testes ${CMAKE_BINARY_DIR}/capturas)
