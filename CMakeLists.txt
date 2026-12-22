cmake_minimum_required(VERSION 4.0.0)

set(CMAKE_CXX_STANDARD 20)

if (UNIX)
	add_definitions(-D__LINUX__)
endif (UNIX)

project(LocalizationUtils VERSION 1.3.1)

add_executable(
	${PROJECT_NAME}
	LocalizationUtils/src/LocalizationSourceFileGenerator.cpp
	LocalizationUtils/src/CMakeFileGenerator.cpp
	LocalizationUtils/src/Main.cpp
	LocalizationUtils/src/Runner.cpp
	LocalizationUtils/src/Utility.cpp
	LocalizationUtils/src/Validator.cpp
	LocalizationUtils/src/Commands/BuildCommand.cpp
	LocalizationUtils/src/Commands/DebugBuildCommand.cpp
	LocalizationUtils/src/Commands/GenerateCommand.cpp
	LocalizationUtils/src/Commands/ICommand.cpp
	LocalizationUtils/src/Commands/ReleaseBuildCommand.cpp
)

if (DEFINED ENV{MARCH} AND NOT "$ENV{MARCH}" STREQUAL "")
	target_compile_options(${PROJECT_NAME} PRIVATE -march=$ENV{MARCH})
endif()

add_subdirectory(JSON)
add_subdirectory(SHA256)

target_include_directories(
	${PROJECT_NAME} PRIVATE
	LocalizationUtils/src/
	JSON/include/
	SHA256/include/
)

target_link_libraries(
	${PROJECT_NAME}
	JSON
	SHA256
)

install(TARGETS ${PROJECT_NAME} DESTINATION ${CMAKE_INSTALL_PREFIX})
install(FILES LocalizationUtils/localization_utils_settings.json DESTINATION ${CMAKE_INSTALL_PREFIX})
