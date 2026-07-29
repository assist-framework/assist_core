#pragma once

#include <assist/core/model/Base.h>
#include <assist/core/model/BaseData.h>

namespace assist::core {



template<class INTERFACE>
class DataInterface : public BaseDataInterface {
public:

    DataInterface(INTERFACE * o,const char * name,const char * help)
    : m_name(name)
    , m_help(help)
    , m_interface(o)
    , m_internal_data(this) {}

    Sentinelle destroySentinelle() const override { return Sentinelle(this); }
    virtual ~DataInterface() {
        DataInterface::destroySentinelle();
    }

    const char * getName() const override { return m_name; }

    const char * getHelp() const override { return m_help; }

    bool canConnect(BaseDataSignal* , std::stringstream* err = nullptr) const override {
        if (err) *err << "Interface cannot be connected" << std::endl;
        return false;
    }

    core::InternalDataContainer & internalData() override { return m_internal_data; }

    std::string getValueString() const override { return ""; }

    std::string getDefaultValueString() const override { return ""; }

    void setValueString(const std::string & ) override {}

    const void * getValueVoid() const override { return m_interface; }

    void * beginEditVoid() override { return m_interface; }

    long getNbModification() const override { return 0; }

    void endEdit() override {}

    void copyVoidValueFromData(BaseData * ) override {}

    void copyVoidValueToData(BaseData * ) const override {}

    const std::type_info& getDataTypeInfo() const override { return typeid(INTERFACE); }

    core::BaseConnectableOwner * getConnectableOwner() const override { return dynamic_cast<core::BaseConnectableOwner *>(m_interface); }

    Iterable<BaseConnectable> connectedTo() const override { return core::makeEmptyIterable<BaseConnectable>(); }

    void connect(BaseDataSignal * ) override {}

    void disconnect(BaseDataSignal * ) override {}

    BaseDataSignal * getLinked() const override { return NULL; }

    bool isLocalValid() const override { return true; }

    bool isConnected(const BaseDataSignal * ) const override { return false; }

    bool updateDataValid() override { return true; }

    const INTERFACE & getValue() const { return *m_interface; }

private:
    const char * m_name;
    const char * m_help;
    INTERFACE * m_interface;
    core::InternalDataContainer m_internal_data;
};

template<class... Interfaces>
class ExposeInterface : public BaseInterfaceContainer, public Interfaces... {
public:

    ExposeInterface(const char * name = "accessor",
                    const char * help = "Accessor to the interface")
        : d_data_interface(this,name,help)
    {}

    BaseDataInterface * getDataInterface() override { return &d_data_interface; }

    const BaseDataInterface * getDataInterface() const override { return &d_data_interface; }

private:
    DataInterface<ExposeInterface<Interfaces...>> d_data_interface;
};

} // namespace assist::core

namespace assist {

template<class Owner, class... Interfaces>
using ExposeInterface = core::ExposeInterface<Owner, Interfaces...>;

}
