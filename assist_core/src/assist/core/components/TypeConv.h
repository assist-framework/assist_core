#pragma once

#include <assist/core/model/BaseData.h>
#include <assist/core/model/Base.h>
#include <assist/core/model/nodes/SimpleTaskNode.h>
#include <assist/core/factory/TypeConvFactory.h>

namespace assist::core {

/*!
* \class TypeConv
* \brief Component for type conversion of registered types in factory
*/

class TypeConv : public SimpleTaskNode,
                 public TaskRequirement_Connected,
                 public core::TaskInput_OnModification,
                 public core::TaskInput_OnTaskValidation {
public:
    static const char* getDescription() {
        return R"(**TypeConv** converts data between two types registered in the conversion factory.

Connect the source to `in` and the destination to `out`. The component validates that a compatible conversion exists and updates the destination whenever the source changes.)";
    }

    class TypeConvLinkIn : public BaseDataLinkIn {
    public:

        TypeConvLinkIn(const BaseInitLink & init,TypeConv * o)
        : BaseDataLinkIn(init)
        , m_conv_owner(o)
        , m_link_in(NULL) {}

        Sentinelle destroySentinelle() const override { return Sentinelle(this); }

        ~TypeConvLinkIn() override {
            TypeConvLinkIn::destroySentinelle();
            disconnect(m_link_in);
        }

        long getNbModification() const { return 0; }

        BaseDataSignal * getLinked() const override { return m_link_in; }

        bool isConnected() const override { return getLinked()!=NULL; }

        const std::type_info& getDataTypeInfo() const override { return typeid(*this); }

        bool canConnect(BaseDataSignal* t, std::stringstream* err = nullptr) const override {
            if (!t) return false;
            if (!can_validate_input_path(t)) {
                if (err) *err << "The source is not a valid input for this conversion component.";
                return false;
            }

            if (m_conv_owner->d_conv_out.isConnected()) {
                const void* src = t->getValueVoid();
                void* dst = m_conv_owner->d_conv_out.getLinked()->beginEditVoid();

                std::vector<TypeConvFactory::TypeConvEntry::SPtr> tmp;

                auto entry = TypeConvFactory::getEntry(t->getDataTypeInfo(), src,
                                                       m_conv_owner->d_conv_out.getLinked()->getDataTypeInfo(), dst);

                m_conv_owner->d_conv_out.getLinked()->endEdit();

                return entry != NULL;
            }

            // fallback (moins précis)
            return TypeConvFactory::hasInput(t->getDataTypeInfo());
        }

        void connect(BaseDataSignal* l) override {
            if (l==NULL) return;
            if (!canConnect(l)) return;
            if (m_link_in) disconnect(m_link_in);

            validate_input_path(l);
            m_link_in = l;

            if (m_link_in) {
                m_link_in->add_delete_callback(this,[this]{ disconnect(m_link_in); });
                notifyConnectionStateChanged(m_link_in);
                signal_connection.notify_event(this,m_link_in);
            }
        }

        void disconnect(BaseDataSignal* l) override {
            if (m_link_in==NULL) return;

            if (m_link_in == l) {
                m_link_in->del_delete_callback(this);
                auto prev = m_link_in;
                m_link_in = NULL;
                notifyConnectionStateChanged(prev);
                signal_disconnection.notify_event(this,prev);
            }
        }

        bool isValid() const override { return getLinked() ? getLinked()->isValid() : false; }

    private:
        TypeConv * m_conv_owner;
        BaseDataSignal * m_link_in;
    };

    class TypeConvLinkOut : public BaseDataLinkOut {
    public:
        TypeConvLinkOut(const BaseInitLink & init,TypeConv * o)
        : BaseDataLinkOut(init)        
        , m_conv_owner(o)
        , nb_event(0)
        , m_link_out(NULL) {}

        Sentinelle destroySentinelle() const override { return Sentinelle(this); }

        ~TypeConvLinkOut() override {
            TypeConvLinkOut::destroySentinelle();
            disconnect(m_link_out);
        }

        long getNbModification() const { return 0; }

        BaseDataSignal * getLinked() const override { return m_link_out; }

        bool isValid() const override { return getLinked() ? getLinked()->isValid() : false; }

        bool isConnected() const override { return getLinked()!=NULL; }

        const std::type_info& getDataTypeInfo() const override { return typeid(*this); }

        bool canConnect(BaseDataSignal* t, std::stringstream* err = nullptr) const override {
            if (!t) return false;
            if (!can_validate_output_path(t)) {
                if (err) *err << "The destination is not a valid output for this conversion component.";
                return false;
            }

            if (m_conv_owner->d_conv_in.isConnected()) {

                const void* src = m_conv_owner->d_conv_in.getLinked()->getValueVoid();
                void* dst = t->beginEditVoid();

                auto entry = TypeConvFactory::getEntry(m_conv_owner->d_conv_in.getLinked()->getDataTypeInfo(), src,
                                                       t->getDataTypeInfo(), dst);

                t->endEdit();

                return entry != NULL;
            }
            else {
                // fallback (approximation)
                return TypeConvFactory::hasOutput(t->getDataTypeInfo());
            }
        }

        void connect(BaseDataSignal* l) override {
            if (l==NULL) return;
            if (!canConnect(l)) return;
            if (m_link_out) disconnect(m_link_out);
            validate_output_path(l);

            m_link_out = l;

            if (m_link_out) {
                m_link_out->add_delete_callback(this,[this]() { disconnect(m_link_out); });
                notifyConnectionStateChanged(m_link_out);
                signal_connection.notify_event(this,m_link_out);
            }
        }

        void disconnect(BaseDataSignal* l) override {
            if (m_link_out==NULL) return;

            if (m_link_out == l) {
                m_link_out->del_delete_callback(this);
                auto prev = m_link_out;
                m_link_out = NULL;
                notifyConnectionStateChanged(prev);
                signal_disconnection.notify_event(this,prev);
            }
        }

        void endEdit() { nb_event++; }

    private:
        TypeConv * m_conv_owner;
        unsigned nb_event;
        BaseDataSignal * m_link_out;
    };

    TypeConvLinkIn d_conv_in;
    TypeConvLinkOut d_conv_out;

    TypeConv()
    : d_conv_in(_init("in", "Source data to convert."), this)
    , d_conv_out(_init("out", "Destination data that receives the converted value."), this)
    {
        addRequirementsConnected({&d_conv_in,&d_conv_out});
        addInputModification({&d_conv_in});
    }

    ~TypeConv() override {
        get_modification_policy().delInput(&d_conv_in);
    }

    void on_modification(core::TaskEvent_Modification * ) override {
        conversion();
    }

    void on_validation(core::TaskEvent_TaskValidation *) override {
        if (!d_conv_in.getLinked()) return;
        if (!d_conv_out.getLinked()) return;

        const void* in  = d_conv_in.getLinked()->getValueVoid();
        void* out       = d_conv_out.getLinked()->beginEditVoid();

        m_conv_entries = TypeConvFactory::getEntry(d_conv_in.getLinked()->getDataTypeInfo(), in,
                                                   d_conv_out.getLinked()->getDataTypeInfo(), out);

        d_conv_out.getLinked()->endEdit();

        if (m_conv_entries == NULL) {
            std::cerr << "[TypeConv] No registered conversion is available from "
                      << d_conv_in.getLinked()->getDataTypeInfo()
                      << " -> "
                      << d_conv_out.getLinked()->getDataTypeInfo()
                      << std::endl;
        } else {
            conversion();
        }
    }

private:
    TypeConvFactory::TypeConvEntry::SPtr m_conv_entries;

    inline void conversion() {
        if (m_conv_entries == NULL) return;
        const void * in = d_conv_in.getLinked()->getValueVoid();
        void * out = d_conv_out.getLinked()->beginEditVoid();
        m_conv_entries->conv(in,out);
        d_conv_out.getLinked()->endEdit();
    }
};

}
