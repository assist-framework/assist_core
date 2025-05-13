#pragma once

#include <assist/core/model/Base.h>
#include <assist/core/model/nodes/TaskNode.h>
#include <assist/core/factory/TypeConvFactory.h>
#include <assist/core/model/TaskPolicy.h>

namespace assist::core {

/*!
* \class TypeConv
* \brief Component for type conversion of registered types in factory
*/

class TypeConv : public TaskNode {
public:

    class TypeConvLinkIn : public BaseDataLinkIn {
    public:
        TypeConvLinkIn(const BaseInitLink & init,TypeConv * o)
        : BaseDataLinkIn(init)
        , m_internalData(this)
        , m_conv_owner(o) {
            init.m_owner->registerInputLink(createShared());
        }

        virtual ~TypeConvLinkIn() {
            if (m_owner) {
                m_owner->unregisterInputLink(this);
            }
        }

//        BaseDataContainer * getLinked() const override { return m_conv_owner->in_getLinked(); }

        void addInput(BaseConnectable * c) override {
            auto l = dynamic_cast<BaseDataContainer*>(c);
            if (l==NULL) return;
            m_conv_owner->in_connect(l);
        }

        void addOutput(BaseConnectable * ) override {}

        void delInput(BaseConnectable * c) override {
            auto l = dynamic_cast<BaseDataContainer*>(c);
            if (l==NULL) return;
            m_conv_owner->in_disconnect(l);
        }

        void delOutput(BaseConnectable * ) override {}

        bool hasInput() const override { return m_conv_owner->in_isConnected(); }

        bool hasOutput() const override { return false; }

        long getNbModification() const { return 0; }

        BaseDataContainer * getLinked() const { return m_conv_owner->m_link_in; }

        bool isConnected() const { return getLinked()!=NULL; }

        void getInputs(std::vector<BaseConnectable *> & c) const override {
            if (m_conv_owner->in_getLinked())
                c.push_back(m_conv_owner->in_getLinked());
        }

        void getOutputs(std::vector<BaseConnectable *> & ) const override {}

        bool canAddInput(BaseConnectable * c) override {
            auto l = dynamic_cast<BaseDataContainer*>(c);
            if (l==NULL) return false;
            return m_conv_owner->in_canConnect(l);
        }

        bool canAddOutput(BaseConnectable * ) override { return false; }

        const std::type_info & getTypeInfo() const override { return typeid(TypeConvLinkIn); }

        InternalDataContainer & internalData() override { return m_internalData; }

        const char * getType() { return "in"; }

        const std::string getPath() const override {
            return BaseConnectable::linkStr() + m_conv_owner->getName() + "." + getName();
        }

        std::shared_ptr<BaseDataLinkIn> createShared() override {
            return std::shared_ptr<BaseDataLinkIn>(this,[](TypeConvLinkIn* l) {
                //This function does nothing when the shared pointer is deleted (which may happen when the link is moved to another owner)
                //The destruction of the pointer is supposed to be handeled by the component who created it
                //The shared pointer is only here to gui inspector (for instance the GUI) to know if the pointer is valid
                //until the link is registered to the component it is supoosed to be valid
                //most of the time the pointer is a class member of this component
                l->notify_delete_to_listeners();

                l->delInput(NULL);

                l->m_owner = NULL;
            });
        }

    private:
        InternalDataContainer m_internalData;
        TypeConv * m_conv_owner;
    };

    class TypeConvLinkOut : public BaseDataLinkOut {
    public:
       TypeConvLinkOut(const BaseInitLink & init,TypeConv * o)
       : BaseDataLinkOut(init)
       , m_internalData(this)
       , m_conv_owner(o)
       , nb_event(0) {
           init.m_owner->registerOutputLink(createShared());
       }

       virtual ~TypeConvLinkOut() {
           if (m_owner)
               m_owner->unregisterOutputLink(this);
       }


       void addInput(BaseConnectable * ) override {}

       void addOutput(BaseConnectable * c) override {
           auto l = dynamic_cast<BaseDataContainer*>(c);
           if (l==NULL) return;
           m_conv_owner->out_connect(l);
       }

       void delInput(BaseConnectable * ) override {}

       void delOutput(BaseConnectable * c) override {
           auto l = dynamic_cast<BaseDataContainer*>(c);
           if (l==NULL) return;
           m_conv_owner->out_disconnect(l);
       }

       bool hasInput() const override { return false; }

       bool hasOutput() const override { return m_conv_owner->out_isConnected(); }

       long getNbModification() const { return 0; }

       BaseDataContainer * getLinked() const { return m_conv_owner->m_link_out; }

       bool isConnected() const { return getLinked()!=NULL; }

       void getInputs(std::vector<BaseConnectable *> & ) const override {}

       void getOutputs(std::vector<BaseConnectable *> & c) const override {
           if (m_conv_owner->out_getLinked())
                c.push_back(m_conv_owner->out_getLinked());
       }

       bool canAddInput(BaseConnectable * ) override { return false; }

       bool canAddOutput(BaseConnectable * t) override { return m_conv_owner->out_canConnect(t); }

       const std::type_info & getTypeInfo() const override { return typeid(TypeConvLinkOut); }

       InternalDataContainer & internalData() override { return m_internalData; }

       const char * getType() { return "out"; }

       unsigned getNbEvent(BaseConnectable * c) const override {
           if (c == getLinked()) return nb_event;
           return 0;
       }

        void endEdit() { nb_event++; }

        const std::string getPath() const override {
            return BaseConnectable::linkStr() + m_owner->getName() + "." + getName();
        }

        std::shared_ptr<BaseDataLinkOut> createShared()  {
            return std::shared_ptr<BaseDataLinkOut>(this,[](TypeConvLinkOut* l) {
                //This function does nothing when the shared pointer is deleted (which may happen when the link is moved to another owner)
                //The destruction of the pointer is supposed to be handeled by the component who created it
                //The shared pointer is only here to gui inspector (for instance the GUI) to know if the pointer is valid
                //until the link is registered to the component it is supoosed to be valid
                //most of the time the pointer is a class member of this component
                l->notify_delete_to_listeners();

                l->delOutput(NULL);

                l->m_owner = NULL;
            });
        }

    private:
       InternalDataContainer m_internalData;
       TypeConv * m_conv_owner;
       unsigned nb_event;

    };


    TypeConvLinkIn d_conv_in;
    TypeConvLinkOut d_conv_out;

    TypeConv()
    : d_conv_in(initLink(&d_conv_in,"in","pin conversion in"),this)
    , d_conv_out(initLink(&d_conv_out,"out","pin conversion out"),this)
    , m_link_in(NULL)
    , m_link_out(NULL) {
//        auto t = installTask("Validation", std::bind(&TypeConv::validation,this,std::placeholders::_1))
//        .addRequirements(TaskRequirement_Connected::create({&d_conv_in,&d_conv_out}))
//        .addInputs(TaskInput_OnTaskValidation::create())
//        ;

        auto t = installTask("Conversion", std::bind(&TypeConv::conversion,this,std::placeholders::_1))
        .addRequirements(TaskRequirement_Connected::create({&d_conv_in,&d_conv_out}))
//        .addCondition(TaskCondition_Lambda::create([this](){ return m_conv_entry!=NULL; }))
        .addInputs(TaskInput_OnModification::create({&d_conv_in}))
        .addInputs(TaskInput_OnTaskValidation::create())
        ;

        t.add_validation_callback(std::bind(&TypeConv::validation,this));

    }

    inline BaseInitLink initLink(TypeConvLinkIn * /*l*/, const char * name, const char * help) {
        return BaseInitLink(name,help,this);
    }

    inline BaseInitLink initLink(TypeConvLinkOut * /*l*/, const char * name, const char * help) {
        return BaseInitLink(name,help,this);
    }

    void validation() {
        if (m_link_in==NULL) return;
        if (m_link_out==NULL) return;
        TypeConvFactory::getEntries(m_conv_entries,
                                    m_link_in->getTypeInfo(),
                                    m_link_out->getTypeInfo());

        if (m_conv_entries.empty()) {
            std::cerr << "Cannot find conversion for " <<
                         core::helper::NameDecoder::decodeFullName(m_link_in->getTypeInfo()) <<
                         " and " <<
                         core::helper::NameDecoder::decodeFullName(m_link_out->getTypeInfo()) << std::endl;
        } else conversion(NULL);
    }

    void conversion(core::TaskEvent* ) {
        if (m_conv_entries.empty()) return;

        const void * in = m_link_in->getValueVoid();
        void * out = m_link_out->beginEditVoid();

        m_conv_entries[0]->conv(m_link_in->getTypeInfo(),in,
                                m_link_out->getTypeInfo(),out);

        d_conv_out.endEdit();
        m_link_out->endEdit();
    }

    //////////////////////////////////////////////
    //////////////////// IN  /////////////////////
    //////////////////////////////////////////////
    BaseDataContainer * in_getLinked() const {
        return m_link_in;
    }

    void in_disconnect(BaseDataContainer * ) {
        if (m_link_in) {
            m_link_in->delListner(&d_conv_in);
            notify_disconnection(&d_conv_in,m_link_in);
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
            m_link_in->addListner(&d_conv_in);
            notify_connection(&d_conv_in,m_link_in);
        }
    }

    //////////////////////////////////////////////
    //////////////////// OUT /////////////////////
    //////////////////////////////////////////////
    BaseDataContainer * out_getLinked() const {
        return m_link_out;
    }

    void out_disconnect(BaseDataContainer * ) {
        if (m_link_out) {
            m_link_out->delListner(&d_conv_out);
            notify_disconnection(&d_conv_out,m_link_out);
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
            m_link_out->addListner(&d_conv_out);
            notify_connection(&d_conv_out,m_link_out);
        }
    }

private:
    BaseDataContainer * m_link_in;
    BaseDataContainer * m_link_out;
    std::vector<TypeConvFactory::TypeConvEntry::SPtr> m_conv_entries;
};

}
