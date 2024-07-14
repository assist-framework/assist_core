#pragma once

#include <assist/core/model/Base.h>
#include <assist/core/model/links/Params.h>
#include <assist/core/model/links/DataLinks.h>
#include <assist/core/model/links/DataOut.h>
#include <assist/core/model/BaseNode.h>

namespace assist::core {

template<class T>
class DataLinkOut;

template<class T>
class DataNode : public BaseDataNode {
public:

    typedef std::shared_ptr<DataNode<T> > SPtr;
    typedef std::weak_ptr<DataNode<T> > WPtr;

	Params<std::string> d_name;
    Params<bool> d_saveValue;

    DataNode()
    : d_name(initParams(&d_name, "name", "Name of the component"))
    , d_saveValue(initParams(&d_saveValue,true, "saveValue", "Name of the component"))
    , m_internalData(this)
    , m_loaded(NULL)
    , m_value(T())
    , m_modifications(0)
    , m_caster(helper::CanCast::create(typeid(T))) {
        DataEvent_Create(this) << this->m_value;
    }

    bool canAddInput(BaseConnectable * ) override { return false; }

    bool canAddOutput(BaseConnectable * ) override { return false; }

    void addInput(BaseConnectable * ) override {}

    void addOutput(BaseConnectable * ) override {}

    void delInput(BaseConnectable * ) override {}

    void delOutput(BaseConnectable * ) override {}

    void getInputs(std::vector<BaseConnectable *> & ) const override {}

    void getOutputs(std::vector<BaseConnectable *> & ) const override {}

    bool hasInput() const override { return false; }

    bool hasOutput() const override { return false; }

    virtual ~DataNode() {
        //It is important to notify listeners of delete AS SOON AS POSSIBLE since the data may be used in task callbacks
        //Note that normall calling at BaseTDataContainer<T> is sufficient but for safety we call is here
        notify_delete_to_listeners();
    }

    const std::string & getName() const override { return d_name.getValue(); }

    void setName(const std::string & name) override { d_name.setValue(name); }

    InternalDataContainer & internalData() override { return m_internalData; }

    const std::type_info & getTypeInfo() const override { return typeid(T); }

    bool saveValue() override { return d_saveValue.getValue(); }

    void setSaveValue(bool b) override { d_saveValue.setValue(b); }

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

    virtual void init() override {
        DataEvent_Init(this) << this->m_value;
    }

    const std::string & getHelp() const override { return m_help; }

    void copyVoidValueFromData(BaseDataContainer * data) override {
        if (! m_caster->canCast(data->getTypeInfo())) {
            std::cerr << "Cannot cast type " << helper::NameDecoder::decodeFullClassName(getTypeInfo()) << " to " << helper::NameDecoder::decodeFullClassName(data->getTypeInfo()) << std::endl;
            return;
        }

        T * src;
        m_caster->doCast(typeid(T),(void**) &src,data->getValueVoid());

        CopyData<std::is_copy_constructible<T>::value>::doCopy(beginEdit(),*src);
        endEdit();
    }

    void copyVoidValueToData(BaseDataContainer * data) const override {
        if (! m_caster->canCast(data->getTypeInfo())) {
            std::cerr << "Cannot cast type " << helper::NameDecoder::decodeFullClassName(getTypeInfo()) << " to " << helper::NameDecoder::decodeFullClassName(data->getTypeInfo()) << std::endl;
            return;
        }

        T * dst;
        m_caster->doCast(typeid(T),(void**) &dst,data->beginEditVoid());

        CopyData<std::is_copy_constructible<T>::value>::doCopy(*dst,getValue());
        data->endEdit();
    }

    T & beginEdit() { return this->m_value; }

    const T & getValue() const { return this->m_value; }

    void endEdit() override {
        this->m_modifications++;

        if (DataEvent_Validity(this) << this->m_value) this->validate();
        else this->invalidate();

        this->signal_modification.notify_event(this);
    }

    long getNumberOfModification() const override { return this->m_modifications; }

    const void * getValueVoid() const override { return (const void*) &this->m_value; }

    void * beginEditVoid() override  { return (void*) &this->m_value; }

    inline void setValue(const T & v) {
        beginEdit() = v;
        endEdit();
    }

    virtual std::string getValueString() const override {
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

    BaseConnectable * getConnectable(const std::string & name, const std::string & type) override {
        if (type == "param") {
            if (auto l = getParam(name).lock()) return l.get();
        }

        return this;
    }

    ConnectionType getType() const override { return LINK_DATA; }

private:
    InternalDataContainer m_internalData;
    helper::TreeElement::SPtr m_loaded;
    std::string m_help;
    T m_value;
    long m_modifications;
    helper::CanCast::UPtr m_caster;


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
