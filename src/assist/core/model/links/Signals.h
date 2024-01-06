#pragma once

#include <set>
#include <map>
#include <string>
#include <iostream>
#include <typeinfo>
#include <limits>
#include <cmath>
#include <iostream>
#include <sstream>
#include <vector>
#include <functional>
#include <memory>

#include <assist/core/model/links/BaseLinks.h>
#include <assist/core/model/BaseData.h>

namespace assist::core {

/// Base class for links
/// Note that a DataNodes do not have internal pointers to BaseDataLink
/// Instead they know which link they have to notify to warn they have been modified
class SignalIn : public BaseConnectableLink, public DataDeleteListener {
public:
    typedef std::shared_ptr<SignalIn> SPtr;
    typedef std::weak_ptr<SignalIn> WPtr;

    SignalIn(const BaseLink::InitLink & init)
    : BaseConnectableLink(init)
    , m_internalData(this) {
        init.m_owner->registerInputSignal(this);
    }

    virtual ~SignalIn() {
        if (m_owner)
            m_owner->unregisterInputSignal(this);

        std::vector<BaseDataContainer*> connected = m_connectedLinks;
        for (auto it=connected.cbegin();it!=connected.cend();it++) {
            disconnect(*it);
        }
    }

    virtual const std::vector<BaseDataContainer*> & getLinked() const { return m_connectedLinks; }

    bool isConnected(BaseDataContainer * l) {
        return hasData(l);
    }

    bool hasData(const BaseDataContainer * l) override {
        for (unsigned i=0;i<m_connectedLinks.size();i++) {
            if (m_connectedLinks[i] == l) return true;
        }

        return false;
    }

    void add_task_on_event(const std::type_info * info, Base * i,LocalTask* t) override {
        for (auto it = m_connectedLinks.cbegin();it!=m_connectedLinks.cend();it++) {
            (*it)->add_task_on_event(info,i,t);
        }
    }

    void del_task_on_event(const std::type_info * info, Base * i,LocalTask* t) override {
        for (auto it = m_connectedLinks.cbegin();it!=m_connectedLinks.cend();it++) {
            (*it)->del_task_on_event(info,i,t);
        }
    }

    void connect(BaseDataContainer * l) override {
        if (l==NULL) return;
        if(!canConnect(l->getTypeInfo())) return;
        if (isConnected(l)) return;

        l->addListner(this);
        m_connectedLinks.push_back(l);

        if (m_owner) m_owner->notify_connection(this);
    }

    void disconnect(BaseDataContainer * l) {
        if(!l) return;

        for (unsigned i=0;i<m_connectedLinks.size();i++) {
            if (m_connectedLinks[i] == l) {
                l->delListner(this);
                if (m_owner) m_owner->notify_disconnection(this);
                m_connectedLinks.erase(m_connectedLinks.begin()+i);
                break;
            }
        }
    }

    bool canConnect(const std::type_info & ) override {
        return true;
    }

    inline InternalDataContainer & internalData() { return m_internalData; }

    const std::type_info & getTypeInfo() const { return typeid(SignalIn); }

    virtual const char * getType() { return "signal"; }

    unsigned size() { return m_connectedLinks.size(); }

    const BaseDataContainer * getValue(unsigned id) {
        return m_connectedLinks[id];
    }

    void notify_data_deleted(BaseDataContainer * l) override {
        disconnect(l);
    }

    void save_connection(core::helper::TreeElement::SPtr ) override;

    bool load_connection(core::helper::TreeElement::SPtr ) override;

protected:
    std::vector<BaseDataContainer*> m_connectedLinks;
    std::vector<unsigned> m_castId;

    InternalDataContainer m_internalData;
};


}

namespace assist {

using SignalIn=core::SignalIn;

}
