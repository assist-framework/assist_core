#pragma once

#include <string>
#include <typeinfo>
#include <cmath>
#include <sstream>
#include <assist/core/model/nodes/BaseNode.h>
#include <assist/core/model/nodes/BaseNodeContext.h>
#include <assist/core/model/BaseLinks.h>
#include <assist/core/model/tasks/TaskInputs.h>
#include <assist/core/model/links/DataOut.h>
#include <assist/core/model/links/Signals.h>

namespace assist::core {

class BaseProxy : public InternalDataOwner, public core::Allocator {
    friend class BaseNodeContext;
public:
    // How the boundary endpoint was introduced, independent from any
    // particular persistence format or AST save decision.
    enum class Origin { Runtime, Component };

    Origin getOrigin() const {
        return m_owner && m_owner->isStaticProxy(this) ? Origin::Component : Origin::Runtime;
    }
    void setOrigin(Origin origin) {
        if (m_owner) m_owner->setProxyStatic(this, origin == Origin::Component);
    }

    BaseProxy(core::BaseConnectable * c,BaseNodeContext * owner, const std::string & name)
        : m_owner(owner)
        , m_connectable(c)
        , m_multiplex(NULL) {
        setName(name);
    }

    Sentinelle destroySentinelle() const override { return Sentinelle(this); }
    ~BaseProxy() override { BaseProxy::destroySentinelle(); }

    const char * getName() const { return m_name.c_str(); }

    const char * getHelp() const { return "Exposes an internal endpoint through the parent block's public interface."; }

    void setName(const std::string & name) { m_name = m_owner->makeUniqueProxyName(name); }

    inline BaseNodeContext * getNodeContext() { return m_owner; }

    inline BaseConnectable* getConnectable() { return m_connectable; }

    bool isMultiplex() { return m_multiplex != NULL; }

    BaseMultiplexProxy * getMultiplex() const { return m_multiplex; }

    const std::type_info& getOwnerTypeInfo() const {
        if (auto c = dynamic_cast<core::BaseDataLinkIn*>(m_connectable)) return c->getDataTypeInfo();
        else if (auto c = dynamic_cast<core::BaseDataLinkOut*>(m_connectable)) return c->getDataTypeInfo();
        else if (auto c = dynamic_cast<core::BaseDataSignal*>(m_connectable)) return c->getDataTypeInfo();
        else if (auto c = dynamic_cast<core::BaseDataListInput*>(m_connectable)) return c->getDataTypeInfo();
        else if (auto c = dynamic_cast<core::BaseDataListOutput*>(m_connectable)) return c->getDataTypeInfo();
        else if (auto c = dynamic_cast<core::BaseDataOut*>(m_connectable)) return c->getDataTypeInfo();
        else if (auto c = dynamic_cast<core::TaskInput_BaseConnectable*>(m_connectable)) return c->getSignalTypeInfo();
        else if (auto c = dynamic_cast<core::BaseSignalOut*>(m_connectable)) return c->getSignalTypeInfo();
        return typeid(*this);
    }

protected:
    std::string m_name;
    BaseNodeContext * m_owner;
    core::BaseConnectable * m_connectable;
    BaseMultiplexProxy * m_multiplex;

    void unExportInput() { getConnectable()->unExportInput(m_owner); }

    void unExportOutput() { getConnectable()->unExportOutput(m_owner); }

    void setMultiplex(BaseMultiplexProxy * m) { m_multiplex = m; }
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

class BaseMultiplexProxy : public InternalDataOwner, public core::Allocator {
public:

    BaseMultiplexProxy(BaseNodeContext * owner, const std::string & name)
    : m_owner(owner)
    {
        setName(name);
    }

    Sentinelle destroySentinelle() const override { return Sentinelle(this); }
    ~BaseMultiplexProxy() override { BaseMultiplexProxy::destroySentinelle(); }

    const char * getName() const { return m_name.c_str(); }

    const char * getHelp() const { return "Combines compatible internal endpoints behind one public block interface."; }

    virtual const std::type_info& getOwnerTypeInfo() const = 0;

    void setName(const std::string & name) { m_name = m_owner->makeUniqueName(name); }

    BaseNodeContext * getNodeContext() const { return m_owner; }

    void unexport() {}

private:
    BaseNodeContext * m_owner;
    std::string m_name;

};


class BaseMultiplexorLinkInputAccessor : public BaseMultiplexProxy {
public:
    BaseMultiplexorLinkInputAccessor(BaseNodeContext * owner,const std::string & name)
    : BaseMultiplexProxy(owner,name) {}

    virtual bool canConnect(BaseDataSignal * s, std::stringstream* err = nullptr) const = 0;
    virtual void connect(BaseDataSignal * s) const = 0;
    virtual void disconnect(BaseDataSignal * s) const = 0;

    virtual bool canMultiplex(BaseDataSignal * s, std::stringstream* err = nullptr) const = 0;
    virtual bool isMultiplexed(BaseDataSignal * s) const = 0;
    virtual bool addMultiplex(BaseDataSignal * s) = 0;
    virtual bool delMultiplex(BaseDataSignal * s) = 0;

    virtual bool canMultiplex(BaseDataLinkIn* s, std::stringstream* err = nullptr) const = 0;
    virtual bool isMultiplexed(BaseDataLinkIn* s) const = 0;
    virtual bool addMultiplex(BaseDataLinkIn* s) = 0;
    virtual bool delMultiplex(BaseDataLinkIn* s) = 0;

    virtual bool canMultiplex(BaseDataListInput* s, std::stringstream* err = nullptr) const = 0;
    virtual bool isMultiplexed(BaseDataListInput* s) const = 0;
    virtual bool addMultiplex(BaseDataListInput* s) = 0;
    virtual bool delMultiplex(BaseDataListInput* s) = 0;

};

class BaseMultiplexorLinkOutputAccessor : public BaseMultiplexProxy {
public:
    BaseMultiplexorLinkOutputAccessor(BaseNodeContext * owner,const std::string & name)
    : BaseMultiplexProxy(owner,name) {}

    virtual bool canConnect(BaseDataSignal * s, std::stringstream* err = nullptr) const = 0;
    virtual void connect(BaseDataSignal * s) const = 0;
    virtual void disconnect(BaseDataSignal * s) const = 0;

    virtual bool canMultiplex(BaseDataLinkOut * s, std::stringstream* err = nullptr) const = 0;
    virtual bool isMultiplexed(BaseDataLinkOut * s) const = 0;
    virtual bool addMultiplex(BaseDataLinkOut * s) = 0;
    virtual bool delMultiplex(BaseDataLinkOut * s) = 0;

    virtual bool canMultiplex(BaseDataListOutput* s, std::stringstream* err = nullptr) const = 0;
    virtual bool isMultiplexed(BaseDataListOutput* s) const = 0;
    virtual bool addMultiplex(BaseDataListOutput* s) = 0;
    virtual bool delMultiplex(BaseDataListOutput* s) = 0;

};

class BaseMultiplexorSignalInputAccessor : public BaseMultiplexProxy {
public:
    BaseMultiplexorSignalInputAccessor(BaseNodeContext * owner,const std::string & name)
    : BaseMultiplexProxy(owner,name) {}

    virtual bool canConnect(BaseInternalSignal * s, std::stringstream* err = nullptr) const = 0;
    virtual void connect(BaseInternalSignal * s) const = 0;
    virtual void disconnect(BaseInternalSignal * s) const = 0;

    virtual bool canMultiplex(TaskInput_BaseConnectable * s, std::stringstream* err = nullptr) const = 0;
    virtual bool isMultiplexed(TaskInput_BaseConnectable * s) const = 0;
    virtual bool addMultiplex(TaskInput_BaseConnectable * s) = 0;
    virtual bool delMultiplex(TaskInput_BaseConnectable * s) = 0;

};

class BaseMultiplexorSignalOutputAccessor : public BaseMultiplexProxy {
public:
    BaseMultiplexorSignalOutputAccessor(BaseNodeContext * owner,const std::string & name)
    : BaseMultiplexProxy(owner,name) {}

    virtual bool canConnect(TaskInput_BaseConnectable * s, std::stringstream* err = nullptr) const = 0;
    virtual void connect(TaskInput_BaseConnectable * s) const = 0;
    virtual void disconnect(TaskInput_BaseConnectable * s) const = 0;

    virtual bool canMultiplex(BaseSignalOut * s, std::stringstream* err = nullptr) const = 0;
    virtual bool isMultiplexed(BaseSignalOut * s) const = 0;
    virtual bool addMultiplex(BaseSignalOut * s) = 0;
    virtual bool delMultiplex(BaseSignalOut * s) = 0;

};

class LinkInputMultiplexor : public BaseMultiplexorLinkInputAccessor {
public:

    LinkInputMultiplexor(BaseNodeContext * owner,const std::string & name)
    : BaseMultiplexorLinkInputAccessor(owner,name)
    {}

    bool canConnect(core::BaseDataSignal * s, std::stringstream* err = nullptr) const override {
        for (auto p : getNodeContext()->inputProxies()) {
            if (p->getMultiplex() != this) continue;

            if (auto link = dynamic_cast<core::BaseDataLinkIn*>(p->getConnectable())) {
                if (! link->canConnect(s,err)) return false;
            } else if (auto data = dynamic_cast<core::BaseDataSignal*>(p->getConnectable())) {
                if (! data->canConnect(s,err)) return false;
            } else if (auto data = dynamic_cast<core::BaseDataListInput*>(p->getConnectable())) {
                if (! data->canConnect(s,err)) return false;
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

    bool canMultiplex(BaseDataSignal * s, std::stringstream* err = nullptr) const override {
        if (s == nullptr) {
            if (err) *err << "Multiplex failed: source signal pointer is null.";
            return false;
        }

        const auto & type = getOwnerTypeInfo();
        if (type != typeid(*this) && s->getDataTypeInfo() != type) {
            if (err) *err << "Multiplex failed: incompatible signal types ("
                          << s->getDataTypeInfo()
                          << " vs "
                          << type
                          << ").";
            return false;
        }

        for (auto l : getLinked()) {
            if (!s->canConnect(l, err)) return false;
        }

        return getNodeContext()->canMultiplexInput(s, this, err);
    }

    bool isMultiplexed(BaseDataSignal * s) const override { return getNodeContext()->isMultiplexedInput(s,this); }

    bool addMultiplex(BaseDataSignal * s) override {
        if (!canMultiplex(s)) return false;
        for (auto l : getLinked()) s->connect(l);
        return getNodeContext()->addMultiplexInput(s,this);
    }

    bool delMultiplex(BaseDataSignal * s) override { return getNodeContext()->delMultiplexInput(s,this); }

    bool canMultiplex(BaseDataLinkIn* s, std::stringstream* err = nullptr) const override {
        if (s == nullptr) {
            if (err) *err << "Multiplex failed: source link pointer is null.";
            return false;
        }

        const auto & type = getOwnerTypeInfo();
        if (type != typeid(*this) && s->getDataTypeInfo() != type) {
            if (err) *err << "Multiplex failed: incompatible link types ("
                          << s->getDataTypeInfo()
                          << " vs "
                          << type
                          << ").";
            return false;
        }

        for (auto l : getLinked()) {
            if (!s->canConnect(l, err)) return false;
        }

        return getNodeContext()->canMultiplexInput(s, this, err);
    }

    bool isMultiplexed(BaseDataLinkIn* s) const override { return getNodeContext()->isMultiplexedInput(s,this); }

    bool addMultiplex(BaseDataLinkIn* s) override {
        if (!canMultiplex(s)) return false;
        for (auto l : getLinked()) s->connect(l);
        return getNodeContext()->addMultiplexInput(s,this);
    }

    bool delMultiplex(BaseDataLinkIn* s) override { return getNodeContext()->delMultiplexInput(s,this); }


    bool canMultiplex(BaseDataListInput* s, std::stringstream* err = nullptr) const override {
        if (s == nullptr) {
            if (err) *err << "Multiplex failed: source list input pointer is null.";
            return false;
        }

        const auto & type = getOwnerTypeInfo();
        if (type != typeid(*this) && s->getDataTypeInfo() != type) {
            if (err) *err << "Multiplex failed: incompatible list input types ("
                          << s->getDataTypeInfo()
                          << " vs "
                          << type
                          << ").";
            return false;
        }

        for (auto l : getLinked()) {
            if (!s->canConnect(l, err)) return false;
        }

        return getNodeContext()->canMultiplexInput(s, this, err);
    }

    bool isMultiplexed(BaseDataListInput* s) const override { return getNodeContext()->isMultiplexedInput(s,this); }

    bool addMultiplex(BaseDataListInput* s) override {
        if (!canMultiplex(s)) return false;
        for (auto l : getLinked()) s->connect(l);
        return getNodeContext()->addMultiplexInput(s,this);
    }

    bool delMultiplex(BaseDataListInput* s) override { return getNodeContext()->delMultiplexInput(s,this); }


    const std::type_info& getOwnerTypeInfo() const override {
        for (auto p : getNodeContext()->inputProxies()) {
            if (p->getMultiplex() != this) continue;

            auto c = p->getConnectable();
            if (auto link = dynamic_cast<core::BaseDataLinkIn*>(c)) return link->getDataTypeInfo();
            else if (auto data = dynamic_cast<core::BaseDataSignal*>(c)) return data->getDataTypeInfo();
            else if (auto data = dynamic_cast<core::BaseDataListInput*>(c)) return data->getDataTypeInfo();
        }
        return typeid(*this);
    }

    std::unordered_set<core::BaseDataSignal *> getLinked() const {
        std::unordered_set<core::BaseDataSignal *> res;
        for (auto p : getNodeContext()->inputProxies()) {
            if (p->getMultiplex() != this) continue;

            for (auto l : p->getConnectable()->connectedTo()) {
                if (auto linked = dynamic_cast<core::BaseDataSignal *>(l))
                    res.insert(linked);
            }
        }
        return res;
    }

};

class LinkOutputMultiplexor : public BaseMultiplexorLinkOutputAccessor {
public:

    LinkOutputMultiplexor(BaseNodeContext * owner,const std::string & name)
    : BaseMultiplexorLinkOutputAccessor(owner,name)
    {}

    bool canConnect(core::BaseDataSignal *s, std::stringstream* err = nullptr) const override {
        if (s == nullptr) {
            if (err) *err << "Connection failed: source signal pointer is null.";
            return false;
        }

        for (auto p : getNodeContext()->outputProxies()) {
            if (p->getMultiplex() != this) continue;

            if (auto link = dynamic_cast<core::BaseDataLinkOut*>(p->getConnectable())) {
                if (!link->canConnect(s, err)) return false;
            } else {
                if (err) *err << "Connection failed: invalid output proxy connectable type.";
                return false;
            }
        }

        return true;
    }

    void connect(core::BaseDataSignal * s) const override {
        for (auto p : getNodeContext()->outputProxies()) {
            if (p->getMultiplex() != this) continue;

            if (auto link = dynamic_cast<core::BaseDataLinkOut*>(p->getConnectable())) {
                link->connect(s);
            }
        }
    }

    void disconnect(core::BaseDataSignal * s) const override {
        for (auto p : getNodeContext()->outputProxies()) {
            if (p->getMultiplex() != this) continue;

            if (auto link = dynamic_cast<core::BaseDataLinkOut*>(p->getConnectable())) {
                link->disconnect(s);
            }
        }
    }

    bool canMultiplex(BaseDataLinkOut *s, std::stringstream* err = nullptr) const override {
        if (s == nullptr) {
            if (err) *err << "Multiplex failed: source link output pointer is null.";
            return false;
        }

        const auto & type = getOwnerTypeInfo();
        if (type != typeid(*this) && s->getDataTypeInfo() != type) {
            if (err) *err << "Multiplex failed: incompatible output link types ("
                          << s->getDataTypeInfo()
                          << " vs "
                          << type
                          << ").";
            return false;
        }

        for (auto l : getLinked()) {
            if (!s->canConnect(l, err)) return false;
        }

        return getNodeContext()->canMultiplexOutput(s, this, err);
    }

    bool isMultiplexed(BaseDataLinkOut * s) const override { return getNodeContext()->isMultiplexedOutput(s,this); }

    bool addMultiplex(BaseDataLinkOut * s) override {
        if (!canMultiplex(s)) return false;
        for (auto l : getLinked()) s->connect(l);
        return getNodeContext()->addMultiplexOutput(s,this);
    }

    bool delMultiplex(BaseDataLinkOut * s) override { return getNodeContext()->delMultiplexOutput(s,this); }

    const std::type_info& getOwnerTypeInfo() const override {
        for (auto p : getNodeContext()->outputProxies()) {
            if (p->getMultiplex() != this) continue;

            if (auto link = dynamic_cast<core::BaseDataLinkOut*>(p->getConnectable()))
                return link->getDataTypeInfo();
        }
        return typeid(*this);
    }

    std::unordered_set<core::BaseDataSignal *> getLinked() const {
        std::unordered_set<core::BaseDataSignal *> res;
        for (auto p : getNodeContext()->outputProxies()) {
            if (p->getMultiplex() != this) continue;

            for (auto l : p->getConnectable()->connectedTo()) {
                if (auto linked = dynamic_cast<core::BaseDataSignal *>(l))
                    res.insert(linked);
            }
        }
        return res;
    }

    bool canMultiplex(BaseDataListOutput* s, std::stringstream* err = nullptr) const override {
        if (s == nullptr) {
            if (err) *err << "Multiplex failed: source list output pointer is null.";
            return false;
        }

        const auto & type = getOwnerTypeInfo();
        if (type != typeid(*this) && s->getDataTypeInfo() != type) {
            if (err) *err << "Multiplex failed: incompatible list output types ("
                     << s->getDataTypeInfo()
                     << " vs "
                     << type
                     << ").";
            return false;
        }

        for (auto l : getLinked()) {
            if (!s->canConnect(l, err)) return false;
        }

        return getNodeContext()->canMultiplexOutput(s, this, err);
    }

    bool isMultiplexed(BaseDataListOutput* s) const override { return getNodeContext()->isMultiplexedOutput(s,this); }

    bool addMultiplex(BaseDataListOutput* s) override {
        if (!canMultiplex(s)) return false;
        for (auto l : getLinked()) s->connect(l);
        return getNodeContext()->addMultiplexOutput(s,this);
    }

    bool delMultiplex(BaseDataListOutput* s) override { return getNodeContext()->delMultiplexOutput(s,this); }

};

class SignalInputMultiplexor : public BaseMultiplexorSignalInputAccessor {
public:

    SignalInputMultiplexor(BaseNodeContext * owner,const std::string & name)
        : BaseMultiplexorSignalInputAccessor(owner,name)
    {}

    bool canConnect(BaseInternalSignal *s, std::stringstream* err = nullptr) const override {
        if (s == nullptr) {
            if (err) *err << "Connection failed: source signal pointer is null.";
            return false;
        }

        for (auto p : getNodeContext()->inputProxies()) {
            if (p->getMultiplex() != this) continue;

            if (auto link = dynamic_cast<core::TaskInput_BaseConnectable*>(p->getConnectable())) {
                if (!link->canConnect(s, err)) return false;
            } else {
                if (err) *err << "Connection failed: invalid input proxy connectable type.";
                return false;
            }
        }

        return true;
    }

    void connect(BaseInternalSignal * s) const override {
        for (auto p : getNodeContext()->inputProxies()) {
            if (p->getMultiplex() != this) continue;

            if (auto link = dynamic_cast<core::TaskInput_BaseConnectable*>(p->getConnectable())) {
                link->connect(s);
            }
        }
    }

    void disconnect(BaseInternalSignal * s) const override {
        for (auto p : getNodeContext()->inputProxies()) {
            if (p->getMultiplex() != this) continue;

            if (auto link = dynamic_cast<core::TaskInput_BaseConnectable*>(p->getConnectable())) {
                link->disconnect(s);
            }
        }
    }

    bool canMultiplex(TaskInput_BaseConnectable *s, std::stringstream* err = nullptr) const override {
        if (s == nullptr) {
            if (err) *err << "Multiplex failed: input connectable pointer is null.";
            return false;
        }

        const auto & type = getOwnerTypeInfo();
        if (type != typeid(*this) && type != typeid(core::TaskInput_OnAnySignal)) {
            if (s->getSignalTypeInfo() != typeid(core::TaskInput_OnAnySignal) && s->getSignalTypeInfo() != type) {
                if (err) {
                    *err << "Multiplex failed: incompatible input connectable types ("
                         << s->getSignalTypeInfo()
                         << " vs "
                         << type
                         << ").";
                }
                return false;
            }
        }

        for (auto l : getLinked()) {
            if (!s->canConnect(l, err)) return false;
        }

        return getNodeContext()->canMultiplexInput(s, this, err);
    }

    bool isMultiplexed(TaskInput_BaseConnectable * s) const override { return getNodeContext()->isMultiplexedInput(s,this); }

    bool addMultiplex(TaskInput_BaseConnectable * s) override {
        if (!canMultiplex(s)) return false;
        for (auto l : getLinked()) s->connect(l);
        return getNodeContext()->addMultiplexInput(s,this);
    }

    bool delMultiplex(TaskInput_BaseConnectable * s) override { return getNodeContext()->delMultiplexInput(s,this); }

    const std::type_info& getOwnerTypeInfo() const override {
        bool any = false;
        for (auto p : getNodeContext()->inputProxies()) {
            if (p->getMultiplex() != this) continue;

            if (auto link = dynamic_cast<core::TaskInput_BaseConnectable*>(p->getConnectable())) {
                if (link->getSignalTypeInfo() == typeid(core::TaskInput_OnAnySignal)) any = true;
                else return link->getSignalTypeInfo();
            }
        }
        if (any) return typeid(core::TaskInput_OnAnySignal);
        return typeid(*this);
    }

    std::unordered_set<core::BaseInternalSignal *> getLinked() const {
        std::unordered_set<core::BaseInternalSignal *> res;
        for (auto p : getNodeContext()->inputProxies()) {
            if (p->getMultiplex() != this) continue;

            auto sin = dynamic_cast<TaskInput_BaseConnectable*>(p->getConnectable());
            if (!sin) continue;


            for (auto l : sin->connectedSignals()) {
                res.insert(l);
            }
        }
        return res;
    }

};

class SignalOutputMultiplexor : public BaseMultiplexorSignalOutputAccessor {
public:

    SignalOutputMultiplexor(BaseNodeContext * owner,const std::string & name)
    : BaseMultiplexorSignalOutputAccessor(owner,name)
    {}

    bool canConnect(TaskInput_BaseConnectable *s, std::stringstream* err = nullptr) const override {
        if (s == nullptr) {
            if (err) *err << "Connection failed: target input connectable pointer is null.";
            return false;
        }

        for (auto p : getNodeContext()->outputProxies()) {
            if (p->getMultiplex() != this) continue;

            if (auto link = dynamic_cast<core::BaseSignalOut*>(p->getConnectable())) {
                if (!link->canConnect(s, err)) return false;
            } else {
                if (err) *err << "Connection failed: invalid output proxy connectable type.";
                return false;
            }
        }

        return true;
    }

    void connect(TaskInput_BaseConnectable * s) const override {
        for (auto p : getNodeContext()->outputProxies()) {
            if (p->getMultiplex() != this) continue;

            if (auto link = dynamic_cast<core::BaseSignalOut*>(p->getConnectable())) {
                link->connect(s);
            }
        }
    }

    void disconnect(TaskInput_BaseConnectable * s) const override {
        for (auto p : getNodeContext()->outputProxies()) {
            if (p->getMultiplex() != this) continue;

            if (auto link = dynamic_cast<core::BaseSignalOut*>(p->getConnectable())) {
                link->disconnect(s);
            }
        }
    }

    bool canMultiplex(BaseSignalOut *s, std::stringstream* err = nullptr) const override {
        if (s == nullptr) {
            if (err) *err << "Multiplex failed: output signal pointer is null.";
            return false;
        }

        const auto & type = getOwnerTypeInfo();
        if (type != typeid(*this) && s->getSignalTypeInfo() != type) {
            if (err) {
                *err << "Multiplex failed: incompatible output signal types ("
                     << s->getSignalTypeInfo()
                     << " vs "
                     << type
                     << ").";
            }
            return false;
        }

        for (auto l : getLinked()) {
            if (!s->canConnect(l, err)) return false;
        }

        return getNodeContext()->canMultiplexOutput(s, this, err);
    }

    bool isMultiplexed(BaseSignalOut * s) const override { return getNodeContext()->isMultiplexedOutput(s,this); }

    bool addMultiplex(BaseSignalOut * s) override {
        if (!canMultiplex(s)) return false;
        for (auto l : getLinked()) s->connect(l);
        return getNodeContext()->addMultiplexOutput(s,this);
    }

    bool delMultiplex(BaseSignalOut * s) override { return getNodeContext()->delMultiplexOutput(s,this); }

    const std::type_info& getOwnerTypeInfo() const override {
        for (auto p : getNodeContext()->outputProxies()) {
            if (p->getMultiplex() != this) continue;

            if (auto s = dynamic_cast<BaseSignalOut*>(p->getConnectable())) {
                return s->getSignalTypeInfo();
            }
        }
        return typeid(*this);
    }

    std::unordered_set<core::TaskInput_BaseConnectable *> getLinked() const {
        std::unordered_set<core::TaskInput_BaseConnectable *> res;
        for (auto p : getNodeContext()->outputProxies()) {
            if (p->getMultiplex() != this) continue;

            for (auto l : p->getConnectable()->connectedTo()) {
                if (auto linked = dynamic_cast<core::TaskInput_BaseConnectable *>(l))
                    res.insert(linked);
            }
        }
        return res;
    }

};

}
