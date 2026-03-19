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
    inline bool T_canMultiplexInput(T* s) const {
        auto proxy = getNodeContext()->findExportedAsInput(s);
        if (proxy) return true;
        return s->canExportInputToContext(getNodeContext());
    }

    template<class T>
    inline bool T_isMultiplexedInput(T* s) const {
        auto prox = getNodeContext()->findExportedAsInput(s);
        if (prox == NULL) return false;
        return prox->getMultiplex() == this;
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
        auto proxy = getNodeContext()->findExportedAsOutput(s);
        if (proxy) return true;
        return s->canExportOutputToContext(getNodeContext());
    }

    template<class T>
    inline bool T_isMultiplexedOutput(T* s) const {
        auto prox = getNodeContext()->findExportedAsOutput(s);
        if (prox == NULL) return false;
        return prox->getMultiplex() == this;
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


    bool canMultiplex(BaseDataSignal * s) const override { return T_canMultiplexInput(s); }

    bool isMultiplexed(BaseDataSignal * s) const override { return T_isMultiplexedInput(s); }

    void addMultiplex(BaseDataSignal * s) override { T_addMultiplexInput(s); }

    void delMultiplex(BaseDataSignal * s) override { T_delMultiplexInput(s); }

    bool canMultiplex(BaseDataLinkIn* s) const override { return T_canMultiplexInput(s); }

    bool isMultiplexed(BaseDataLinkIn* s) const override { return T_isMultiplexedInput(s); }

    void addMultiplex(BaseDataLinkIn* s) override { T_addMultiplexInput(s); }

    void delMultiplex(BaseDataLinkIn* s) override { T_delMultiplexInput(s); }

    bool canMultiplex(BaseDataListInput* s) const override { return T_canMultiplexInput(s); }

    bool isMultiplexed(BaseDataListInput* s) const override { return T_isMultiplexedInput(s); }

    void addMultiplex(BaseDataListInput* s) override { T_addMultiplexInput(s); }

    void delMultiplex(BaseDataListInput* s) override { T_delMultiplexInput(s); }

    const std::type_info& getOwnerTypeInfo() const {  return typeid(*this); }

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


    bool canMultiplex(BaseDataLinkOut * s) const override { return T_canMultiplexOutput(s); }

    bool isMultiplexed(BaseDataLinkOut * s) const override { return T_isMultiplexedOutput(s); }

    void addMultiplex(BaseDataLinkOut * s) override { T_addMultiplexOutput(s); }

    void delMultiplex(BaseDataLinkOut * s) override { T_delMultiplexOutput(s); }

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

    bool canMultiplex(TaskInput_BaseConnectable * s) const override { return T_canMultiplexInput(s); }

    bool isMultiplexed(TaskInput_BaseConnectable * s) const override { return T_isMultiplexedInput(s); }

    void addMultiplex(TaskInput_BaseConnectable * s) override { T_addMultiplexInput(s); }

    void delMultiplex(TaskInput_BaseConnectable * s) override { T_delMultiplexInput(s); }

    const std::type_info& getOwnerTypeInfo() const {  return typeid(*this);; }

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

    bool canMultiplex(BaseSignalOut * s) const override { return T_canMultiplexOutput(s); }

    bool isMultiplexed(BaseSignalOut * s) const override { return T_isMultiplexedOutput(s); }

    void addMultiplex(BaseSignalOut * s) override { T_addMultiplexOutput(s); }

    void delMultiplex(BaseSignalOut * s) override { T_delMultiplexOutput(s); }

    const std::type_info& getOwnerTypeInfo() const override {  return typeid(*this); }

    bool canExportInput() const override { return false; }

    bool canExportOutput() const override { return true; }


private:
    std::unordered_set<BaseSignalOut*> m_multiplex_signal;
};

template<class T>
class TLinkInputMultiplexor : public BaseMultiplexorLinkInputAccessor {
public:
    using LinkVariant = std::variant<DataLinkIn<T>*, ConnectableData<T>*, DataListInput<T>* >;

    TLinkInputMultiplexor(BaseNodeContext * owner,const char * name,const std::list<LinkVariant> & links)
    : BaseMultiplexorLinkInputAccessor(owner,name) {
        for (const auto& v : links) {
            std::visit([this](auto* link) { addInput(link); }, v);
        }
    }

    inline void addInput(DataLinkIn<T> * link) {
        m_multiplex_link.insert(link);
    }

    inline void addInput(ConnectableData<T> * link) {
        m_multiplex_data.insert(link);
    }

    inline void addInput(DataListInput<T> * link) {
        m_multiplex_list.insert(link);
    }


    inline void delInput(DataLinkIn<T> * link) {
        m_multiplex_link.erase(link);
    }

    inline void delInput(ConnectableData<T> * link) {
        m_multiplex_data.erase(link);
    }

    inline void delInput(DataListInput<T> * link) {
        m_multiplex_data.erase(link);
    }

    bool canConnect(BaseDataSignal * s) const override {
        for (auto l : m_multiplex_link)
            if (! l->canConnect(s)) return false;
        for (auto l : m_multiplex_data)
            if (! l->canConnect(s)) return false;
        for (auto l : m_multiplex_list)
            if (! l->canConnect(s)) return false;
        return true;
    }

    void connect(BaseDataSignal * s) const override {
        // if (! validate_connection(s)) return;
        for (auto l : m_multiplex_link) l->connect(s);
        for (auto l : m_multiplex_data) l->connect(s);
        for (auto l : m_multiplex_list) l->connect(s);
    }

    void disconnect(BaseDataSignal * s) const override {
        for (auto l : m_multiplex_link) l->disconnect(s);
        for (auto l : m_multiplex_data) l->disconnect(s);
        for (auto l : m_multiplex_list) l->disconnect(s);
    }

    bool canMultiplex(BaseDataSignal * s) const override {
        return false;
    }

    bool isMultiplexed(BaseDataSignal * s) const override {
        return false;
    }

    void addMultiplex(BaseDataSignal * s) override {

    }

    void delMultiplex(BaseDataSignal * s) override {

    }

    bool canMultiplex(BaseDataLinkIn* s) const override {
        return false;
    }

    bool isMultiplexed(BaseDataLinkIn* s) const override {
        return false;
    }

    void addMultiplex(BaseDataLinkIn* s) override {

    }

    void delMultiplex(BaseDataLinkIn* s) override {

    }

    bool canMultiplex(BaseDataListInput* s) const override {
        return false;
    }

    bool isMultiplexed(BaseDataListInput* s) const override {
        return false;
    }

    void addMultiplex(BaseDataListInput* s) override {

    }

    void delMultiplex(BaseDataListInput* s) override {

    }


    const std::type_info& getOwnerTypeInfo() const override {  return typeid(T); }

    bool canExportInput() const override { return true; }

    bool canExportOutput() const override { return false; }

private:
    std::unordered_set<DataLinkIn<T>*> m_multiplex_link;
    std::unordered_set<ConnectableData<T>*> m_multiplex_data;
    std::unordered_set<DataListInput<T>*> m_multiplex_list;

};

template<class T>
class TSignalInputMultiplexor : public BaseMultiplexorSignalInputAccessor {
public:
    TSignalInputMultiplexor(BaseNodeContext * owner,const char * name, const std::list<TaskInput_BaseConnectable*> & links)
    : BaseMultiplexorSignalInputAccessor(owner,name) {
        for (const auto& v : links) {
            std::visit([this](auto* link) { addInput(link); }, v);
        }
    }

    void addInput(typename TaskInput_OnSignal<T>::Policy* link) { m_multiplex_signal.insert(link); }

    void addInput(TaskInput_OnAnySignal::Policy * link) { m_multiplex_any.insert(link); }

    void delInput(typename TaskInput_OnSignal<T>::Policy * link) { m_multiplex_signal.erase(link); }

    void delInput(TaskInput_OnAnySignal::Policy * link) { m_multiplex_any.erase(link); }

    bool canConnect(BaseSignal * s) const override {
        for (auto l : m_multiplex_signal)
            if (! l->canConnect(s)) return false;
        for (auto l : m_multiplex_any)
            if (! l->canConnect(s)) return false;
        return true;
    }

    void connect(BaseSignal * s) const override {
        for (auto l : m_multiplex_signal) l->connect(s);
        for (auto l : m_multiplex_any) l->connect(s);
    }

    void disconnect(BaseSignal * s) const override {
        for (auto l : m_multiplex_signal) l->disconnect(s);
        for (auto l : m_multiplex_any) l->disconnect(s);
    }

    bool canMultiplex(TaskInput_BaseConnectable * s) const override {
        return false;
    }

    bool isMultiplexed(TaskInput_BaseConnectable * s) const override {
        return false;
    }

    void addMultiplex(TaskInput_BaseConnectable * s) override {

    }

    void delMultiplex(TaskInput_BaseConnectable * s) override {

    }


    const std::type_info& getOwnerTypeInfo() const override {  return typeid(T); }

    bool canExportInput() const override { return true; }

    bool canExportOutput() const override { return false; }

private:
    std::unordered_set<typename TaskInput_OnSignal<T>::Policy *> m_multiplex_signal;
    std::unordered_set<TaskInput_OnAnySignal::Policy *> m_multiplex_any;

};

class TAnySignalInputMultiplexor : public BaseMultiplexorSignalInputAccessor {
public:

    TAnySignalInputMultiplexor(BaseNodeContext * owner,const char * name, const std::list<TaskInput_OnAnySignal::Policy*> & links)
    : BaseMultiplexorSignalInputAccessor(owner,name) {
        for (const auto& v : links) {
            addInput(v);
        }
    }

    void addInput(TaskInput_OnAnySignal::Policy * link) { m_multiplex_any.insert(link); }

    void delInput(TaskInput_OnAnySignal::Policy * link) { m_multiplex_any.erase(link); }

    bool canConnect(BaseSignal * s) const override {
        for (auto l : m_multiplex_any)
            if (! l->canConnect(s)) return false;
        return true;
    }

    void connect(BaseSignal * s) const override {
        for (auto l : m_multiplex_any) l->connect(s);
    }

    void disconnect(BaseSignal * s) const override {
        for (auto l : m_multiplex_any) l->disconnect(s);
    }

    bool canMultiplex(TaskInput_BaseConnectable * s) const override {
        return false;
    }

    bool isMultiplexed(TaskInput_BaseConnectable * s) const override {
        return false;
    }

    void addMultiplex(TaskInput_BaseConnectable * s) override {

    }

    void delMultiplex(TaskInput_BaseConnectable * s) override {

    }

    Iterable<BaseConnectable> connectedTo() const override {
        return makeEmptyIterable<BaseConnectable>();
    }

    const std::type_info& getOwnerTypeInfo() const override {  return typeid(TaskInput_OnAnySignal::Policy); }

    bool canExportInput() const override { return true; }

    bool canExportOutput() const override { return false; }


private:
    std::unordered_set<TaskInput_OnAnySignal::Policy *> m_multiplex_any;
};

template<class T>
class TLinkOutputMultiplexor : public BaseMultiplexorLinkOutputAccessor {
public:
    TLinkOutputMultiplexor(BaseNodeContext * owner,const char * name,const std::list<DataLinkOut<T>*> & links)
        : BaseMultiplexorLinkInputAccessor(owner,name) {
        for (const auto& v : links) {
            addOutput(v);
        }
    }

    inline void addOutput(DataLinkOut<T> * link) {
        m_multiplex_link.insert(link);
    }

    inline void delOutput(DataLinkOut<T> * link) {
        m_multiplex_link.erase(link);
    }

    bool canConnect(BaseDataSignal * s) const override {
        for (auto l : m_multiplex_link)
            if (! l->canConnect(s)) return false;
        return true;
    }

    void connect(BaseDataSignal * s) const override {
        for (auto l : m_multiplex_link) l->connect(s);
    }

    void disconnect(BaseDataSignal * s) const override {
        for (auto l : m_multiplex_link) l->disconnect(s);
    }

    bool canMultiplex(BaseDataLinkOut * s) const override {
        return false;
    }

    bool isMultiplexed(BaseDataLinkOut * s) const override {
        return false;
    }

    void addMultiplex(BaseDataLinkOut * s) override {

    }

    void delMultiplex(BaseDataLinkOut * s) override {

    }

    const std::type_info& getOwnerTypeInfo() const override {  return typeid(T); }

    bool canExportInput() const override { return false; }

    bool canExportOutput() const override { return true; }


private:
    std::unordered_set<DataLinkOut<T>*> m_multiplex_link;
};

template<class T>
class TSignalOutputMultiplexor : public BaseMultiplexorSignalOutputAccessor {
public:

    TSignalOutputMultiplexor(BaseNodeContext * owner,const char * name, const std::list<SignalOut<T>*> & links)
    : BaseMultiplexorSignalInputAccessor(owner,name) {
        for (auto& v : links) {
            addOutput(v);
        }
    }

    void addOutput(SignalOut<T>* link) { m_multiplex_signal.insert(link); }

    void delOutput(SignalOut<T>* link) { m_multiplex_signal.erase(link); }

    bool canConnect(core::TaskInput_BaseConnectable * s) const override {
        for (auto l : m_multiplex_signal)
            if (! l->canConnect(s)) return false;
        return true;
    }

    void connect(core::TaskInput_BaseConnectable * s) const override {
        for (auto l : m_multiplex_signal) l->connect(s);
    }

    void disconnect(core::TaskInput_BaseConnectable * s) const override {
        for (auto l : m_multiplex_signal) l->disconnect(s);
    }

    bool canMultiplex(BaseSignalOut * s) const override {
        return false;
    }

    bool isMultiplexed(BaseSignalOut * s) const override {
        return false;
    }

    void addMultiplex(BaseSignalOut * s) override {

    }

    void delMultiplex(BaseSignalOut * s) override {

    }

    const std::type_info& getOwnerTypeInfo() const override {  return typeid(T); }

    bool canExportInput() const override { return false; }

    bool canExportOutput() const override { return true; }

private:
    std::unordered_set<SignalOut<T>*> m_multiplex_signal;

};


}
