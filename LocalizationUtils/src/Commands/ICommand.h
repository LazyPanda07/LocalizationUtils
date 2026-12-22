#pragma once

#include "headers.h"

namespace commands
{
	namespace interfaces
	{
		class ICommand
		{
		protected:
			const json::JsonParser& settings;

		public:
			ICommand(const json::JsonParser& settings);

			virtual void run() const = 0;

			virtual ~ICommand() = default;
		};
	}
}
