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
            delInput(m_link_in);
        }

        BaseDataSignal * in_getLinked() const {
            return m_link_in;
        }

        void in_disconnect(BaseDataSignal * l) {
            if (m_link_in==NULL) return;

            if (m_link_in == l) {
                m_link_in->del_delete_callback(this);
                auto prev = m_link_in;
                m_link_in = NULL;
                signal_disconnection.notify_event(this,prev);
            }
        }

        bool in_isConnected() const {
            return in_getLinked() != NULL;
        }

        bool in_canConnect(BaseDataSignal * t) {
            if (m_conv_owner->d_conv_out.out_isConnected())
                return TypeConvFactory::hasInputOutput(t->getDataTypeInfo(),m_conv_owner->d_conv_out.getLinked()->getDataTypeInfo());
            else
                return TypeConvFactory::hasInput(t->getDataTypeInfo());
        }

        void in_connect(BaseDataSignal * l) {
            if (l==NULL) return;
            if (!in_canConnect(l)) return;
            if (m_link_in) in_disconnect(m_link_in);

            m_link_in = l;

            if (m_link_in) {
                m_link_in->add_delete_callback(this,[this]{ delInput(m_link_in); });
                signal_connection.notify_event(this,m_link_in);
            }
        }

        void addInput(BaseConnectable * c) {
            auto l = dynamic_cast<BaseDataSignal*>(c);
            if (l==NULL) return;
            in_connect(l);
        }

        void delInput(BaseConnectable * c) {
            auto l = dynamic_cast<BaseDataSignal*>(c);
            if (l==NULL) return;
            in_disconnect(l);
        }

        long getNbModification() const { return 0; }

        BaseDataSignal * getLinked() const override { return m_link_in; }

        bool isConnected() const override { return getLinked()!=NULL; }

        bool canConnect(BaseDataSignal* , std::stringstream* = nullptr) const override { return false; }

        void connect(BaseDataSignal*) override {}

        void disconnect(BaseDataSignal*) override {}

        bool canAddInput(BaseConnectable * c) {
            auto l = dynamic_cast<BaseDataSignal*>(c);
            if (l==NULL) return false;
            return in_canConnect(l);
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
            delOutput(m_link_out);
        }

        void addOutput(BaseConnectable * c) {
           auto l = dynamic_cast<BaseDataSignal*>(c);
           if (l==NULL) return;

           out_connect(l);
        }

        void delOutput(BaseConnectable * c) {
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
                m_link_out->del_delete_callback(this);
                auto prev = m_link_out;
                m_link_out = NULL;
                signal_disconnection.notify_event(this,prev);
            }
        }

        bool out_isConnected() const {
            return out_getLinked() != NULL;
        }

        bool out_canConnect(BaseDataSignal * t) {
            if (m_conv_owner->d_conv_in.in_isConnected())
                return TypeConvFactory::hasInputOutput(m_conv_owner->d_conv_in.in_getLinked()->getDataTypeInfo(),t->getDataTypeInfo());
            else
                return TypeConvFactory::hasOutput(t->getDataTypeInfo());
        }

        void out_connect(BaseDataSignal * l) {
            if (l==NULL) return;
            if (!out_canConnect(l)) return;
            if (m_link_out) out_disconnect(m_link_out);

            m_link_out = l;

            if (m_link_out) {
                m_link_out->add_delete_callback(this,[this]() { delOutput(m_link_out); });
                signal_connection.notify_event(this,m_link_out);
            }
        }

        long getNbModification() const { return 0; }

        BaseDataSignal * getLinked() const override { return m_link_out; }

        bool isValid() const override { return getLinked() ? getLinked()->isValid() : false; }

        bool isConnected() const override { return getLinked()!=NULL; }

        bool canConnect(BaseDataSignal* , std::stringstream* = nullptr) const override { return false; }

        void connect(BaseDataSignal*) override {}

        void disconnect(BaseDataSignal*) override {}

        bool canAddOutput(BaseDataSignal * t) {
           return out_canConnect(t);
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

    inline BaseInitLink initLink(TypeConvLinkIn * /*l*/, const char * name, const char * help) {
        return BaseInitLink(name,help,this);
    }

    inline BaseInitLink initLink(TypeConvLinkOut * /*l*/, const char * name, const char * help) {
        return BaseInitLink(name,help,this);
    }

    void on_modification(core::TaskEvent_Modification * ) override {
        if (m_conv_entries.empty()) return;

        const void * in = d_conv_in.getLinked()->getValueVoid();
        void * out = d_conv_out.getLinked()->beginEditVoid();

        m_conv_entries[0]->conv(d_conv_in.getLinked()->getTypeInfo(),in,
                                         d_conv_out.getLinked()->getTypeInfo(),out);

        d_conv_out.getLinked()->endEdit();
        // d_conv_out.endEdit();
    }

    void on_validation(core::TaskEvent_TaskValidation *) override {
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
        } else conversion();
    }

    void conversion() {
        if (m_conv_entries.empty()) return;

        const void * in = d_conv_in.getLinked()->getValueVoid();
        void * out = d_conv_out.getLinked()->beginEditVoid();

        m_conv_entries[0]->conv(d_conv_in.getLinked()->getTypeInfo(),in,
                                         d_conv_out.getLinked()->getTypeInfo(),out);

        d_conv_out.getLinked()->endEdit();
    }

private:
    std::vector<TypeConvFactory::TypeConvEntry::SPtr> m_conv_entries;
};

}
