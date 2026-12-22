#include "Validator.h"

template<json::utility::JsonValues<json::JsonObject> T>
void Validator::checkError(const std::string& setting, std::vector<std::string>& errors) const
{
	using namespace std::string_view_literals;

	if (!settings.contains<T>(setting))
	{
		errors.push_back(std::format(R"(Can't find "{}" setting in "{}")"sv, setting, global::settingsFile));
	}
}

Validator::Validator(const json::JsonParser& settings) :
	settings(settings)
{

}

std::vector<std::string> Validator::validate() const
{
	std::vector<std::string> errors;

	this->checkError<std::string>(settings::originalLanguageSetting, errors);

	this->checkError<std::vector<json::JsonObject>>(settings::otherLanguagesSetting, errors);

	if (global::outputFolder.empty())
	{
		this->checkError<std::string>(settings::debugOutputFolderSetting, errors);

		this->checkError<std::string>(settings::releaseOutputFolderSetting, errors);
	}

	return errors;
}
