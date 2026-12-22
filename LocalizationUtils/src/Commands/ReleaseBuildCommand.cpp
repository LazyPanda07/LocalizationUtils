#include "ReleaseBuildCommand.h"

namespace commands
{
	ReleaseBuildCommand::ReleaseBuildCommand(const json::JsonParser& settings) :
		BuildCommand(settings, settings.get<std::string>(settings::releaseOutputFolderSetting).empty() ? global::outputFolder : settings.get<std::string>(settings::releaseOutputFolderSetting))
	{

	}
}
