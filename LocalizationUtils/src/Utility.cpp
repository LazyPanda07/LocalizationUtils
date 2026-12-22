#include "Utility.h"

#include <format>
#include <fstream>

#include <MapJsonIterator.h>
#include <JSONBuilder.h>

#include "Constants.h"

namespace utility
{
	std::string getLocalizationUtilsVersion()
	{
		std::string version = "1.3.0";

		return version;
	}

	std::filesystem::path makeLocalizationFile(const std::string& language, const std::filesystem::path& pathToLocalizationFolder, const std::optional<json::JsonBuilder>& localizationData)
	{
		std::filesystem::path fileName = pathToLocalizationFolder / format(global::localizationFile, language);

		if (!std::filesystem::exists(fileName))
		{
			std::ofstream file(fileName);

			if (localizationData)
			{
				file << *localizationData;
			}
			else
			{
				std::ofstream(fileName) << "{}";
			}
		}

		return fileName;
	}

	json::JsonBuilder copyOriginalLanguage(const json::JsonParser& originalLanguageKeys, const std::unordered_set<std::string>& existingKeys)
	{
		json::JsonBuilder result;
		std::unordered_set<std::string>::const_iterator endIterator = existingKeys.end();

		for (const auto& [key, value] : json::MapJsonIterator(originalLanguageKeys.getParsedData()))
		{
			if (existingKeys.find(key) == endIterator)
			{
				using namespace std::string_literals;

				result[key] = ""s;
			}
		}

		return result;
	}

	std::filesystem::path generateSettingsFile()
	{
		using namespace std::string_literals;

		std::filesystem::path pathToSettingsFile = utility::makePath(global::startFolder, global::settingsFile);

		if (std::filesystem::exists(pathToSettingsFile))
		{
			return pathToSettingsFile;
		}

		json::JsonBuilder settingsFile;
		std::vector<json::JsonObject> otherLanguages;

		settingsFile[settings::originalLanguageSetting] = "en"s;
		settingsFile[settings::otherLanguagesSetting] = std::move(otherLanguages);
		settingsFile[settings::debugOutputFolderSetting] = ""s;
		settingsFile[settings::releaseOutputFolderSetting] = ""s;
		settingsFile[settings::fileNameSetting] = "LocalizationData";

		std::ofstream(pathToSettingsFile) << settingsFile;

		return pathToSettingsFile;
	}

	void appendSlash(std::string& source)
	{
		if (source.size() && (source.back() != '/' && source.back() != '\\'))
		{
			source += getSeparator();
		}
	}

	char getSeparator()
	{
#ifdef __LINUX__
		return '/';
#else
		return '\\';
#endif
	}
}
