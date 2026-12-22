#include "ICommand.h"

namespace commands
{
	namespace interfaces
	{
		ICommand::ICommand(const json::JsonParser& settings) :
			settings(settings)
		{

		}
	}
}
