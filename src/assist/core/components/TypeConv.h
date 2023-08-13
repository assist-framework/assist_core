#pragma once

#include <assist/core/model/Base.h>
#include <assist/core/model/TaskNode.h>
#include <assist/core/factory/TypeConvFactory.h>
#include <assist/core/model/TaskPolicy.h>

namespace assist::core {
//class TypeConvLink : public BaseDataLinkInOut {
//public:
//    TypeConvLink(const BaseLink::InitLink & init)
//    : BaseDataLinkInOut(init)
//    , m_internalData(this) {
//        init.m_owner->registerInOutputLink(this);
//    }

//    virtual ~TypeConvLink() {
//        if (m_owner)
//            m_owner->unregisterInOutputLink(this);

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

//    bool canConnect(BaseDataContainer * l) override {
//        if (getValueVoid())
//            TypeConvFactory::hasInputOutput(l->getTypeInfo(),getTypeInfo());
//        else
//            return TypeConvFactory::hasInput(l->getTypeInfo());
//    }

//    BaseDataContainer* getDirectLinked() const {
//        return NULL;
//    }

//    void connect(BaseDataContainer * /*l*/) override { }

//    InternalDataContainer & internalData() override { return m_internalData; }

//    const std::type_info & getTypeInfo() const { return typeid(PinConversionType); }

//    bool isValid() const {
//        return false;
//    }

//    const std::string & getName() const {
//        return BaseDataLinkInOut::getName();
//    }

//    std::string getValueString() const {
//        return std::string ("");
//    }

//    void setValueString(const char * str) {

//    }

//    void * getValueVoid() {
//        return NULL;
//    }

//    long getNumberOfModification() const {
//        return 0;
//    }

//    void endEdit() {}

//private:
//    InternalDataContainer m_internalData;
//};

/*!
* \class TypeConv
* \brief Component for type conversion of registered types in factory
*/



class TypeConv : public TaskNode {
public:

    class TypeConvLinkIn : public BaseDataLinkIn {
    public:
        TypeConvLinkIn(const BaseLink::InitLink & init,TypeConv * o)
        : BaseDataLinkIn(init)
        , m_internalData(this)
        , m_conv_owner(o) {
            init.m_owner->registerInputLink(this);
        }

        virtual ~TypeConvLinkIn() {
            if (m_owner)
                m_owner->unregisterInputLink(this);

            disconnect(NULL);
        }

        BaseDataContainer * getLinked() const override { return m_conv_owner->in_getLinked(); }

        void disconnect(BaseDataContainer * l) override { m_conv_owner->in_disconnect(l); }

        bool isConnected() const override { return m_conv_owner->in_isConnected(); }

        bool canConnect(const std::type_info & t) override { return m_conv_owner->in_canConnect(t); }

        void connect(BaseDataContainer * l) override { m_conv_owner->in_connect(l); }

        const std::type_info & getTypeInfo() const override { return m_conv_owner->in_getTypeInfo(); }

        InternalDataContainer & internalData() override { return m_internalData; }

    private:
        InternalDataContainer m_internalData;
        TypeConv * m_conv_owner;
    };

    class TypeConvLinkOut : public BaseDataLinkOut {
    public:
        TypeConvLinkOut(const BaseLink::InitLink & init,TypeConv * o)
        : BaseDataLinkOut(init)
        , m_internalData(this)
        , m_conv_owner(o) {
            init.m_owner->registerOutputLink(this);
        }

        virtual ~TypeConvLinkOut() {
            if (m_owner)
                m_owner->unregisterOutputLink(this);

            disconnect(NULL);
        }

        BaseDataContainer * getLinked() const override { return m_conv_owner->out_getLinked(); }

        void disconnect(BaseDataContainer * l) override { m_conv_owner->out_disconnect(l); }

        bool isConnected() const override { return m_conv_owner->out_isConnected(); }

        bool canConnect(const std::type_info & t) override { return m_conv_owner->out_canConnect(t); }

        void connect(BaseDataContainer * l) override { m_conv_owner->out_connect(l); }

        const std::type_info & getTypeInfo() const override { return m_conv_owner->out_getTypeInfo(); }

        InternalDataContainer & internalData() override { return m_internalData; }

    private:
        InternalDataContainer m_internalData;
        TypeConv * m_conv_owner;
    };

    TypeConvLinkIn d_conv_in;
    TypeConvLinkOut d_conv_out;

    TypeConv()
    : d_conv_in(initLink(&d_conv_in,"in","pin conversion in"),this)
    , d_conv_out(initLink(&d_conv_out,"out","pin conversion out"),this)
    , m_link_in(NULL)
    , m_link_out(NULL) {

//        helper::Scheduler::addScheduler(this, "RTScheduler", std::bind(&RTScheduler::execute,this),d_ellapsed.getValue());

        installTask("Validation", std::bind(&TypeConv::validation,this,std::placeholders::_1))
        .addRequirements(TaskRequirement_Connected::create({&d_conv_in,&d_conv_out}))
        .addInputs(TaskInput_OnTaskValidation::create())
        ;

        installTask("Conversion", std::bind(&TypeConv::conversion,this,std::placeholders::_1))
        .addRequirements(TaskRequirement_Connected::create({&d_conv_in,&d_conv_out}))
        .addCondition(TaskCondition_Lambda::create([this](){ return m_conv_entry!=NULL; }))
        .addInputs(TaskInput_OnModification::create({&d_conv_in}))
        ;
    }

    void validation(core::TaskEvent* ev) {
        m_conv_entry = TypeConvFactory::getEntry(m_link_in->getTypeInfo(),m_link_out->getTypeInfo());

        if (m_conv_entry==NULL) {
            std::cerr << "Cannof find conversion for " <<
                         core::helper::NameDecoder::decodeFullName(m_link_in->getTypeInfo()) <<
                         " and " <<
                         core::helper::NameDecoder::decodeFullName(m_link_out->getTypeInfo()) << std::endl;
        } else conversion(ev);
    }

    void conversion(core::TaskEvent* ) {
        const void * in = m_link_in->getValueVoid();
        void * out = m_link_out->beginEditVoid();

        m_conv_entry->conv(m_link_in->getTypeInfo(),in,
                           m_link_out->getTypeInfo(),out);

        m_link_out->endEdit();
    }

    //////////////////////////////////////////////
    //////////////////// IN  /////////////////////
    //////////////////////////////////////////////
    BaseDataContainer * in_getLinked() const {
        if (BaseDataLink * l = dynamic_cast<BaseDataLink*>(m_link_in)) return l->getLinked();
        return m_link_in;
    }

    void in_disconnect(BaseDataContainer *) {
        if (m_link_in) {
            m_link_in->delListner(&d_conv_in);
            notify_disconnection(&d_conv_in);
            m_link_in = NULL;
        }
    }

    bool in_isConnected() const {
        return in_getLinked() != NULL;
    }

    bool in_canConnect(const std::type_info & t) {
        if (out_isConnected())
            return TypeConvFactory::hasInputOutput(t,out_getLinked()->getTypeInfo());
        else
            return TypeConvFactory::hasInput(t);
    }

    void in_connect(BaseDataContainer * l) {
        if (l==NULL) return;
        if (!in_canConnect(l->getTypeInfo())) return;
        in_disconnect(l);

        m_link_in = l;

        if (m_link_in) {
            m_link_in->addListner(&d_conv_in);
            notify_connection(&d_conv_in);
        }
    }

    const std::type_info & in_getTypeInfo() const {
        return typeid(helper::CastConversionType);
    }

    //////////////////////////////////////////////
    //////////////////// OUT /////////////////////
    //////////////////////////////////////////////
    BaseDataContainer * out_getLinked() const {
        return m_link_out;
    }

    void out_disconnect(BaseDataContainer *) {
        if (m_link_out) {
            m_link_out->delListner(&d_conv_out);
            notify_disconnection(&d_conv_out);
            m_link_out = NULL;
        }
    }

    bool out_isConnected() const {
        return out_getLinked() != NULL;
    }

    bool out_canConnect(const std::type_info & t) {
        if (in_isConnected())
            return TypeConvFactory::hasInputOutput(in_getLinked()->getTypeInfo(),t);
        else
            return TypeConvFactory::hasOutput(t);
    }

    void out_connect(BaseDataContainer * l) {
        if (l==NULL) return;
        if (!out_canConnect(l->getTypeInfo())) return;
        out_disconnect(m_link_out);

        m_link_out = l;

        if (m_link_out) {
            m_link_out->addListner(&d_conv_out);
            notify_connection(&d_conv_out);
        }
    }

    const std::type_info & out_getTypeInfo() const {
        return typeid(helper::CastConversionType);
    }

private:
    BaseDataContainer * m_link_in;
    BaseDataContainer * m_link_out;
    TypeConvFactory::TypeConvEntry::SPtr m_conv_entry;
};

}
