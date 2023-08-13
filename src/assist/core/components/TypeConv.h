#pragma once

#include <assist/core/model/Base.h>
#include <assist/core/model/TaskNode.h>
#include <assist/core/factory/TypeConvFactory.h>

namespace assist::core {

class PinConversionType{};

class TypeConvLink : public BaseDataLinkInOut {
public:
    TypeConvLink(const BaseLink::InitLink & init)
    : BaseDataLinkInOut(init)
    , m_internalData(this) {
        init.m_owner->registerInOutputLink(this);
    }

    virtual ~TypeConvLink() {
        if (m_owner)
            m_owner->unregisterInOutputLink(this);

        disconnect();
    }

    BaseDataContainer * getLinked() const override {
        return NULL;
    }

    void disconnect() override {

    }

    bool isConnected() const override {
        return false;
    }

    bool canConnect(BaseDataContainer * l) override {
        return TypeConvFactory::hasInput(l->getTypeInfo());
    }

    BaseDataContainer* getDirectLinked() const {
        return NULL;
    }

    void connect(BaseDataContainer * /*l*/) override { }

    InternalDataContainer & internalData() override { return m_internalData; }

    const std::type_info & getTypeInfo() const { return typeid(PinConversionType); }

    bool isValid() const {
        return false;
    }

    const std::string & getName() const {
        return BaseDataLinkInOut::getName();
    }

    std::string getValueString() const {
        return std::string ("");
    }

    void setValueString(const char * str) {

    }

    void * getValueVoid() {
        return NULL;
    }

    long getNumberOfModification() const {
        return 0;
    }

    void endEdit() {}

private:
    InternalDataContainer m_internalData;
};

//class TypeConvLinkOut : public BaseDataLinkOut {
//public:
//    TypeConvLinkOut(const BaseLink::InitLink & init)
//    : BaseDataLinkOut(init)
//    , m_internalData(this) {
//        init.m_owner->registerOutputLink(this);
//    }

//    virtual ~TypeConvLinkOut() {
//        if (m_owner)
//            m_owner->unregisterOutputLink(this);

//        disconnect();
//    }

//    BaseDataContainer * getLinked() const override {
//        return NULL;
//    }

//    void disconnect() override {

//    }

//    bool isConnected() const override {
//        return false;
//    }

//    bool canConnect(BaseDataContainer * /*l*/) override {
//        return false;
//    }

//    void connect(BaseDataContainer * /*l*/) override { }

//    InternalDataContainer & internalData() override { return m_internalData; }

//    const std::type_info & getTypeInfo() const { return typeid(PinConversionType); }

//private:
//    InternalDataContainer m_internalData;
//};

/*!
* \class TypeConv
* \brief Component for type conversion of registered types in factory
*/

class TypeConv : public TaskNode {
public:

    TypeConvLink d_conv;
//    TypeConvLinkOut d_conv_out;


    TypeConv()
    : d_conv(initLink(&d_conv,"conversion","pin conversion in"))
//    , d_conv_out(initLink(&d_conv_out,"out","pin conversion out"))
    {

//        helper::Scheduler::addScheduler(this, "RTScheduler", std::bind(&RTScheduler::execute,this),d_ellapsed.getValue());

//        installTask("ChangeEllapsed", std::bind(&RTScheduler::changeEllapsed,this,std::placeholders::_1))
//        .addInputs(TaskInput_OnModification::create({&d_ellapsed}));
    }


};

}
