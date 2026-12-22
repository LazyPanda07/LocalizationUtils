#pragma once

#include "headers.h"

class Validator
{
private:
	const json::JsonParser& settings;

private:
	template<json::utility::JsonValues<json::JsonObject> T>
	void checkError(const std::string& setting, std::vector<std::string>& errors) const;

public:
	Validator(const json::JsonParser& settings);

	std::vector<std::string> validate() const;

	~Validator() = default;
};
