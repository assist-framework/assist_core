#pragma once

#include <assist/core/model/Base.h>
#include <assist/core/model/nodes/TaskNode.h>
#include <assist/core/factory/TypeConvFactory.h>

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
        , m_conv_owner(o)
        , m_link_in(NULL) {
            m_deallocator.add_delete_callback(this,[this]() {
                clear_input_output();
            });
        }

        BaseDataSignal * in_getLinked() const {
            return m_link_in;
        }

        void in_disconnect(BaseDataSignal * l) {
            if (m_link_in==NULL) return;

            if (m_link_in == l) {
                m_link_in = NULL;
                l->delOutput(this);
                doDelInput(l);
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

        void in_connect(BaseDataSignal * l) {
            if (l==NULL) return;
            if (!in_canConnect(l)) return;
            if (m_link_in) in_disconnect(m_link_in);

            m_link_in = l;

            if (m_link_in) {
                l->addOutput(this);
                doAddInput(l);
            }
        }

        void addInput(BaseConnectable * c) override {
            auto l = dynamic_cast<BaseDataSignal*>(c);
            if (l==NULL) return;
            in_connect(l);
        }

        void addOutput(BaseConnectable * ) override {}

        void delInput(BaseConnectable * c) override {
            auto l = dynamic_cast<BaseDataSignal*>(c);
            if (l==NULL) return;
            in_disconnect(l);
        }

        void delOutput(BaseConnectable * l) override {
            doDelOutput(l);
        }

        bool hasInput() const override { return in_isConnected(); }

        bool hasOutput() const override { return false; }

        long getNbModification() const { return 0; }

        BaseDataSignal * getLinked() const override { return m_link_in; }

        bool isConnected() const { return getLinked()!=NULL; }

        bool canAddInput(BaseConnectable * c) override {
            auto l = dynamic_cast<BaseDataSignal*>(c);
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

        Allocator * allocator() override { return &m_deallocator; }

    private:
        InternalDataContainer m_internalData;
        TypeConv * m_conv_owner;
        BaseDataSignal * m_link_in;

        Allocator m_deallocator; //must be define at the end of the child class so that it will be called first during the delete
    };

    class TypeConvLinkOut : public BaseDataLinkOut {
    public:
        TypeConvLinkOut(const BaseInitLink & init,TypeConv * o)
        : BaseDataLinkOut(init)        
        , m_internalData(this)
        , m_conv_owner(o)
        , nb_event(0)
        , m_link_out(NULL) {
            m_deallocator.add_delete_callback(this,[this](){
                clear_input_output();
            });
        }

        void addInput(BaseConnectable * ) override {}

        void addOutput(BaseConnectable * c) override {
           auto l = dynamic_cast<BaseDataSignal*>(c);
           if (l==NULL) return;

           l->addInput(this);
           doAddOutput(l);

           out_connect(l);
        }

        void delInput(BaseConnectable * ) override {}

        void delOutput(BaseConnectable * c) override {
           auto l = dynamic_cast<BaseDataSignal*>(c);
           if (l==NULL) return;

           out_disconnect(l);
        }

        BaseDataSignal * out_getLinked() const {
            return m_link_out;
        }

        void out_disconnect(BaseDataSignal * l) {
            if (m_link_out==NULL) return;

            if (m_link_out == l) {
                m_link_out = NULL;
                l->delInput(this);
                doDelOutput(l);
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

        void out_connect(BaseDataSignal * l) {
            if (l==NULL) return;
            if (!out_canConnect(l)) return;
            if (m_link_out) out_disconnect(m_link_out);

            m_link_out = l;

            doAddOutput(l);
        }

        bool hasInput() const override { return false; }

        bool hasOutput() const override { return out_isConnected(); }

        long getNbModification() const { return 0; }

        BaseDataSignal * getLinked() const override { return m_link_out; }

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

        Allocator * allocator() override { return &m_deallocator; }

    private:
        InternalDataContainer m_internalData;
        TypeConv * m_conv_owner;
        unsigned nb_event;
        BaseDataSignal * m_link_out;

        Allocator m_deallocator; //must be define at the end of the child class so that it will be called first during the delete
    };

    TypeConvLinkIn d_conv_in;
    TypeConvLinkOut d_conv_out;

    class TaskConversion : public LocalTask<TaskInput_OnModification,TaskInput_OnTaskValidation> {
    public:

        TaskConversion(const BaseInitTask & init)
        : LocalTask(init) {
            m_owner = dynamic_cast<TypeConv *>(init.m_owner);
        }

        void on_modification(core::TaskEvent_Modification * ) override {
            if (m_owner->m_conv_entries.empty()) return;

            const void * in = m_owner->d_conv_in.getLinked()->getValueVoid();
            void * out = m_owner->d_conv_out.getLinked()->beginEditVoid();

            m_owner->m_conv_entries[0]->conv(m_owner->d_conv_in.getLinked()->getTypeInfo(),in,
                                             m_owner->d_conv_out.getLinked()->getTypeInfo(),out);

            m_owner->d_conv_out.getLinked()->endEdit();
            // d_conv_out.endEdit();
        }

        void on_validation(core::TaskEvent_TaskValidation *) override {
            if (m_owner->d_conv_in.getLinked()==NULL) return;
            if (m_owner->d_conv_out.getLinked()==NULL) return;
            TypeConvFactory::getEntries(m_owner->m_conv_entries,
                                        m_owner->d_conv_in.getLinked()->getTypeInfo(),
                                        m_owner->d_conv_out.getLinked()->getTypeInfo());

            if (m_owner->m_conv_entries.empty()) {
                std::cerr << "Cannot find conversion for " <<
                             core::helper::NameDecoder::decodeFullName(m_owner->d_conv_in.getLinked()->getTypeInfo()) <<
                             " and " <<
                             core::helper::NameDecoder::decodeFullName(m_owner->d_conv_out.getLinked()->getTypeInfo()) << std::endl;
            } else conversion();
        }

        void conversion() {
            if (m_owner->m_conv_entries.empty()) return;

            const void * in = m_owner->d_conv_in.getLinked()->getValueVoid();
            void * out = m_owner->d_conv_out.getLinked()->beginEditVoid();

            m_owner->m_conv_entries[0]->conv(m_owner->d_conv_in.getLinked()->getTypeInfo(),in,
                                             m_owner->d_conv_out.getLinked()->getTypeInfo(),out);

            m_owner->d_conv_out.getLinked()->endEdit();
        }

    private:
        TypeConv * m_owner;
    };

    TaskConversion task_conversion;

    TypeConv()
    : d_conv_in(_init("in","pin conversion in"),this)
    , d_conv_out(_init("out","pin conversion out"),this)
    , task_conversion(_init("Conversion", "Task conversion"))
    {
        task_conversion
            .addRequirements(TaskRequirement_Connected::create({&d_conv_in,&d_conv_out}));

        task_conversion
            .addInputModification({&d_conv_in});
    }

    inline BaseInitLink initLink(TypeConvLinkIn * /*l*/, const char * name, const char * help) {
        return BaseInitLink(name,help,this);
    }

    inline BaseInitLink initLink(TypeConvLinkOut * /*l*/, const char * name, const char * help) {
        return BaseInitLink(name,help,this);
    }

private:
    std::vector<TypeConvFactory::TypeConvEntry::SPtr> m_conv_entries;
};

}
