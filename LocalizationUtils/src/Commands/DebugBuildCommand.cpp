#include "DebugBuildCommand.h"

using namespace std;

namespace commands
{
	DebugBuildCommand::DebugBuildCommand(const json::JsonParser& settings) :
		BuildCommand(settings, settings.get<std::string>(settings::debugOutputFolderSetting).empty() ? global::outputFolder : settings.get<std::string>(settings::debugOutputFolderSetting))
	{

	}
}
