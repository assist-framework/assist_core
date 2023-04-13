#pragma once

#include <assist/core/model/links/BaseLinks.h>

namespace assist::core {

class BaseDataComposite : public BaseLink {
public:
    BaseDataComposite(const char * name,const char * help)
    : BaseLink(BaseLink::InitLink(name,help,NULL)) {}

    virtual ~BaseDataComposite() {}

    virtual bool canConnect(BaseDataContainer * l) = 0;

    virtual void connect(BaseDataContainer * l) = 0;

    virtual void disconnect(BaseDataContainer * l) = 0;
};

template<class T>
class DataComposite : public BaseDataComposite {
public:

    DataComposite(const char * name,const char * help)
    : BaseDataComposite(name,help) {}

    const std::type_info& getTypeInfo() const override {
        return typeid(DataComposite<T>);
    }

    bool canConnect(BaseDataContainer * l) override {
        return dynamic_cast<DataNode<T>*>(l);
    }

    void connect(BaseDataContainer * l) override {
        auto m_link = dynamic_cast<DataNode<T>*>(l);
        if (m_link) m_connected.insert(m_link);
    }

    void disconnect(BaseDataContainer * l) override {
        auto m_link = dynamic_cast<DataNode<T>*>(l);
        if (m_link) m_connected.erase(m_link);
    }

    virtual std::set<DataNode<T>*> getLinked() const { return m_connected; }

private:
    std::set<DataNode<T>*> m_connected;

};

}

namespace assist {

template<class T>
using DataComposite=core::DataComposite<T>;

}

