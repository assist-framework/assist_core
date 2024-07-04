#pragma once

#include <assist/core/model/Base.h>
#include <assist/core/model/TaskNode.h>
#include <assist/core/factory/TypeConvFactory.h>
#include <assist/core/model/TaskPolicy.h>

namespace assist::core {

/*!
* \class TypeConv
* \brief Component for type conversion of registered types in factory
*/

class TypeConv : public TaskNode {
public:

    class TypeConvLink : public BaseDataLinkInOut {
    public:
        TypeConvLink(const BaseLink::InitLink & init,TypeConv * o)
        : BaseDataLinkInOut(init)
        , m_internalData(this)
        , m_conv_owner(o) {
            init.m_owner->registerInOutputLink(this);
        }

        virtual ~TypeConvLink() {
            if (m_owner)
                m_owner->unregisterInOutputLink(this);

            delInput(NULL);
            delOutput(NULL);
        }

//        BaseDataContainer * getLinked() const override { return m_conv_owner->in_getLinked(); }

        void addDataInput(BaseDataContainer * l) override { m_conv_owner->in_connect(l); }

        void addDataOutput(BaseDataContainer * l) override { m_conv_owner->out_connect(l); }

        void delDataInput(BaseDataContainer * l) override { m_conv_owner->in_disconnect(l); }

        void delDataOutput(BaseDataContainer * l) override { m_conv_owner->out_disconnect(l); }

        bool hasInput() const override { return m_conv_owner->in_isConnected(); }

        bool hasOutput() const override { return m_conv_owner->out_isConnected(); }

        long getNumberOfModification() const { return 0; }

        BaseDataContainer * getLinked() const { return NULL; }

        void getInput(std::vector<BaseConnectable *> & c) const override {
            c.push_back(m_conv_owner->in_getLinked());
        }

        void getOutput(std::vector<BaseConnectable *> & c) const override {
            c.push_back(m_conv_owner->out_getLinked());
        }

        bool canAddInput(BaseConnectable * t) override { return m_conv_owner->in_canConnect(t); }

        bool canAddOutput(BaseConnectable * t) override { return m_conv_owner->out_canConnect(t); }

        const std::type_info & getTypeInfo() const override { return typeid(core::helper::CastConversionType); }

        InternalDataContainer & internalData() override { return m_internalData; }

        std::string getValueString() const override { return "TypeConv"; }

        bool isValid() const override { return true; }

        void setValueString(const char * ) override {}

        void * beginEditVoid() override { return NULL; }

        const void * getValueVoid() const override { return NULL; }

        void endEdit() override {}


    private:
        InternalDataContainer m_internalData;
        TypeConv * m_conv_owner;
    };

//    class TypeConvLinkOut : public BaseDataLinkOut {
//    public:
//        TypeConvLinkOut(const BaseLink::InitLink & init,TypeConv * o)
//        : BaseDataLinkOut(init)
//        , m_internalData(this)
//        , m_conv_owner(o) {
//            init.m_owner->registerOutputLink(this);
//        }

//        virtual ~TypeConvLinkOut() {
//            if (m_owner)
//                m_owner->unregisterOutputLink(this);

//            doDisconnect(NULL);
//        }

//        void getConnected(std::vector<BaseConnectable *> & c) const override {
//            c.push_back(m_conv_owner->out_getLinked());
//        }

//        BaseDataContainer * getLinked() const override { return m_conv_owner->out_getLinked(); }

//        void doConnect(BaseDataContainer * l) override { m_conv_owner->out_connect(l); }

//        void doDisconnect(BaseDataContainer * l) override { m_conv_owner->out_disconnect(l); }

//        bool isConnected() const override { return m_conv_owner->out_isConnected(); }

//        bool canConnect(const std::type_info & t) override { return m_conv_owner->out_canConnect(t); }

//        const std::type_info & getTypeInfo() const override { return typeid(core::helper::CastConversionType); }

//        InternalDataContainer & internalData() override { return m_internalData; }

//    private:
//        InternalDataContainer m_internalData;
//        TypeConv * m_conv_owner;
//    };

    TypeConvLink d_conv;

    TypeConv()
    : d_conv(initLink(&d_conv,"conv","pin conversion in"),this)
    , m_link_in(NULL)
    , m_link_out(NULL) {

//        helper::Scheduler::addScheduler(this, "RTScheduler", std::bind(&RTScheduler::execute,this),d_ellapsed.getValue());

        installTask("Validation", std::bind(&TypeConv::validation,this,std::placeholders::_1))
        .addRequirements(TaskRequirement_Connected::create({&d_conv}))
        .addInputs(TaskInput_OnTaskValidation::create())
        ;

        installTask("Conversion", std::bind(&TypeConv::conversion,this,std::placeholders::_1))
        .addRequirements(TaskRequirement_Connected::create({&d_conv}))
//        .addCondition(TaskCondition_Lambda::create([this](){ return m_conv_entry!=NULL; }))
        .addInputs(TaskInput_OnModification::create({&d_conv}))
        ;
    }

    void validation(core::TaskEvent* ev) {
        if (m_link_in==NULL) return;
        if (m_link_out==NULL) return;
        m_conv_entry = TypeConvFactory::getEntry(m_link_in->getTypeInfo(),m_link_out->getTypeInfo());

        if (m_conv_entry==NULL) {
            std::cerr << "Cannot find conversion for " <<
                         core::helper::NameDecoder::decodeFullName(m_link_in->getTypeInfo()) <<
                         " and " <<
                         core::helper::NameDecoder::decodeFullName(m_link_out->getTypeInfo()) << std::endl;
        } else conversion(ev);
    }

    void conversion(core::TaskEvent* ) {
        if (m_conv_entry == NULL) return;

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
            m_link_in->delListner(&d_conv);
            notify_disconnection(&d_conv);
            m_link_in = NULL;
        }
    }

    bool in_isConnected() const {
        return in_getLinked() != NULL;
    }

    bool in_canConnect(BaseConnectable * t) {
        if (out_isConnected())
            return TypeConvFactory::hasInputOutput(t->getTypeInfo(),out_getLinked()->getTypeInfo());
        else
            return TypeConvFactory::hasInput(t->getTypeInfo());
    }

    void in_connect(BaseDataContainer * l) {
        if (l==NULL) return;
        if (!in_canConnect(l)) return;
        in_disconnect(l);

        m_link_in = l;

        if (m_link_in) {
            m_link_in->addListner(&d_conv);
            notify_connection(&d_conv);
        }
    }

    //////////////////////////////////////////////
    //////////////////// OUT /////////////////////
    //////////////////////////////////////////////
    BaseDataContainer * out_getLinked() const {
        return m_link_out;
    }

    void out_disconnect(BaseDataContainer *) {
        if (m_link_out) {
            m_link_out->delListner(&d_conv);
            notify_disconnection(&d_conv);
            m_link_out = NULL;
        }
    }

    bool out_isConnected() const {
        return out_getLinked() != NULL;
    }

    bool out_canConnect(BaseConnectable * t) {
        if (in_isConnected())
            return TypeConvFactory::hasInputOutput(in_getLinked()->getTypeInfo(),t->getTypeInfo());
        else
            return TypeConvFactory::hasOutput(t->getTypeInfo());
    }

    void out_connect(BaseDataContainer * l) {
        if (l==NULL) return;
        if (!out_canConnect(l)) return;
        out_disconnect(m_link_out);

        m_link_out = l;

        if (m_link_out) {
            m_link_out->addListner(&d_conv);
            notify_connection(&d_conv);
        }
    }

private:
    BaseDataContainer * m_link_in;
    BaseDataContainer * m_link_out;
    TypeConvFactory::TypeConvEntry::SPtr m_conv_entry;
};

}
