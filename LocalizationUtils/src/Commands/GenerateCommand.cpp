#include "GenerateCommand.h"

#include <MapJsonIterator.h>

namespace commands
{
	void GenerateCommand::start(const std::filesystem::path& localizationFolder, const std::string& originalLanguage, const std::vector<std::string>& otherLanguages) const
	{
		json::JsonBuilder metaBuilder;
		json::JsonBuilder defaultBuilder;

		std::filesystem::create_directory(localizationFolder);

		metaBuilder[originalLanguage] = encoding::SHA256::getHash((std::ostringstream() << std::ifstream(utility::makeLocalizationFile(originalLanguage, localizationFolder)).rdbuf()).str());

		for (const std::string& otherLanguage : otherLanguages)
		{
			metaBuilder[otherLanguage] = encoding::SHA256::getHash((std::ostringstream() << std::ifstream(utility::makeLocalizationFile(otherLanguage, localizationFolder)).rdbuf()).str());
		}

		std::ofstream(localizationFolder / files::metaFile) << metaBuilder;
	}

	json::JsonObject GenerateCommand::updateOtherLanguages(const std::filesystem::path& localizationFolder, const std::vector<std::string>& otherLanguages) const
	{
		json::JsonObject result;
		json::JsonBuilder metaBuilder(json::JsonParser(std::ifstream(localizationFolder / files::metaFile)).getParsedData(), CP_UTF8);

		for (const std::string& otherLanguage : otherLanguages)
		{
			if (!metaBuilder.contains<std::string>(otherLanguage))
			{
				metaBuilder[otherLanguage] = encoding::SHA256::getHash((std::ostringstream() << std::ifstream(utility::makeLocalizationFile(otherLanguage, localizationFolder)).rdbuf()).str());
			}
		}

		std::ofstream(localizationFolder / files::metaFile) << metaBuilder;

		metaBuilder.getObject(result);

		return result;
	}

	void GenerateCommand::repeat(const std::filesystem::path& localizationFolder, const std::string& originalLanguage, const std::vector<std::string>& otherLanguages) const
	{
		std::unordered_map<std::string, std::string> localizationFiles;
		json::JsonParser localizationKeys;
		json::JsonParser metaParser(this->updateOtherLanguages(localizationFolder, otherLanguages));

		for (const auto& it : std::filesystem::directory_iterator(localizationFolder))
		{
			std::string fileName = it.path().string();

			if (fileName.find(files::metaFile) != std::string::npos)
			{
				continue;
			}

			std::string language = std::string(fileName.begin() + fileName.rfind('_') + 1, fileName.begin() + fileName.rfind('.'));

			localizationFiles.try_emplace(std::move(language), std::move(fileName));
		}

		if (localizationFiles.find(originalLanguage) == localizationFiles.end())
		{
			localizationKeys.setJSONData((std::ostringstream() << std::ifstream(utility::makeLocalizationFile(originalLanguage, localizationFolder)).rdbuf()).str());
		}
		else
		{
			std::string pathToOriginalLanguageLocalizationFile = (localizationFolder / global::localizationFile).string();

			localizationKeys.setJSONData((std::ostringstream() << std::ifstream(vformat(pathToOriginalLanguageLocalizationFile, make_format_args(originalLanguage))).rdbuf()).str());
		}

		localizationFiles.erase(originalLanguage);

		if (otherLanguages.size() != localizationFiles.size())
		{
			for (const std::string& otherLanguage : otherLanguages)
			{
				if (localizationFiles.find(otherLanguage) == localizationFiles.end())
				{
					utility::makeLocalizationFile(otherLanguage, localizationFolder, utility::copyOriginalLanguage(localizationKeys));
				}
			}
		}

		const std::string& previousHash = metaParser.get<std::string>(originalLanguage);
		encoding::SHA256 currentHash;
		std::unordered_map<std::string, std::string> updatedHashes;
		json::JsonBuilder updateMetaBuilder(metaParser.getParsedData(), CP_UTF8);

		for (const auto& [key, value] : json::MapJsonIterator(localizationKeys.getParsedData()))
		{
			currentHash.update(key);
		}

		if (currentHash.getHash() != previousHash)
		{
			updateMetaBuilder[originalLanguage] = currentHash.getHash();

			for (const std::string& otherLanguage : otherLanguages)
			{
				const std::string& pathToCurrentFile = localizationFiles[otherLanguage];
				json::JsonParser languageParser = std::ifstream(pathToCurrentFile);
				std::unordered_set<std::string> existingKeys;
				std::vector<std::pair<const std::string*, const std::string*>> values;

				existingKeys.reserve(languageParser.getParsedData().size());
				values.reserve(languageParser.getParsedData().size());

				for (const auto& [keyLanguage, valueLanguage] : json::MapJsonIterator(languageParser.getParsedData()))
				{
					const std::string& key = *existingKeys.insert(keyLanguage).first;

					values.emplace_back(&key, &valueLanguage.get<std::string>());
				}

				json::JsonBuilder updateBuilder = utility::copyOriginalLanguage(localizationKeys, existingKeys);

				for (const auto& [key, value] : values)
				{
					updateBuilder[*key] = *value;
				}

				if (!updateBuilder.getObject().is<std::nullptr_t>())
				{
					std::ofstream(pathToCurrentFile) << updateBuilder;
				}

				updatedHashes[otherLanguage] = encoding::SHA256::getHash((std::ostringstream() << std::ifstream(pathToCurrentFile).rdbuf()).str());
			}
		}
		else
		{
			for (const auto& i : otherLanguages)
			{
				std::string checkHash = encoding::SHA256::getHash((std::ostringstream() << std::ifstream(localizationFiles[i]).rdbuf()).str());

				if (metaParser.contains<std::string>(i) && checkHash == metaParser.get<std::string>(i))
				{
					continue;
				}

				updatedHashes[i] = move(checkHash);
			}
		}

		for (auto& [language, hash] : updatedHashes)
		{
			updateMetaBuilder[language] = move(hash);
		}

		std::ofstream(localizationFolder / files::metaFile) << updateMetaBuilder;
	}

	GenerateCommand::GenerateCommand(const json::JsonParser& settings) :
		ICommand(settings)
	{

	}

	void GenerateCommand::run() const
	{
		const std::string& originalLanguage = settings.get<std::string>(settings::originalLanguageSetting);
		std::vector<std::string> otherLanguages = json::utility::JsonArrayWrapper(settings.get<std::vector<json::JsonObject>>(settings::otherLanguagesSetting)).as<std::string>();
		std::filesystem::path localizationFolder = utility::makePath(global::startFolder, folders::localizationFolder);

		if (!std::filesystem::exists(localizationFolder))
		{
			this->start(localizationFolder, originalLanguage, otherLanguages);
		}
		else
		{
			if (!std::filesystem::exists(localizationFolder / files::metaFile))
			{
				this->start(localizationFolder, originalLanguage, otherLanguages);
			}

			this->repeat(localizationFolder, originalLanguage, otherLanguages);
		}
	}
}
