#include <assist/core/model/Base.h>
#include <assist/core/model/links/Signals.h>
#include <assist/core/model/TaskNode.h>

namespace assist::core
{
	bool SignalIn::canConnect(assist::core::BaseSignal *l)
	{
		return dynamic_cast<SignalOut*>(l)!=NULL;
	}

	bool SignalOut::canConnect(assist::core::BaseSignal *l)
	{
		return dynamic_cast<SignalIn*>(l)!=NULL;
	}

}
