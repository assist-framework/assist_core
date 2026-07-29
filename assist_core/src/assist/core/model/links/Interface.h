#pragma once

#include <assist/core/model/Base.h>

namespace assist::core {

class BaseDataInterface : public core::BaseDataSignal {
public:

};

template<class INTERFACE>
class DataInterface : public BaseDataInterface {
public:

    DataInterface(INTERFACE * o)
    : m_interface(o)
    , m_internal_data(this) {
        std::cout << "OWNER " << m_interface << std::endl;
    }

    Sentinelle destroySentinelle() const override { return Sentinelle(this); }
    virtual ~DataInterface() {
        DataInterface::destroySentinelle();
    }

    const char * getName() const override { return "accessor"; }

    const char * getHelp() const override { return "Accessor to the component"; }

    bool canConnect(BaseDataSignal* , std::stringstream* err = nullptr) const {
        if (err) *err << "Interface cannot be connected" << std::endl;
        return false;
    }

    core::InternalDataContainer & internalData() {
        m_interface->doThat();
        return m_internal_data;
    }

    std::string getValueString() const { return ""; }

    std::string getDefaultValueString() const { return ""; }

    void setValueString(const std::string & ) {}

    const void * getValueVoid() const {
        m_interface->doThat();
        return m_interface;
    }

    void * beginEditVoid() { return m_interface; }

    long getNbModification() const { return 0; }

    void endEdit() {}

    void copyVoidValueFromData(BaseData * ) {}

    void copyVoidValueToData(BaseData * ) const {}

    const std::type_info& getDataTypeInfo() const { return typeid(INTERFACE); }

    core::BaseConnectableOwner * getConnectableOwner() const { return dynamic_cast<core::BaseConnectableOwner *>(m_interface); }

    Iterable<BaseConnectable> connectedTo() const { return core::makeEmptyIterable<BaseConnectable>(); }

    void connect(BaseDataSignal * ) {}

    void disconnect(BaseDataSignal * ) {}

    BaseDataSignal * getLinked() const { return NULL; }

    bool isLocalValid() const { return true; }

    bool isConnected(const BaseDataSignal * ) const { return false; }

    bool updateDataValid() { return true; }

private:
    INTERFACE * m_interface;
    core::InternalDataContainer m_internal_data;
};

class InterfaceContainer {
public:

    virtual BaseDataInterface * getDataInterface() = 0;

};

template<class REAL_OBJECT,class... Interfaces>
class ExposeInterface : public InterfaceContainer, public Interfaces... {
public:

    ExposeInterface()
    : d_data_interface((REAL_OBJECT*) this)
    {}

    BaseDataInterface * getDataInterface() override { return &d_data_interface; }

private:
    DataInterface<REAL_OBJECT> d_data_interface;
};

} // namespace assist::core

namespace assist {

template<class Owner, class... Interfaces>
using ExposeInterface = core::ExposeInterface<Owner, Interfaces...>;

}
