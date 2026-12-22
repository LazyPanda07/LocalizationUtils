#include "CMakeFileGenerator.h"

#include <algorithm>

CMakeFileGenerator::CMakeFileGenerator(const json::JsonParser& settings) :
	settings(settings)
{

}

void CMakeFileGenerator::generate(const std::filesystem::path& pathToIntermediate, const std::filesystem::path& pathToBinaryDir) const
{
	std::ofstream result(pathToIntermediate / "CMakeLists.txt");
	std::string binaryPath = pathToBinaryDir.string();

	replace(binaryPath.begin(), binaryPath.end(), '\\', '/');

	result << "cmake_minimum_required(VERSION 4.0.0)" << std::endl << std::endl;

	result << "set(CMAKE_CXX_STANDARD 20)" << std::endl;
	result << format(R"(set(CMAKE_INSTALL_PREFIX {} CACHE STRING ""))", binaryPath) << std::endl << std::endl;

	result << R"(if (UNIX)
	add_definitions(-D__LINUX__)
endif (UNIX))" << std::endl << std::endl;

	result << std::format("project({})", settings.get<std::string>("fileName")) << std::endl << std::endl;

	result << "add_library(${PROJECT_NAME} SHARED localization.cpp)" << std::endl << std::endl;

	result << "install(TARGETS ${PROJECT_NAME} DESTINATION ${CMAKE_INSTALL_PREFIX})" << std::endl;
}

std::string CMakeFileGenerator::getResultName() const
{
	const std::string& fileName = settings.get<std::string>("fileName");

#ifdef __LINUX__
	return "lib" + fileName + ".so";
#else
	return fileName + ".dll";
#endif // __LINUX__
}

std::string CMakeFileGenerator::getGenerator() const
{
#ifdef __LINUX__
	return "";
#else
	return R"(-G "NMake Makefiles")";
#endif // __LINUX__
}

std::string CMakeFileGenerator::getMake() const
{
#ifdef __LINUX__
	return "make";
#else
	return "nmake";
#endif // __LINUX__
}
