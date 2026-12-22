/*
* Run through console with arguments
* argv[0] - System reserved for path to executable
* argv[1] - Path to folder with localization
* argv[2] - Command
* argv[3] - Path to output folder
*/

#include "headers.h"

#include "Runner.h"
#include "Validator.h"

#ifndef __LINUX__
#pragma comment(lib, "JSON.lib")
#pragma comment(lib, "SHA256.lib")
#endif // !__LINUX__

int main(int argc, char** argv)
{
	using namespace std::string_view_literals;

	if (argc <= 2)
	{
		std::cerr << "No commands provided" << std::endl;

		return -1;
	}
	else if (argc == 4)
	{
		global::outputFolder = argv[3];
	}

	global::startFolder = std::filesystem::absolute(argv[1]).string();

	if (!std::filesystem::exists(global::startFolder))
	{
		std::filesystem::create_directories(global::startFolder);
	}

	json::JsonParser settings = std::ifstream(utility::generateSettingsFile());

	Validator validator(settings);

	std::vector<std::string> errors = validator.validate();

	if (errors.size())
	{
		for (const auto& i : errors)
		{
			std::cerr << i << std::endl;
		}

		return -2;
	}

	Runner runner(settings);

	try
	{
		runner.run(argv[2]);
	}
	catch (const std::bad_variant_access&)
	{
		std::cerr << std::format(R"("{}" only accepts string values)"sv, settings::otherLanguagesSetting) << std::endl;

		return -3;
	}
	catch (const std::out_of_range&)
	{
		std::cerr << std::format(R"(Undefined command "{}")"sv, argv[1]) << std::endl;

		return -4;
	}
	catch (const std::runtime_error& e)
	{
		std::cerr << e.what() << std::endl;

		return -5;
	}

	return 0;
}
