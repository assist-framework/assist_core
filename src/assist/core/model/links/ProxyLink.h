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

    bool isMultiplex() { return m_multiplex != NULL; }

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
    inline bool T_canMultiplex(T* s) const {
        if (s->getConnectableOwner()->getContainerContext() != getConnectableOwner()->getContainerContext()) return false;
        auto proxy = getNodeContext()->findExportedAsInput(s);
        if (proxy) return true;
        return s->canExportInputToContext(getNodeContext());
    }

    template<class T>
    inline bool T_isMultiplexed(T* s) const {
        auto prox = getNodeContext()->findExportedAsInput(s);
        if (prox == NULL) return false;
        return prox->isMultiplex();
    }

    template<class T>
    inline void T_addMultiplex(T* s) {
        s->exportInput(getNodeContext());
        auto prox = getNodeContext()->findExportedAsInput(s);
        if (!prox) return;
        prox->setMultiplex(this);
    }

    template<class T>
    inline void T_delMultiplex(T* s) {
        auto prox = getNodeContext()->findExportedAsInput(s);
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

class BaseMultiplexorLinkInputAccessor : public BaseMultiplexAccessorInput {
public:
    BaseMultiplexorLinkInputAccessor(BaseNodeContext * owner,const char * name)
    : BaseMultiplexAccessorInput(owner,name) {}

    virtual bool canConnect(BaseDataSignal * s) const = 0;
    virtual void connect(BaseDataSignal * s) const = 0;
    virtual void disconnect(BaseDataSignal * s) const = 0;

    virtual bool canMultiplex(BaseDataSignal * s) const = 0;
    virtual bool isMultiplexed(BaseDataSignal * s) const = 0;
    virtual void addMultiplex(BaseDataSignal * s) = 0;
    virtual void delMultiplex(BaseDataSignal * s) = 0;

    virtual bool canMultiplex(BaseDataLinkIn* s) const = 0;
    virtual bool isMultiplexed(BaseDataLinkIn* s) const = 0;
    virtual void addMultiplex(BaseDataLinkIn* s) = 0;
    virtual void delMultiplex(BaseDataLinkIn* s) = 0;

    virtual bool canMultiplex(BaseDataListInput* s) const = 0;
    virtual bool isMultiplexed(BaseDataListInput* s) const = 0;
    virtual void addMultiplex(BaseDataListInput* s) = 0;
    virtual void delMultiplex(BaseDataListInput* s) = 0;

};

class BaseMultiplexorLinkOutputAccessor : public BaseMultiplexAccessorOutput {
public:
    BaseMultiplexorLinkOutputAccessor(BaseNodeContext * owner,const char * name)
    : BaseMultiplexAccessorOutput(owner,name) {}

    virtual bool canConnect(BaseDataSignal * s) const = 0;
    virtual void connect(BaseDataSignal * s) const = 0;
    virtual void disconnect(BaseDataSignal * s) const = 0;

    virtual bool canMultiplex(BaseDataLinkOut * s) const = 0;
    virtual bool isMultiplexed(BaseDataLinkOut * s) const = 0;
    virtual void addMultiplex(BaseDataLinkOut * s) = 0;
    virtual void delMultiplex(BaseDataLinkOut * s) = 0;

};

class BaseMultiplexorSignalInputAccessor : public BaseMultiplexAccessorInput {
public:
    BaseMultiplexorSignalInputAccessor(BaseNodeContext * owner,const char * name)
    : BaseMultiplexAccessorInput(owner,name) {}

    virtual bool canConnect(BaseSignal * s) const = 0;
    virtual void connect(BaseSignal * s) const = 0;
    virtual void disconnect(BaseSignal * s) const = 0;

    virtual bool canMultiplex(TaskInput_BaseConnectable * s) const = 0;
    virtual bool isMultiplexed(TaskInput_BaseConnectable * s) const = 0;
    virtual void addMultiplex(TaskInput_BaseConnectable * s) = 0;
    virtual void delMultiplex(TaskInput_BaseConnectable * s) = 0;

};

class BaseMultiplexorSignalOutputAccessor : public BaseMultiplexAccessorOutput {
public:
    BaseMultiplexorSignalOutputAccessor(BaseNodeContext * owner,const char * name)
    : BaseMultiplexAccessorOutput(owner,name) {}

    virtual bool canConnect(TaskInput_BaseConnectable * s) const = 0;
    virtual void connect(TaskInput_BaseConnectable * s) const = 0;
    virtual void disconnect(TaskInput_BaseConnectable * s) const = 0;

    virtual bool canMultiplex(BaseSignalOut * s) const = 0;
    virtual bool isMultiplexed(BaseSignalOut * s) const = 0;
    virtual void addMultiplex(BaseSignalOut * s) = 0;
    virtual void delMultiplex(BaseSignalOut * s) = 0;

};

class LinkInputMultiplexor : public BaseMultiplexorLinkInputAccessor {
public:

    LinkInputMultiplexor(BaseNodeContext * owner,const char * name)
    : BaseMultiplexorLinkInputAccessor(owner,name)
    {}

    bool canConnect(core::BaseDataSignal * s) const override {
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

    void connect(core::BaseDataSignal * s) const override {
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

    void disconnect(core::BaseDataSignal * s) const override {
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


    bool canMultiplex(BaseDataSignal * s) const override { return T_canMultiplex(s); }

    bool isMultiplexed(BaseDataSignal * s) const override { return T_isMultiplexed(s); }

    void addMultiplex(BaseDataSignal * s) override { T_addMultiplex(s); }

    void delMultiplex(BaseDataSignal * s) override { T_delMultiplex(s); }

    bool canMultiplex(BaseDataLinkIn* s) const override { return T_canMultiplex(s); }

    bool isMultiplexed(BaseDataLinkIn* s) const override { return T_isMultiplexed(s); }

    void addMultiplex(BaseDataLinkIn* s) override { T_addMultiplex(s); }

    void delMultiplex(BaseDataLinkIn* s) override { T_delMultiplex(s); }

    bool canMultiplex(BaseDataListInput* s) const override { return T_canMultiplex(s); }

    bool isMultiplexed(BaseDataListInput* s) const override { return T_isMultiplexed(s); }

    void addMultiplex(BaseDataListInput* s) override { T_addMultiplex(s); }

    void delMultiplex(BaseDataListInput* s) override { T_delMultiplex(s); }

    const std::type_info& getOwnerTypeInfo() const override {  return typeid(*this); }

    bool canExportInput() const override { return true; }

    bool canExportOutput() const override { return false; }

private:
    std::unordered_set<core::InputProxy*> m_multiplex_proxies;

};

class LinkOutputMultiplexor : public BaseMultiplexorLinkOutputAccessor {
public:

    LinkOutputMultiplexor(BaseNodeContext * owner,const char * name)
    : BaseMultiplexorLinkOutputAccessor(owner,name)
    {}

    bool canConnect(core::BaseDataSignal * s) const override {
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

    void connect(core::BaseDataSignal * s) const override {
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

    void disconnect(core::BaseDataSignal * s) const override {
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


    bool canMultiplex(BaseDataLinkOut * s) const override { return T_canMultiplex(s); }

    bool isMultiplexed(BaseDataLinkOut * s) const override { return T_isMultiplexed(s); }

    void addMultiplex(BaseDataLinkOut * s) override { T_addMultiplex(s); }

    void delMultiplex(BaseDataLinkOut * s) override { T_delMultiplex(s); }

    const std::type_info& getOwnerTypeInfo() const override {  return typeid(*this); }

    bool canExportInput() const override { return false; }

    bool canExportOutput() const override { return true; }


private:
    std::unordered_set<core::BaseDataLinkOut*> m_multiplex_link;
};

class SignalInputMultiplexor : public BaseMultiplexorSignalInputAccessor {
public:

    SignalInputMultiplexor(BaseNodeContext * owner,const char * name)
    : BaseMultiplexorSignalInputAccessor(owner,name)
    {}

    bool canConnect(BaseSignal * s) const override {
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

    void connect(BaseSignal * s) const override {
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

    void disconnect(BaseSignal * s) const override {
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

    bool canMultiplex(TaskInput_BaseConnectable * s) const override { return T_canMultiplex(s); }

    bool isMultiplexed(TaskInput_BaseConnectable * s) const override { return T_isMultiplexed(s); }

    void addMultiplex(TaskInput_BaseConnectable * s) override { T_addMultiplex(s); }

    void delMultiplex(TaskInput_BaseConnectable * s) override { T_delMultiplex(s); }

    const std::type_info& getOwnerTypeInfo() const override {  return typeid(*this);; }

    bool canExportInput() const override { return true; }

    bool canExportOutput() const override { return false; }


private:
    std::unordered_set<TaskInput_BaseConnectable *> m_multiplex_signal;
    std::unordered_set<TaskInput_OnAnySignal::Policy *> m_multiplex_any_signal;
};

class SignalOutputMultiplexor : public BaseMultiplexorSignalOutputAccessor {
public:

    SignalOutputMultiplexor(BaseNodeContext * owner,const char * name)
    : BaseMultiplexorSignalOutputAccessor(owner,name)
    {}

    bool canConnect(TaskInput_BaseConnectable * s) const override {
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

    void connect(TaskInput_BaseConnectable * s) const override {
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

    void disconnect(TaskInput_BaseConnectable * s) const override {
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

    bool canMultiplex(BaseSignalOut * s) const override { return T_canMultiplex(s); }

    bool isMultiplexed(BaseSignalOut * s) const override { return T_isMultiplexed(s); }

    void addMultiplex(BaseSignalOut * s) override { T_addMultiplex(s); }

    void delMultiplex(BaseSignalOut * s) override { T_delMultiplex(s); }

    const std::type_info& getOwnerTypeInfo() const override {  return typeid(*this); }

    bool canExportInput() const override { return false; }

    bool canExportOutput() const override { return true; }


private:
    std::unordered_set<BaseSignalOut*> m_multiplex_signal;
};

}
