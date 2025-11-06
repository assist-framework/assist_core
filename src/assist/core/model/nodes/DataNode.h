#pragma once

#include <assist/core/model/Base.h>
#include <assist/core/model/links/DataLinks.h>
#include <assist/core/model/links/DataOut.h>
#include <assist/core/model/nodes/BaseNode.h>

namespace assist::core {

template<class T>
class DataLinkOut;

template<class T>
class DataNode : public BaseDataNode {
public:

    typedef std::shared_ptr<DataNode<T> > SPtr;
    typedef std::weak_ptr<DataNode<T> > WPtr;

    DataNode()
    : m_link(NULL)
    , m_cast_offset(0)
    , m_link_valid(false)
    , m_value(T()) {
        m_deallocator.add_delete_callback(this,[this]() {
            clear_input_output();
        });
    }

    bool canAddInput(BaseConnectable * c) override {
        auto l = dynamic_cast<BaseDataSignal*>(c);
        if (l==NULL) return false;

#ifdef NOINPUT
        // prevent infinite loop
        core::BaseConnectable* incoming = c;
        while(incoming->hasInput()) {
            // only one input possible
            incoming = *incoming->getInputs().begin();
            if(incoming == this)
                return false;
        }
#endif

        return core::helper::AbiCast::can_dynamic_cast(l->getTypeInfo(),typeid(T));
    }

    bool canAddOutput(BaseConnectable * ) override { return false; }

    void addInput(BaseConnectable * c) override {
        auto l = dynamic_cast<BaseDataSignal*>(c);
        if (l==NULL) return;
        if (!canAddInput(l)) return;
        delInput(m_link);

        m_link = l;

        const T * value=core::helper::AbiCast::abi_dynamic_cast<T>(l->getValueVoid(),l->getTypeInfo());
        if (! value) {
            std::cerr << "[DataNode] Error cannot cast " << core::helper::NameDecoder::decodeClassName(l->getTypeInfo()) << " to " << core::helper::NameDecoder::decodeClassName(typeid(T)) << std::endl;
            m_link = NULL;
            return;
        }

        m_cast_offset = (char *) m_link->getValueVoid() - (char*) value;

        m_link_valid = true;
        this->m_modifications = m_link->getNbModification();

        m_fwd_modification = m_link->signal_modification.add_callback([this](core::TaskEvent* ev){
            m_link_valid = true;
            this->signal_modification.notify((core::TaskEvent_Modification*)ev);
        });

        m_fwd_validation = m_link->signal_validation.add_callback([this](core::TaskEvent* ev){
             m_link_valid = true;
             this->signal_validation.notify((core::TaskEvent_DataValidation*)ev);
        });

        m_fwd_invalidation = m_link->signal_invalidation.add_callback([this](core::TaskEvent* ev){
             m_link_valid = true;
             this->signal_invalidation.notify((core::TaskEvent_DataInvalidation*)ev);
        });

        notify_connection(this,m_link);

        doAddInput(m_link);

        endEdit();
    }

    BaseData * getInput() override { return m_link; }

    const char * getHelp() const override { return BaseNode::getDescription(); }

    void addOutput(BaseConnectable * ) override {}

    void delInput(BaseConnectable * c) override {
        auto l = dynamic_cast<BaseDataSignal*>(c);
        if (l==NULL) return;

        if (m_link == l) {
//            this->m_value = *((const T*) ((char *) m_link->getValueVoid() + m_cast_offset));
            CopyData<std::is_copy_constructible<T>::value>::doCopy(this->m_value,
                                                                   *((const T*) ((char *) m_link->getValueVoid() + m_cast_offset)));

            this->m_modifications = m_link->getNbModification();
            this->m_valid = m_link->isValid();
            m_link_valid = false;

            m_cast_offset = 0;

            m_link->signal_modification.del_callback(m_fwd_modification);
            m_link->signal_validation.del_callback(m_fwd_validation);
            m_link->signal_invalidation.del_callback(m_fwd_invalidation);

            m_link = NULL;
            c->delOutput(this);
            doDelInput(c);

            endEdit();

            notify_disconnection(this,c);

        }
    }

    void delOutput(BaseConnectable * ) override {}

    bool hasInput() const override { return m_link!=NULL; }

    bool hasOutput() const override { return false; }

    const std::type_info & getTypeInfo() const override { return typeid(T); }

    const std::type_info& getDataTypeInfo() const override { return typeid(DataNode<T>); }

    bool saveValue() override {
        return ! hasFlag(core::BaseDataSignal::NO_SAVE);
    }

    void setSaveValue(bool b) override {
        if (b) delFlag(core::BaseDataSignal::NO_SAVE);
        else addFlag(core::BaseDataSignal::NO_SAVE);
    }

    virtual void init() override {
        DataEvent_Init(this) << this->m_value;
    }

    void copyVoidValueFromData(BaseData * data) override {
        const T * src = core::helper::AbiCast::abi_dynamic_cast<T>(data->getValueVoid(),data->getTypeInfo());

        if (src == NULL) {
            std::cerr << "Cannot cast type " << helper::NameDecoder::decodeFullClassName(getTypeInfo()) << " to " << helper::NameDecoder::decodeFullClassName(data->getTypeInfo()) << std::endl;
            return;
        }

        CopyData<std::is_copy_constructible<T>::value>::doCopy(beginEdit(),*src);
        endEdit();
    }

    void copyVoidValueToData(BaseData * data) const override {
        T * dst = core::helper::AbiCast::abi_dynamic_cast<T>(data->beginEditVoid(),data->getTypeInfo());

        if (dst == NULL) {
            std::cerr << "Cannot cast type " << helper::NameDecoder::decodeFullClassName(getTypeInfo()) << " to " << helper::NameDecoder::decodeFullClassName(data->getTypeInfo()) << std::endl;
            return;
        }

        CopyData<std::is_copy_constructible<T>::value>::doCopy(*dst,getValue());
        data->endEdit();
    }

    T & beginEdit() {
        if (m_link && m_link_valid) {
            //            std::cout << "BE BEFORE VAL " << this->m_value << std::endl;
            //            std::cout << "BE BEFORE LINK " << *((const T*) ((char *) m_link->getValueVoid() + m_cast_offset)) << std::endl;

            CopyData<std::is_copy_constructible<T>::value>::doCopy(this->m_value,
                                                                   *((const T*) ((char *) m_link->getValueVoid() + m_cast_offset)));

            //            std::cout << "BE AFTER " << this->m_value << std::endl;

            this->m_modifications = m_link->getNbModification();
            this->m_valid = m_link->isValid();
            m_link_valid=false;
        }
        return this->m_value;
    }

    const T & getValue() const {
        if (m_link && m_link_valid) {
            return *((const T*) ((char *) m_link->getValueVoid() + m_cast_offset));
        }
        return this->m_value;
    }



    long getNbModification() const override {
        if (m_link && m_link_valid) return m_link->getNbModification();
        return this->m_modifications;
    }

    const void * getValueVoid() const override {
        if (m_link && m_link_valid) {
            // return reinterpret_cast<const T*>(m_link->getValueVoid());
            return (const void *) ((const T*) ((char *) m_link->getValueVoid() + m_cast_offset));
        }

        return (const void*) &this->m_value;
    }

    void * beginEditVoid() override  {
        //do not break link
        if (m_link && m_link_valid) {
            //            std::cout << "COPY BEFORE VAL " << this->m_value << std::endl;
            //            std::cout << "COPY BEFORE LINK " << *((const T*) ((char *) m_link->getValueVoid() + m_cast_offset)) << std::endl;

            CopyData<std::is_copy_constructible<T>::value>::doCopy(this->m_value,
                                                                   *((const T*) ((char *) m_link->getValueVoid() + m_cast_offset)));

            this->m_modifications = m_link->getNbModification();
            this->m_valid = m_link->isValid();
            m_link_valid=false;
        }

        return (void*) &this->m_value;
    }

    inline void setValue(const T & v) {
        beginEdit() = v;
        endEdit();
    }

    virtual std::string getValueString() const override {
        if (m_link && m_link_valid) return m_link->getValueString();

        std::ostringstream ss;
        ss << getValue();
        return ss.str();
    }

    virtual void setValueString(const char * v) override {
        std::string line(v);
        std::stringstream ss(line);
        ss >> beginEdit();
        endEdit();
    }

    std::string getDefaultValueString() const override { return ""; }

    virtual void notify_connection(BaseConnectable * ,BaseConnectable * ) {}

    virtual void notify_disconnection(BaseConnectable * ,BaseConnectable * ) {}

    virtual core::BaseConnectable * getConnectable(const std::string & name) override {
        if (name == "value") return this;
        if (name == getName()) return this;
        return NULL;
    }

    const std::string & getLoadedStringValue() const override { return m_loaded_value; }

    void initValueString(const char * v) override {
        setValueString(v);
        m_loaded_value = v;
    }

    bool isLocalValid() override {
        return m_link == NULL || m_link_valid==false;
    }

    const std::string getOwnerPath() const override { return getName(); }

    bool updateDataValid() override {
        if (m_link) return m_link->isValid();
        return DataEvent_Validity(this) << m_value;
    }

    Allocator * allocator() override { return &m_deallocator; }

private:
    BaseDataSignal* m_link;
    int m_cast_offset;
    bool m_link_valid;

    std::string m_loaded_value;
    const char * m_help;
    T m_value;

    size_t m_fwd_modification,m_fwd_validation,m_fwd_invalidation;

    Allocator m_deallocator; //must be define at the end of the child class so that it will be called first during the delete
};

template<>
inline std::string DataNode<std::string>::getValueString() const {
    return getValue();
}

template<>
inline void DataNode<std::string>::setValueString(const char * v) {
    beginEdit() = std::string(v);
    endEdit();
}


}
