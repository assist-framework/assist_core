#pragma once

#include <assist/core/model/Base.h>
#include <assist/core/model/links/Params.h>
#include <assist/core/model/links/DataLinks.h>
#include <assist/core/model/links/DataOut.h>
#include <assist/core/model/nodes/BaseNode.h>

namespace assist::core {

template<class T>
class DataLinkOut;

template<class T>
class DataNode : public BaseDataNode, public DeleteListener {
public:

    typedef std::shared_ptr<DataNode<T> > SPtr;
    typedef std::weak_ptr<DataNode<T> > WPtr;

    DataNode()
    : m_link(NULL)
    , m_cast_offset(0)
    , m_link_valid(false)
    , m_loaded(NULL)
    , m_value(T())
    , m_modifications(0) {}

    void notify_deleted(ConnectableDeleteNotifier * l) override {
        if (auto c = dynamic_cast<BaseConnectable*>(l)) {
            delInput(c);
            delOutput(c);
        }
    }

    bool canAddInput(BaseConnectable * c) override {
        std::cout << "CAN ADD : " << c << std::endl;
        auto l = dynamic_cast<BaseDataContainer*>(c);
        if (l==NULL) {
            std::cout << "CAST NOT OK " << std::endl;
            return false;
        }

        std::cout << core::helper::NameDecoder::decodeClassName(l->getTypeInfo()) << std::endl;
        std::cout << "CAST : " << core::helper::AbiCast::can_dynamic_cast(l->getTypeInfo(),typeid(T)) << std::endl;
        return core::helper::AbiCast::can_dynamic_cast(l->getTypeInfo(),typeid(T));
    }

    bool canAddOutput(BaseConnectable * ) override { return false; }

    void addInput(BaseConnectable * c) override {
        auto l = dynamic_cast<BaseDataContainer*>(c);
        if (l==NULL) return;
        if (!canAddInput(l)) return;
        delInput(m_link);

        m_link = l;

        if (m_link) {
            bool was_valid = isValid();

            const T * value=core::helper::AbiCast::abi_dynamic_cast<T>(l->getValueVoid(),l->getTypeInfo());
            if (! value) {
                std::cerr << "Error cannot cast " << core::helper::NameDecoder::decodeClassName(l->getTypeInfo()) << " to " << core::helper::NameDecoder::decodeClassName(typeid(T)) << std::endl;
                m_link = NULL;
                return;
            }

            m_cast_offset = (char *) m_link->getValueVoid() - (char*) value;

            m_link_valid = true;
            this->m_modifications = m_link->getNbModification();

            m_link->addListner(this);

            // m_link->signal_modification.listen_start(&m_task_input,[this](core::TaskEvent* ev){
            //     m_link_valid = true;
            //     this->signal_modification.do_notify_event((core::TaskEvent_Modification*)ev);
            // });

            // m_link->signal_validation.listen_start(&m_task_input,[this](core::TaskEvent* ev){
            //     m_link_valid = true;
            //     this->signal_validation.do_notify_event((core::TaskEvent_DataValidation*)ev);
            // });

            // m_link->signal_invalidation.listen_start(&m_task_input,[this](core::TaskEvent* ev){
            //     m_link_valid = true;
            //     this->signal_invalidation.do_notify_event((core::TaskEvent_DataInvalidation*)ev);
            // });

            notify_connection(this,m_link);

            if (!was_valid && m_link->isValid()) this->signal_validation.notify_event(this);
            else if (was_valid && !m_link->isValid()) this->signal_invalidation.notify_event(this);
            this->signal_modification.notify_event(this);
        }
    }

    void addOutput(BaseConnectable * ) override {}

    void delInput(BaseConnectable * ) override {
        if (m_link) {
            this->m_value = *((const T*) ((char *) m_link->getValueVoid() + m_cast_offset));
            this->m_modifications = m_link->getNbModification();
            this->m_valid = m_link->isValid();
            m_link_valid = false;

            m_cast_offset = 0;
            m_link->delListner(this);

            // m_link->signal_modification.listen_stop(&m_task_input);
            // m_link->signal_validation.listen_stop(&m_task_input);
            // m_link->signal_invalidation.listen_stop(&m_task_input);

            notify_disconnection(this,m_link);
            m_link = NULL;
        }
    }

    void delOutput(BaseConnectable * ) override {}

    void getInputs(std::vector<BaseConnectable *> & c) const override {
        if (m_link) c.push_back(m_link);
    }

    void getOutputs(std::vector<BaseConnectable *> & ) const override {}

    bool hasInput() const override { return false; }

    bool hasOutput() const override { return false; }

    virtual ~DataNode() {
        //It is important to notify listeners of delete AS SOON AS POSSIBLE since the data may be used in task callbacks
        //Note that normall calling at BaseTDataContainer<T> is sufficient but for safety we call is here
        notify_delete_to_listeners();
    }

    const std::type_info & getTypeInfo() const override { return typeid(T); }

    bool saveValue() override {
        return ! hasFlag(core::BaseDataContainer::NO_SAVE);
    }

    void setSaveValue(bool b) override {
        if (b) delFlag(core::BaseDataContainer::NO_SAVE);
        else addFlag(core::BaseDataContainer::NO_SAVE);
    }

    void load_object(core::helper::TreeElement::SPtr e) override {
        for (auto it=e->attributes().cbegin();it!=e->attributes().cend();it++) {
            if (it->first == "classname") continue;
            else if (it->first == "template") continue;
            else if (it->first == "id") continue;
            else setAttribute(it->first,it->second);
        }

        load_value(e);
    }


    void save_object(core::helper::TreeElement::SPtr node) override {
        helper::TreeElement::SPtr component = helper::TreeElement::create("DataNode");
        component->setAttribute("classname", getClassName().c_str());

        if (! getTemplateName().empty())
            component->setAttribute("template", getTemplateName().c_str());

        if (! getNamespaceName().empty())
            component->setAttribute("namespace", getNamespaceName().c_str());

        component->setAttribute("id",getId());

        for (auto itd=getParams().cbegin();itd!=getParams().cend();itd++) {
            (*itd)->save(component);
//            auto d = (*itd);

//            component->setAttribute(d->getName(), d->getValueString());
        }

        save_value(component);

        node->insertEndChild(component);
    }

    void load_value(helper::TreeElement::SPtr e) {
        m_loaded = e;

        if (e->Attribute("value")) {
            std::stringstream ss(e->Attribute("value"));
            ss >> this->beginEdit();
            endEdit();
        } if (e->childs().size() == 1) {
            if (e->childs()[0]->Value() != "Value") {
                std::cerr << "Error loading of DataNode can only have one child named Value " << std::endl;
                return;
            }
            if (e->childs()[0]->Attribute("value") == NULL) {
                std::cerr << "Error loading of Value of DataNode needs one attribute named value " << std::endl;
                return;
            }

            std::stringstream ss(e->childs()[0]->Attribute("value"));
            ss >> this->beginEdit();
            endEdit();
        }
    }

    void save_value(helper::TreeElement::SPtr node) {
        if (saveValue()) {
            std::ostringstream ss;
            ss << this->m_value;
            node->setAttribute("value",ss.str());
        } else {
            if (m_loaded==NULL) return;

            if (hasFlag(SAVE_XML)) {
                if (m_loaded->Attribute("value")) {
                    node->setAttribute("value",m_loaded->Attribute("value"));
                } else {
                    if (m_loaded->childs().size() == 1 &&
                        m_loaded->childs()[0]->Value() == "Value" &&
                        m_loaded->childs()[0]->Attribute("value") != NULL) {
                        node->setAttribute("value",m_loaded->childs()[0]->Attribute("value"));
                    }
                }
            }
        }
    }

    virtual void init() override {
        DataEvent_Init(this) << this->m_value;
    }

    const std::string & getHelp() const override { return m_help; }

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

            this->m_value = *((const T*) ((char *) m_link->getValueVoid() + m_cast_offset));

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

    void endEdit() override {
        this->m_modifications++;

        if (DataEvent_Validity(this) << this->m_value) this->validate();
        else this->invalidate();

        this->signal_modification.notify_event(this);
    }

    long getNbModification() const override {
        if (m_link && m_link_valid) return m_link->getNbModification();
        return this->m_modifications;
    }

    const void * getValueVoid() const override {
        if (m_link && m_link_valid) {
            return reinterpret_cast<const T*>(m_link->getValueVoid());
        }

        return (const void*) &this->m_value;
    }

    void * beginEditVoid() override  {
        //do not break link
        if (m_link && m_link_valid) {
            //            std::cout << "COPY BEFORE VAL " << this->m_value << std::endl;
            //            std::cout << "COPY BEFORE LINK " << *((const T*) ((char *) m_link->getValueVoid() + m_cast_offset)) << std::endl;

            this->m_value = *((const T*) ((char *) m_link->getValueVoid() + m_cast_offset));

            //            std::cout << "COPY AFTER " << this->m_value << std::endl;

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
        //nothing to do the value will never be saved here
        if (m_link && m_link_valid) {
            this->m_modifications = m_link->getNbModification();
            this->m_valid = m_link->isValid();
        }

        m_link_valid = false;
        std::string line(v);
        std::stringstream ss(line);
        ss >> beginEdit();
        endEdit();
    }

    BaseConnectable * getConnectable(const std::string & name, const std::string & /*type*/) override {
        if (auto l = getParam(name).lock()) return l.get();
        return this;
    }

    std::string getDefaultValueString() const override { return ""; }


private:
    BaseDataContainer* m_link;
    int m_cast_offset;
    bool m_link_valid;

    helper::TreeElement::SPtr m_loaded;
    std::string m_help;
    T m_value;
    long m_modifications;

private:
    void setup() override {
        m_className = core::helper::NameDecoder::decodeClassName(typeid(T));
        m_templateName = core::helper::NameDecoder::decodeTemplateName(typeid(T));
        m_namespaceName = core::helper::NameDecoder::decodeNamespaceName(typeid(T));
        setName(m_className + std::to_string(getNbCreatedNodes()));
    }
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
