#pragma once

#include <set>
#include <map>
#include <string>
#include <iostream>
#include <typeinfo>
#include <limits>
#include <math.h>
#include <iostream>
#include <sstream>
#include <vector>
#include <functional>
#include <memory>

#include <assist/core/model/DataNode.h>
#include <assist/core/model/links/BaseLinks.h>

namespace assist::core {

/// Base class for links
/// Note that a DataNodes do not have internal pointers to BaseDataLink
/// Instead they know which link they have to notify to warn they have been modified
class BaseSignal : public BaseLink {
public:

    BaseSignal(const BaseLink::InitLink & init)
    : BaseLink(init) {}

//    const std::string & getName() const override { return m_name; }

    virtual const std::set<BaseSignal*> & getLinked() const { return m_connectedLinks; }

    virtual bool isConnected(BaseSignal * l) {
		return (m_connectedLinks.find(l)!=m_connectedLinks.end());
    }

    virtual void connect(BaseSignal * l) {
		if(!l) return;
		if(isConnected(l)) return;

		m_connectedLinks.insert(l);
		l->connect(this);
		onConnection(l);
	}

    virtual void disconnect(BaseSignal * l) {
		if(!l) return;
		if(!isConnected(l)) return;

		m_connectedLinks.erase(l);
		 l->disconnect(this);

    }

	virtual bool canConnect(BaseSignal * l) = 0;

	virtual void onConnection(assist::core::BaseSignal *l) = 0;

    inline InternalDataContainer & internalData() { return m_internalData; }

	const std::type_info & getTypeInfo() const { return typeid(BaseSignal); }



protected:

	std::set<BaseSignal*> m_connectedLinks;
};



class SignalIn : public BaseSignal {
public:

    SignalIn(const BaseLink::InitLink & init)
    : BaseSignal(init) {
        init.m_owner->registerSignalIn(this);
	}

//    const std::string & getName() const override { return m_name; }

    virtual ~SignalIn() {
		for(auto sig : m_connectedLinks)
			sig->disconnect(this);
    }

    virtual bool canConnect(BaseSignal * l) override;

    void signalReceived(assist::core::BaseSignal *) {
        m_owner->notify_link(BaseLinkContainer::MODIFICATION, this);
    }

    void onConnection(assist::core::BaseSignal *) override {
        m_owner->notify_link(BaseLinkContainer::CONNECTION, this);
    }

};


class SignalOut : public BaseSignal {
public:

    SignalOut(const BaseLink::InitLink & init)
    : BaseSignal(init) {
        init.m_owner->registerSignalOut(this);
    }

    virtual ~SignalOut() {
		for(auto sig : m_connectedLinks)
			sig->disconnect(this);
    }

	virtual bool canConnect(BaseSignal * l) override;

    virtual void sendSignal() {
		for(auto sig : m_connectedLinks)
			static_cast<SignalIn*>(sig)->signalReceived(this);
    }

    virtual void onConnection(assist::core::BaseSignal * ) override {}

};



}
