#include "BuildCommand.h"

#include <MapJsonIterator.h>

#include "LocalizationSourceFileGenerator.h"
#include "ReleaseBuildCommand.h"
#include "CMakeFileGenerator.h"

#pragma warning(disable: 4305)

namespace commands
{
	BuildCommand::BuildCommand(const json::JsonParser& settings, const std::string& outputFolder) :
		ICommand(settings),
		outputFolder(global::outputFolder.empty() ? outputFolder : global::outputFolder)
	{
		utility::appendSlash(this->outputFolder);
	}

	void BuildCommand::run() const
	{
		std::filesystem::path intermediateFolder = utility::makePath(global::startFolder, folders::intermediateFolder);
		std::filesystem::path pathToBinariesFolder = utility::makePath(global::startFolder, folders::binariesFolder, (dynamic_cast<const ReleaseBuildCommand*>(this) ? folders::releaseBinariesFolder : folders::debugBinariesFolder));
		std::filesystem::path pathToMetaFile = utility::makePath(global::startFolder, folders::localizationFolder, files::metaFile);
		CMakeFileGenerator cmakeGenerator(settings);
		std::string fileName = cmakeGenerator.getResultName();
		json::JsonParser metaParser = std::ifstream(pathToMetaFile);
		std::string newBuildHash;
		bool isHashUpdated = false;
		std::string_view buildType = dynamic_cast<const ReleaseBuildCommand*>(this) ?
			"Release" :
			"Debug";

		if (!std::filesystem::exists(intermediateFolder))
		{
			std::filesystem::create_directory(intermediateFolder);
		}

		encoding::SHA256 newHash;

		for (const auto& [key, value] : json::MapJsonIterator(metaParser.getParsedData()))
		{
			if (key == utility::buildHashUtilitySetting)
			{
				continue;
			}

			newHash.update(value.get<std::string>());
		}

		newBuildHash = newHash.getHash();
		isHashUpdated =
			!metaParser.contains<std::string>(utility::buildHashUtilitySetting) ||
			newBuildHash != metaParser.get<std::string>(utility::buildHashUtilitySetting);

		std::filesystem::create_directories(pathToBinariesFolder);

		if (!std::filesystem::exists(intermediateFolder / files::generatedCPPFile) || isHashUpdated)
		{
			LocalizationSourceFileGenerator(settings).generate();
		}

		cmakeGenerator.generate(intermediateFolder, pathToBinariesFolder);

		if (isHashUpdated || !std::filesystem::exists(pathToBinariesFolder / fileName))
		{
			using namespace std::string_view_literals;

			if (std::filesystem::exists(intermediateFolder / "build"))
			{
				std::filesystem::remove_all(intermediateFolder / "build");
			}

			std::string build = format("cmake -DCMAKE_BUILD_TYPE={} {} ..", buildType, cmakeGenerator.getGenerator());

			if (system(std::format(R"(cd "{}" && mkdir build && cd build && {} && {} install)"sv, intermediateFolder.string(), build, cmakeGenerator.getMake()).data()))
			{
				std::cerr << "Command error" << std::endl;

				std::exit(1);
			}
		}

		if (outputFolder.size())
		{
			std::filesystem::create_directories(outputFolder);

			std::filesystem::copy
			(
				pathToBinariesFolder / fileName,
				utility::makePath(outputFolder, fileName),
				std::filesystem::copy_options::overwrite_existing
			);
		}

		if (isHashUpdated)
		{
			json::JsonBuilder updateBuilder(metaParser.getParsedData(), CP_UTF8);

			updateBuilder[utility::buildHashUtilitySetting] = move(newBuildHash);

			std::ofstream(pathToMetaFile) << updateBuilder;
		}
	}
}
