#pragma once

#include <string>
#include <iostream>
#include <typeinfo>
#include <cmath>
#include <iostream>
#include <sstream>
#include <vector>
#include <memory>
#include <assist/core/model/nodes/BaseNode.h>
#include <assist/core/model/BaseLinks.h>

namespace assist::core {


class BaseProxy : public InternalDataOwner {
public:
    BaseProxy(core::BaseConnectable * c,BaseNodeContext * owner, const std::string & name)
    : m_owner(owner)
    , m_connectable(c)
    , m_internalData(this)
    , m_multiplex(NULL) {
        setName(name);
    }

    const char * getName() const { return m_name.c_str(); }

    const char * getHelp() const { return "Accessor to internal pin (either in/out or multiplexors)"; }

    const std::type_info& getTypeInfo() const { return typeid(*this); }

    InternalDataContainer & internalData() { return m_internalData; }

    void setName(const std::string & name) { m_name = m_owner->makeUniqueProxyName(name); }

    inline BaseNodeContext * getNodeContext() { return m_owner; }

    inline BaseConnectable* getConnectable() { return m_connectable; }

    bool isMultiplex(BaseMultiplexProxy * m) { return m_multiplex == m; }

    void setMultiplex(BaseMultiplexProxy * m) { m_multiplex = m; }

    BaseMultiplexProxy * getMultiplex() const { return m_multiplex; }

protected:
    std::string m_name;
    BaseNodeContext * m_owner;
    core::BaseConnectable * m_connectable;
    InternalDataContainer m_internalData;
    BaseMultiplexProxy * m_multiplex;

    void unExportInput() { getConnectable()->unExportInput(m_owner); }

    void unExportOutput() { getConnectable()->unExportOutput(m_owner); }
};

class InputProxy : public BaseProxy {
public:
    InputProxy(core::BaseConnectable * c,BaseNodeContext * owner, const std::string & name)
    : BaseProxy(c, owner, name) {}

    void unExport() { unExportInput(); }
};

class OutputProxy : public BaseProxy {
public:
    OutputProxy(core::BaseConnectable * c,BaseNodeContext * owner, const std::string & name)
    : BaseProxy(c, owner,name) {}

    void unExport() { unExportOutput(); }
};

class BaseMultiplexProxy : public core::BaseConnectable {
public:

    BaseMultiplexProxy(BaseNodeContext * owner, const std::string & name)
    : m_owner(owner)
    , m_internalData(this) {
        setName(name);
    }

    Sentinelle destroySentinelle() const override { return Sentinelle(this); }
    virtual ~BaseMultiplexProxy() {
        destroySentinelle();
    }

    const char * getName() const { return m_name.c_str(); }

    const char * getHelp() const { return "Accessor to internal pin (either in/out or multiplexors)"; }

    const std::type_info& getTypeInfo() const { return typeid(*this); }

    InternalDataContainer & internalData() { return m_internalData; }

    virtual const std::type_info& getOwnerTypeInfo() const = 0;

    void setName(const std::string & name) { m_name = m_owner->makeUniqueName(name); }

    BaseConnectableOwner * getConnectableOwner() const override { return m_owner; }

    BaseNodeContext * getNodeContext() const { return m_owner; }

    void unexport() {}

private:
    BaseNodeContext * m_owner;
    InternalDataContainer m_internalData;
    std::string m_name;

protected:

    template<class T>
    inline bool T_canMultiplexInput(T* s) const {
        // std::cout << "step 1 : " << s->getConnectableOwner()->getContainerContext()->getName() << " -- " << m_owner->getName()  << std::endl;
        // if (s->getConnectableOwner()->getContainerContext() != getConnectableOwner()->getContainerContext()) return false;
        // std::cout << "step 2 "  << std::endl;
        auto proxy = getNodeContext()->findExportedAsInput(s);
        if (proxy) return true;
        return s->canExportInputToContext(getNodeContext());
    }

    template<class T>
    inline bool T_isMultiplexedInput(T* s) {
        auto prox = getNodeContext()->findExportedAsInput(s);
        if (prox == NULL) return false;
        return prox->isMultiplex(this);
    }

    template<class T>
    inline void T_addMultiplexInput(T* s) {
        s->exportInput(getNodeContext());
        auto prox = getNodeContext()->findExportedAsInput(s);
        if (!prox) return;
        prox->setMultiplex(this);
    }

    template<class T>
    inline void T_delMultiplexInput(T* s) {
        auto prox = getNodeContext()->findExportedAsInput(s);
        if (!prox) return;
        if (prox->getMultiplex() != this) return;
        prox->setMultiplex(NULL);
    }

    template<class T>
    inline bool T_canMultiplexOutput(T* s) const {
        // if (s->getConnectableOwner()->getContainerContext() != getConnectableOwner()->getContainerContext()) return false;
        auto proxy = getNodeContext()->findExportedAsOutput(s);
        if (proxy) return true;
        return s->canExportOutputToContext(getNodeContext());
    }

    template<class T>
    inline bool T_isMultiplexedOutput(T* s) {
        auto prox = getNodeContext()->findExportedAsOutput(s);
        if (prox == NULL) return false;
        return prox->isMultiplex(this);
    }

    template<class T>
    inline void T_addMultiplexOutput(T* s) {
        s->exportOutput(getNodeContext());
        auto prox = getNodeContext()->findExportedAsOutput(s);
        if (!prox) return;
        prox->setMultiplex(this);
    }

    template<class T>
    inline void T_delMultiplexOutput(T* s) {
        auto prox = getNodeContext()->findExportedAsOutput(s);
        if (!prox) return;
        if (prox->getMultiplex() != this) return;
        prox->setMultiplex(NULL);
    }
};

class BaseMultiplexAccessorInput : public BaseMultiplexProxy {
public:

    BaseMultiplexAccessorInput(BaseNodeContext * owner, const std::string & name)
    : BaseMultiplexProxy(owner,name) {}

    Iterable<BaseConnectable> connectedTo() const override {
        return makeEmptyIterable<BaseConnectable>();
    }

};

class BaseMultiplexAccessorOutput : public BaseMultiplexProxy {
public:

    BaseMultiplexAccessorOutput(BaseNodeContext * owner, const std::string & name)
    : BaseMultiplexProxy(owner,name) {}

    Iterable<BaseConnectable> connectedTo() const override {
        return makeEmptyIterable<BaseConnectable>();
    }

};

class LinkInputMultiplexor : public BaseMultiplexAccessorInput {
public:

    using LinkVariant = std::variant<BaseDataLinkIn*, BaseDataSignal*, BaseDataListInput* >;

    LinkInputMultiplexor(BaseNodeContext * owner,const char * name)
    : BaseMultiplexAccessorInput(owner,name)
    {}

    bool canConnect(core::BaseDataSignal * s) const {
        for (auto p : getNodeContext()->inputProxies()) {
            if (p->getMultiplex() != this) continue;

            if (auto link = dynamic_cast<core::BaseDataLinkIn*>(p->getConnectable())) {
                if (! link->canConnect(s)) return false;
            } else if (auto data = dynamic_cast<core::BaseDataSignal*>(p->getConnectable())) {
                if (! data->canConnect(s)) return false;
            } else if (auto data = dynamic_cast<core::BaseDataListInput*>(p->getConnectable())) {
                if (! data->canConnect(s)) return false;
            } else return false;
        }

        return true;
    }

    void connect(core::BaseDataSignal * s) const {
        for (auto p : getNodeContext()->inputProxies()) {
            if (p->getMultiplex() != this) continue;

            if (auto link = dynamic_cast<core::BaseDataLinkIn*>(p->getConnectable())) {
                link->connect(s);
            } else if (auto data = dynamic_cast<core::BaseDataSignal*>(p->getConnectable())) {
                data->connect(s);
            } else if (auto data = dynamic_cast<core::BaseDataListInput*>(p->getConnectable())) {
                data->connect(s);
            }
        }
    }

    void disconnect(core::BaseDataSignal * s) const {
        for (auto p : getNodeContext()->inputProxies()) {
            if (p->getMultiplex() != this) continue;

            if (auto link = dynamic_cast<core::BaseDataLinkIn*>(p->getConnectable())) {
                link->disconnect(s);
            } else if (auto data = dynamic_cast<core::BaseDataSignal*>(p->getConnectable())) {
                data->disconnect(s);
            } else if (auto data = dynamic_cast<core::BaseDataListInput*>(p->getConnectable())) {
                data->disconnect(s);
            }
        }
    }


    bool canMultiplex(BaseDataSignal * s) const { return T_canMultiplexInput(s); }

    bool isMultiplexed(BaseDataSignal * s) { return T_isMultiplexedInput(s); }

    void addMultiplex(BaseDataSignal * s) { T_addMultiplexInput(s); }

    void delMultiplex(BaseDataSignal * s) { T_delMultiplexInput(s); }

    bool canMultiplex(BaseDataLinkIn* s) const { return T_canMultiplexInput(s); }

    bool isMultiplexed(BaseDataLinkIn* s) { return T_isMultiplexedInput(s); }

    void addMultiplex(BaseDataLinkIn* s) { T_addMultiplexInput(s); }

    void delMultiplex(BaseDataLinkIn* s) { T_delMultiplexInput(s); }

    bool canMultiplex(BaseDataListInput* s) const { return T_canMultiplexInput(s); }

    bool isMultiplexed(BaseDataListInput* s) { return T_isMultiplexedInput(s); }

    void addMultiplex(BaseDataListInput* s) { T_addMultiplexInput(s); }

    void delMultiplex(BaseDataListInput* s) { T_delMultiplexInput(s); }

    const std::type_info& getOwnerTypeInfo() const {  return typeid(*this); }

    bool canExportInput() const override { return true; }

    bool canExportOutput() const override { return false; }

private:
    std::unordered_set<core::InputProxy*> m_multiplex_proxies;

};

class LinkOutputMultiplexor : public BaseMultiplexAccessorOutput {
public:

    using LinkVariant = std::variant<BaseDataLinkOut* >;

    LinkOutputMultiplexor(BaseNodeContext * owner,const char * name)
    : BaseMultiplexAccessorOutput(owner,name)
    {}

    bool canConnect(core::BaseDataSignal * s) const {
        for (auto p : getNodeContext()->inputProxies()) {
            if (p->getMultiplex() != this) continue;

            // if (auto link = dynamic_cast<core::BaseDataLinkIn*>(p->getConnectable())) {
            //     if (! link->canConnect(s)) return false;
            // } else if (auto data = dynamic_cast<core::BaseDataSignal*>(p->getConnectable())) {
            //     if (! data->canConnect(s)) return false;
            // } else if (auto data = dynamic_cast<core::BaseDataListInput*>(p->getConnectable())) {
            //     if (! data->canConnect(s)) return false;
            // } else return false;
        }

        return true;
    }

    void connect(core::BaseDataSignal * s) const {
        for (auto p : getNodeContext()->inputProxies()) {
            if (p->getMultiplex() != this) continue;

            // if (auto link = dynamic_cast<core::BaseDataLinkIn*>(p->getConnectable())) {
            //     link->connect(s);
            // } else if (auto data = dynamic_cast<core::BaseDataSignal*>(p->getConnectable())) {
            //     data->connect(s);
            // } else if (auto data = dynamic_cast<core::BaseDataListInput*>(p->getConnectable())) {
            //     data->connect(s);
            // }
        }
    }

    void disconnect(core::BaseDataSignal * s) const {
        for (auto p : getNodeContext()->inputProxies()) {
            if (p->getMultiplex() != this) continue;

            // if (auto link = dynamic_cast<core::BaseDataLinkIn*>(p->getConnectable())) {
            //     link->disconnect(s);
            // } else if (auto data = dynamic_cast<core::BaseDataSignal*>(p->getConnectable())) {
            //     data->disconnect(s);
            // } else if (auto data = dynamic_cast<core::BaseDataListInput*>(p->getConnectable())) {
            //     data->disconnect(s);
            // }
        }
    }


    bool canMultiplex(BaseDataLinkOut * s) const { return T_canMultiplexOutput(s); }

    bool isMultiplexed(BaseDataLinkOut * s) { return T_isMultiplexedOutput(s); }

    void addMultiplex(BaseDataLinkOut * s) { T_addMultiplexOutput(s); }

    void delMultiplex(BaseDataLinkOut * s) { T_delMultiplexOutput(s); }

    const std::type_info& getOwnerTypeInfo() const override {  return typeid(*this); }

    bool canExportInput() const override { return false; }

    bool canExportOutput() const override { return true; }


private:
    std::unordered_set<core::BaseDataLinkOut*> m_multiplex_link;
};

class SignalInputMultiplexor : public BaseMultiplexAccessorInput {
public:

    using LinkVariant = std::variant<TaskInput_BaseConnectable* >;

    SignalInputMultiplexor(BaseNodeContext * owner,const char * name)
    : BaseMultiplexAccessorInput(owner,name)
    {}

    bool canConnect(BaseSignal * s) const {
        for (auto p : getNodeContext()->inputProxies()) {
            if (p->getMultiplex() != this) continue;

            // if (auto link = dynamic_cast<core::BaseDataLinkIn*>(p->getConnectable())) {
            //     if (! link->canConnect(s)) return false;
            // } else if (auto data = dynamic_cast<core::BaseDataSignal*>(p->getConnectable())) {
            //     if (! data->canConnect(s)) return false;
            // } else if (auto data = dynamic_cast<core::BaseDataListInput*>(p->getConnectable())) {
            //     if (! data->canConnect(s)) return false;
            // } else return false;
        }

        return true;
    }

    void connect(BaseSignal * s) const {
        for (auto p : getNodeContext()->inputProxies()) {
            if (p->getMultiplex() != this) continue;

            // if (auto link = dynamic_cast<core::BaseDataLinkIn*>(p->getConnectable())) {
            //     link->connect(s);
            // } else if (auto data = dynamic_cast<core::BaseDataSignal*>(p->getConnectable())) {
            //     data->connect(s);
            // } else if (auto data = dynamic_cast<core::BaseDataListInput*>(p->getConnectable())) {
            //     data->connect(s);
            // }
        }
    }

    void disconnect(BaseSignal * s) const {
        for (auto p : getNodeContext()->inputProxies()) {
            if (p->getMultiplex() != this) continue;

            // if (auto link = dynamic_cast<core::BaseDataLinkIn*>(p->getConnectable())) {
            //     link->disconnect(s);
            // } else if (auto data = dynamic_cast<core::BaseDataSignal*>(p->getConnectable())) {
            //     data->disconnect(s);
            // } else if (auto data = dynamic_cast<core::BaseDataListInput*>(p->getConnectable())) {
            //     data->disconnect(s);
            // }
        }
    }

    bool canMultiplex(TaskInput_BaseConnectable * s) const { return T_canMultiplexInput(s); }

    bool isMultiplexed(TaskInput_BaseConnectable * s) { return T_isMultiplexedInput(s); }

    void addMultiplex(TaskInput_BaseConnectable * s) { T_addMultiplexInput(s); }

    void delMultiplex(TaskInput_BaseConnectable * s) { T_delMultiplexInput(s); }

    const std::type_info& getOwnerTypeInfo() const {  return typeid(*this);; }

    bool canExportInput() const override { return true; }

    bool canExportOutput() const override { return false; }


private:
    std::unordered_set<TaskInput_BaseConnectable *> m_multiplex_signal;
    std::unordered_set<TaskInput_OnAnySignal::Policy *> m_multiplex_any_signal;
};

class SignalOutputMultiplexor : public BaseMultiplexAccessorOutput {
public:

    using LinkVariant = std::variant<BaseSignalOut* >;

    SignalOutputMultiplexor(BaseNodeContext * owner,const char * name)
    : BaseMultiplexAccessorOutput(owner,name)
    {}

    bool canConnect(TaskInput_BaseConnectable * s) const {
        for (auto p : getNodeContext()->inputProxies()) {
            if (p->getMultiplex() != this) continue;

            // if (auto link = dynamic_cast<core::BaseDataLinkIn*>(p->getConnectable())) {
            //     if (! link->canConnect(s)) return false;
            // } else if (auto data = dynamic_cast<core::BaseDataSignal*>(p->getConnectable())) {
            //     if (! data->canConnect(s)) return false;
            // } else if (auto data = dynamic_cast<core::BaseDataListInput*>(p->getConnectable())) {
            //     if (! data->canConnect(s)) return false;
            // } else return false;
        }

        return true;
    }

    void connect(TaskInput_BaseConnectable * s) const {
        for (auto p : getNodeContext()->inputProxies()) {
            if (p->getMultiplex() != this) continue;

            // if (auto link = dynamic_cast<core::BaseDataLinkIn*>(p->getConnectable())) {
            //     link->connect(s);
            // } else if (auto data = dynamic_cast<core::BaseDataSignal*>(p->getConnectable())) {
            //     data->connect(s);
            // } else if (auto data = dynamic_cast<core::BaseDataListInput*>(p->getConnectable())) {
            //     data->connect(s);
            // }
        }
    }

    void disconnect(TaskInput_BaseConnectable * s) const {
        for (auto p : getNodeContext()->inputProxies()) {
            if (p->getMultiplex() != this) continue;

            // if (auto link = dynamic_cast<core::BaseDataLinkIn*>(p->getConnectable())) {
            //     link->disconnect(s);
            // } else if (auto data = dynamic_cast<core::BaseDataSignal*>(p->getConnectable())) {
            //     data->disconnect(s);
            // } else if (auto data = dynamic_cast<core::BaseDataListInput*>(p->getConnectable())) {
            //     data->disconnect(s);
            // }
        }
    }

    bool canMultiplex(BaseSignalOut * s) const { return T_canMultiplexOutput(s); }

    bool isMultiplexed(BaseSignalOut * s) { return T_isMultiplexedOutput(s); }

    void addMultiplex(BaseSignalOut * s) { T_addMultiplexOutput(s); }

    void delMultiplex(BaseSignalOut * s) { T_delMultiplexOutput(s); }

    const std::type_info& getOwnerTypeInfo() const override {  return typeid(*this); }

    bool canExportInput() const override { return false; }

    bool canExportOutput() const override { return true; }


private:
    std::unordered_set<BaseSignalOut*> m_multiplex_signal;
};

}
