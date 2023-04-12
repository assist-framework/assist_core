#include <assist/core/model/Base.h>
#include <assist/core/model/links/Signals.h>
#include <assist/core/model/TaskNode.h>

namespace assist::core
{
	bool SignalIn::canConnect(assist::core::BaseSignal *l)
	{

		return (l->getOwner()!=getOwner()) && (dynamic_cast<SignalOut*>(l)!=NULL);
	}

	bool SignalOut::canConnect(assist::core::BaseSignal *l)
	{
		return (l->getOwner()!=getOwner()) && (dynamic_cast<SignalIn*>(l)!=NULL);
	}


	void SignalIn::signalReceived(assist::core::BaseSignal *l)
	{
		m_owner->notify_link(this);
	}

	void SignalIn::onConnection(assist::core::BaseSignal *l)
	{
		m_owner->notify_link(this);

	}


}
