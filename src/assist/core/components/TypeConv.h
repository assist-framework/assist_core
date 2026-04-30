#pragma once

#include "assist/core/model/BaseData.h"
#include <assist/core/model/Base.h>
#include <assist/core/model/nodes/SimpleTaskNode.h>
#include <assist/core/factory/TypeConvFactory.h>

namespace assist::core {

/*!
* \class TypeConv
* \brief Component for type conversion of registered types in factory
*/

class TypeConv : public SimpleTaskNode,
                 public TaskRequirement_Connected, public core::TaskInput_OnModification, public core::TaskInput_OnTaskValidation {
public:
    static const char* getDescription() {
        return R"(* The `TypeConv` component performs data type conversion between two
                 * types registered in the `TypeConvFactory`. It dynamically checks
                 * compatibility between the input (`d_conv_in`) and the output (`d_conv_out`),
                 * then applies the appropriate conversion function. This mechanism enables
                 * seamless adaptation of data flows within the task graph.)";
    }

    class TypeConvLinkIn : public BaseDataLinkIn {
    public:

        TypeConvLinkIn(const BaseInitLink & init,TypeConv * o)
        : BaseDataLinkIn(init)
        , m_internalData(this)
        , m_conv_owner(o)
        , m_link_in(NULL) {}

        Sentinelle destroySentinelle() const override { return Sentinelle(this); }

        virtual ~TypeConvLinkIn() {
            destroySentinelle();
            disconnect(m_link_in);
        }

        long getNbModification() const { return 0; }

        BaseDataSignal * getLinked() const override { return m_link_in; }

        bool isConnected() const override { return getLinked()!=NULL; }

        const std::type_info& getDataTypeInfo() const override { return typeid(*this); }

        bool canConnect(BaseDataSignal* t, std::stringstream* err = nullptr) const override {
            if (!t) return false;
            if (!can_validate_input_path(t)) {
                if (err) *err << "cannot validate input path";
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
                signal_connection.notify_event(this,m_link_in);
            }
        }

        void disconnect(BaseDataSignal* l) override {
            if (m_link_in==NULL) return;

            if (m_link_in == l) {
                m_link_in->del_delete_callback(this);
                auto prev = m_link_in;
                m_link_in = NULL;
                signal_disconnection.notify_event(this,prev);
            }
        }

        const std::type_info & getTypeInfo() const override { return typeid(TypeConvLinkIn); }

        InternalDataContainer & internalData() override { return m_internalData; }

        bool isValid() const override { return getLinked() ? getLinked()->isValid() : false; }

    private:
        InternalDataContainer m_internalData;
        TypeConv * m_conv_owner;
        BaseDataSignal * m_link_in;
    };

    class TypeConvLinkOut : public BaseDataLinkOut {
    public:
        TypeConvLinkOut(const BaseInitLink & init,TypeConv * o)
        : BaseDataLinkOut(init)        
        , m_internalData(this)
        , m_conv_owner(o)
        , nb_event(0)
        , m_link_out(NULL) {}

        Sentinelle destroySentinelle() const override { return Sentinelle(this); }

        virtual ~TypeConvLinkOut() {
            destroySentinelle();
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
                if (err) *err << "cannot validate input path";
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
                signal_connection.notify_event(this,m_link_out);
            }
        }

        void disconnect(BaseDataSignal* l) override {
            if (m_link_out==NULL) return;

            if (m_link_out == l) {
                m_link_out->del_delete_callback(this);
                auto prev = m_link_out;
                m_link_out = NULL;
                signal_disconnection.notify_event(this,prev);
            }
        }

        const std::type_info & getTypeInfo() const override { return typeid(TypeConvLinkOut); }

        InternalDataContainer & internalData() override { return m_internalData; }

        void endEdit() { nb_event++; }

    private:
        InternalDataContainer m_internalData;
        TypeConv * m_conv_owner;
        unsigned nb_event;
        BaseDataSignal * m_link_out;
    };

    TypeConvLinkIn d_conv_in;
    TypeConvLinkOut d_conv_out;

    TypeConv()
    : d_conv_in(_init("in","pin conversion in"),this)
    , d_conv_out(_init("out","pin conversion out"),this)
    {
        addRequirementsConnected({&d_conv_in,&d_conv_out});
        addInputModification({&d_conv_in});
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
            std::cerr << "Cannot find conversion for "
                      << core::helper::NameDecoder::decodeFullName(d_conv_in.getLinked()->getDataTypeInfo())
                      << " -> "
                      << core::helper::NameDecoder::decodeFullName(d_conv_out.getLinked()->getDataTypeInfo())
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
