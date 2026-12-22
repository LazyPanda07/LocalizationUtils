#include "LocalizationSourceFileGenerator.h"

#include <MapJsonIterator.h>

void LocalizationSourceFileGenerator::appendCore(std::ostream& cppFile, const std::string& originalLanguage)
{
	cppFile << std::format(R"(#include <unordered_map>
#include <string>
#include <string_view>
#include <cstdint>

using namespace std;

#ifdef __LINUX__
#define LOCALIZATION_API extern "C" __attribute__((visibility("default")))
#else
#define LOCALIZATION_API extern "C" __declspec(dllexport)
#endif

constexpr string_view originalLanguage = "{}";

constexpr string_view nullptrSizeError = "size must be valid address";
constexpr string_view nullptrKeysError = "keys must be valid address";
constexpr string_view nullptrValuesError = "values must be valid address";
constexpr string_view noLanguageError = "Wrong language";
)", originalLanguage);
}

bool LocalizationSourceFileGenerator::appendLanguage(std::ostream& cppFile, const json::JsonParser& dictionary, const std::string& language)
{
	using namespace utility;

	if (!dictionary.getParsedData().size())
	{
		return false;
	}

	std::string result = format(R"(const unordered_map<string, string> {}Dictionary = 
{}
)", language, '{');

	for (const auto& [key, value] : json::MapJsonIterator(dictionary.getParsedData()))
	{
		result += "\t{ \"" + key + "\", \"" + value.get<std::string>() + "\" },\n";
	}

	result.pop_back();
	result.pop_back();

	result += "\n};\n";

	cppFile << result << std::endl;

	return true;
}

void LocalizationSourceFileGenerator::appendDictionaryWithAllLanguages(std::ostream& cppFile, const std::vector<std::string>& languages)
{
	using namespace utility;

	if (languages.empty())
	{
		return;
	}

	std::string result = "const unordered_map<string, const unordered_map<string, string>*> dictionaries = \n{";

	for (const auto& i : languages)
	{
		result += "\t{ \"" + i + "\", &" + i + "Dictionary" + " },\n";
	}

	result.pop_back();
	result.pop_back();

	result += "\n};\n\n";

	cppFile << result;
}

void LocalizationSourceFileGenerator::appendCCFunctions(std::ostream& cppFile)
{
	cppFile << R"(LOCALIZATION_API const char* getLocalizedString(const char* key, const char* language)
{
	auto it = dictionaries.find(language);

	if (it == dictionaries.end())
	{
		return nullptr;
	}

	const unordered_map<string, string>& dictionary = *(it->second);

	auto valueIt = dictionary.find(key);

	if (valueIt == dictionary.end())
	{
		return nullptr;
	}

	return valueIt->second.data();
}

LOCALIZATION_API const char* getOriginalLanguage()
{
	return originalLanguage.data();
}

LOCALIZATION_API bool findLanguage(const char* language)
{
	return dictionaries.contains(language);
}

/**
* @brief Application must call freeDictionariesLanguages to free resources
*/
LOCALIZATION_API const char** getDictionariesLanguages(uint64_t* size)
{
	if (!size)
	{
		return nullptr;
	}

	*size = static_cast<uint64_t>(dictionaries.size());

	const char** result = new const char* [*size];
	auto it = dictionaries.begin();

	for (uint64_t i = 0; i < *size; i++)
	{
		result[i] = it->first.data();

		++it;
	}

	return result;
}

LOCALIZATION_API void freeDictionariesLanguages(const char** data)
{
	delete[] data;
}

/**
* @brief Application must call freeDictionary to free resources
* @return Error description
*/
LOCALIZATION_API const char* getDictionary(const char* language, uint64_t* size, const char*** keys, const char*** values)
{
	if (!size)
	{
		return nullptrSizeError.data();
	}
	
	if (!keys)
	{
		return nullptrKeysError.data();
	}

	if (!values)
	{
		return nullptrValuesError.data();
	}

	auto it = dictionaries.find(language);

	if (it == dictionaries.end())
	{
		return noLanguageError.data();
	}

	const unordered_map<string, string>& dictionary = *(it->second);

	*size = static_cast<uint64_t>(dictionary.size());

	*keys = new const char* [*size];
	*values = new const char* [*size];
	auto valueIt = dictionary.begin();

	for (uint64_t i = 0; i < *size; i++)
	{
		const auto& [key, value] = *valueIt;

		(*keys)[i] = key.data();
		(*values)[i] = value.data();

		++valueIt;
	}

	return nullptr;
}

LOCALIZATION_API void freeDictionary(const char** keys, const char** values)
{
	delete[] keys;
	delete[] values;
}
)";
}

LocalizationSourceFileGenerator::LocalizationSourceFileGenerator(const json::JsonParser& settings) :
	settings(settings)
{
	localizationFolder /= global::startFolder;

	localizationFolder /= folders::localizationFolder;
}

void LocalizationSourceFileGenerator::generate() const
{
	std::vector<std::string> languages = json::utility::JsonArrayWrapper(settings.get<std::vector<json::JsonObject>>(settings::otherLanguagesSetting)).as<std::string>();
	std::filesystem::directory_iterator it(localizationFolder);
	std::filesystem::path intermediateFolder;

	intermediateFolder /= global::startFolder;

	intermediateFolder /= folders::intermediateFolder;

	std::ofstream cppFile(intermediateFolder / files::generatedCPPFile);

	languages.insert(languages.begin(), settings.get<std::string>(settings::originalLanguageSetting));

	LocalizationSourceFileGenerator::appendCore(cppFile, settings.get<std::string>(settings::originalLanguageSetting));

	for (const auto& i : it)
	{
		std::string fileName = i.path().string();

		if (fileName.find(files::metaFile) != std::string::npos)
		{
			continue;
		}

		std::string language = std::string(fileName.begin() + fileName.rfind('_') + 1, fileName.begin() + fileName.rfind('.'));

		if (std::ranges::find(languages, language) == languages.end())
		{
			continue;
		}

		if (!LocalizationSourceFileGenerator::appendLanguage(cppFile, json::JsonParser(std::ifstream(fileName)), language))
		{
			std::erase(languages, language);
		}
	}

	LocalizationSourceFileGenerator::appendDictionaryWithAllLanguages(cppFile, languages);

	LocalizationSourceFileGenerator::appendCCFunctions(cppFile);
}
