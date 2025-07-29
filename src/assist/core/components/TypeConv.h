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
        , m_allocator(BaseAllocator::create_InputLink(init.m_owner,this))
        , m_internalData(this)
        , m_conv_owner(o)
        , m_link_in(NULL) {}

        BaseDataContainer * in_getLinked() const {
            return m_link_in;
        }

        void in_disconnect(BaseDataContainer * l) {
            if (m_link_in==NULL) return;

            if (m_link_in == l) {
                m_link_in = NULL;
                l->delOutput(this);
                doDelInput(l);

                signal_disconnection.notify(this,m_link_in);
            }
        }

        bool in_isConnected() const {
            return in_getLinked() != NULL;
        }

        bool in_canConnect(BaseConnectable * t) {
            if (m_conv_owner->d_conv_out.out_isConnected())
                return TypeConvFactory::hasInputOutput(t->getTypeInfo(),m_conv_owner->d_conv_out.getLinked()->getTypeInfo());
            else
                return TypeConvFactory::hasInput(t->getTypeInfo());
        }

        void in_connect(BaseDataContainer * l) {
            if (l==NULL) return;
            if (!in_canConnect(l)) return;
            if (m_link_in) in_disconnect(m_link_in);

            m_link_in = l;

            if (m_link_in) {
                l->addOutput(this);
                doAddInput(l);

                signal_connection.notify(this,m_link_in);
            }
        }

        void addInput(BaseConnectable * c) override {
            auto l = dynamic_cast<BaseDataContainer*>(c);
            if (l==NULL) return;
            in_connect(l);
        }

        void addOutput(BaseConnectable * ) override {}

        void delInput(BaseConnectable * c) override {
            auto l = dynamic_cast<BaseDataContainer*>(c);
            if (l==NULL) return;
            in_disconnect(l);
        }

        void delOutput(BaseConnectable * ) override {}

        bool hasInput() const override { return in_isConnected(); }

        bool hasOutput() const override { return false; }

        long getNbModification() const { return 0; }

        BaseDataContainer * getLinked() const override { return m_link_in; }

        bool isConnected() const { return getLinked()!=NULL; }

        bool canAddInput(BaseConnectable * c) override {
            auto l = dynamic_cast<BaseDataContainer*>(c);
            if (l==NULL) return false;
            return in_canConnect(l);
        }

        bool canAddOutput(BaseConnectable * ) override { return false; }

        const std::type_info & getTypeInfo() const override { return typeid(TypeConvLinkIn); }

        InternalDataContainer & internalData() override { return m_internalData; }

        const char * getType() override { return "in"; }

        unsigned getNbEvent() const override {
            unsigned res = 0;
            res += signal_connection.getNbEvent();
            res += signal_disconnection.getNbEvent();
            return res;
        }

    private:
        BaseAllocator::UPtr m_allocator;
        InternalDataContainer m_internalData;
        TypeConv * m_conv_owner;
        BaseDataContainer * m_link_in;

        const BaseAllocator::UPtr & getAllocator() const override { return m_allocator; }
    };

    class TypeConvLinkOut : public BaseDataLinkOut {
    public:
        TypeConvLinkOut(const BaseInitLink & init,TypeConv * o)
        : BaseDataLinkOut(init)
        , m_allocator(BaseAllocator::create_OutputLink(init.m_owner,this))
        , m_internalData(this)
        , m_conv_owner(o)
        , nb_event(0)
        , m_link_out(NULL) {}

        void addInput(BaseConnectable * ) override {}

        void addOutput(BaseConnectable * c) override {
           auto l = dynamic_cast<BaseDataContainer*>(c);
           if (l==NULL) return;

           l->addInput(this);
           doAddOutput(l);

           out_connect(l);
        }

        void delInput(BaseConnectable * ) override {}

        void delOutput(BaseConnectable * c) override {
           auto l = dynamic_cast<BaseDataContainer*>(c);
           if (l==NULL) return;

           out_disconnect(l);
        }

        BaseDataContainer * out_getLinked() const {
            return m_link_out;
        }

        void out_disconnect(BaseDataContainer * l) {
            if (m_link_out==NULL) return;

            if (m_link_out == l) {
                m_link_out = NULL;
                l->delInput(this);
                doDelOutput(l);

                signal_disconnection.notify(this,m_link_out);
            }
        }

        bool out_isConnected() const {
            return out_getLinked() != NULL;
        }

        bool out_canConnect(BaseConnectable * t) {
            if (m_conv_owner->d_conv_in.in_isConnected())
                return TypeConvFactory::hasInputOutput(m_conv_owner->d_conv_in.in_getLinked()->getTypeInfo(),t->getTypeInfo());
            else
                return TypeConvFactory::hasOutput(t->getTypeInfo());
        }

        void out_connect(BaseDataContainer * l) {
            if (l==NULL) return;
            if (!out_canConnect(l)) return;
            if (m_link_out) out_disconnect(m_link_out);

            m_link_out = l;

            if (m_link_out) {
                signal_connection.notify(this,m_link_out);
            }
        }



        bool hasInput() const override { return false; }

        bool hasOutput() const override { return out_isConnected(); }

        long getNbModification() const { return 0; }

        BaseDataContainer * getLinked() const override { return m_link_out; }

        bool isConnected() const { return getLinked()!=NULL; }

        bool canAddInput(BaseConnectable * ) override { return false; }

        bool canAddOutput(BaseConnectable * t) override {
           return out_canConnect(t);
        }

        const std::type_info & getTypeInfo() const override { return typeid(TypeConvLinkOut); }

        InternalDataContainer & internalData() override { return m_internalData; }

        const char * getType() override { return "out"; }

        unsigned getNbEvent() const override {
            unsigned res = 0;
            res += signal_connection.getNbEvent();
            res += signal_disconnection.getNbEvent();
            res += nb_event;
            return res;
        }

        void endEdit() { nb_event++; }

    private:
        BaseAllocator::UPtr m_allocator;
        InternalDataContainer m_internalData;
        TypeConv * m_conv_owner;
        unsigned nb_event;
        BaseDataContainer * m_link_out;

        const BaseAllocator::UPtr & getAllocator() const override { return m_allocator; }
    };


    TypeConvLinkIn d_conv_in;
    TypeConvLinkOut d_conv_out;

    TypeConv()
    : d_conv_in(initLink(&d_conv_in,"in","pin conversion in"),this)
    , d_conv_out(initLink(&d_conv_out,"out","pin conversion out"),this)
    {

        LocalTask::SPtr t = installTask("Conversion", "Task conversion", std::bind(&TypeConv::conversion,this,std::placeholders::_1))
        .addRequirements(TaskRequirement_Connected::create({&d_conv_in,&d_conv_out}))
        .addInputs(TaskInput_OnModification::create({&d_conv_in}))
        .addInputs(TaskInput_OnTaskValidation::create())
        ;

        t->signal_task_validation.add_callback(std::bind(&TypeConv::validation,this,std::placeholders::_1));
    }

    inline BaseInitLink initLink(TypeConvLinkIn * /*l*/, const char * name, const char * help) {
        return BaseInitLink(name,help,this);
    }

    inline BaseInitLink initLink(TypeConvLinkOut * /*l*/, const char * name, const char * help) {
        return BaseInitLink(name,help,this);
    }

    void validation(core::TaskEvent_TaskValidation *) {
        if (d_conv_in.getLinked()==NULL) return;
        if (d_conv_out.getLinked()==NULL) return;
        TypeConvFactory::getEntries(m_conv_entries,
                                    d_conv_in.getLinked()->getTypeInfo(),
                                    d_conv_out.getLinked()->getTypeInfo());

        if (m_conv_entries.empty()) {
            std::cerr << "Cannot find conversion for " <<
                         core::helper::NameDecoder::decodeFullName(d_conv_in.getLinked()->getTypeInfo()) <<
                         " and " <<
                         core::helper::NameDecoder::decodeFullName(d_conv_out.getLinked()->getTypeInfo()) << std::endl;
        } else conversion(NULL);
    }

    void conversion(core::TaskEvent* ) {
        if (m_conv_entries.empty()) return;

        const void * in = d_conv_in.getLinked()->getValueVoid();
        void * out = d_conv_out.getLinked()->beginEditVoid();

        m_conv_entries[0]->conv(d_conv_in.getLinked()->getTypeInfo(),in,
                                d_conv_out.getLinked()->getTypeInfo(),out);

        d_conv_out.getLinked()->endEdit();
        // d_conv_out.endEdit();
    }

    //////////////////////////////////////////////
    //////////////////// IN  /////////////////////
    //////////////////////////////////////////////


    //////////////////////////////////////////////
    //////////////////// OUT /////////////////////
    //////////////////////////////////////////////


private:
    std::vector<TypeConvFactory::TypeConvEntry::SPtr> m_conv_entries;
};

}
