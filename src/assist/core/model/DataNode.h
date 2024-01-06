#pragma once

#include <assist/core/model/Base.h>
#include <assist/core/model/links/Params.h>
#include <assist/core/model/links/DataLinks.h>
#include <assist/core/model/links/DataOut.h>

namespace assist::core {

template<class T>
class DataLinkOut;

template<class T>
class DataNode : virtual public BaseTDataContainer<T>, virtual public BaseDataNode {
public:

    typedef std::shared_ptr<DataNode<T> > SPtr;
    typedef std::weak_ptr<DataNode<T> > WPtr;

	Params<std::string> d_name;
    Params<bool> d_saveValue;
//    Params<bool> d_valid;

    DataNode()
    : d_name(initParams(&d_name, "name", "Name of the component"))
    , d_saveValue(initParams(&d_saveValue,true, "saveValue", "Name of the component"))
//    , d_valid(initParams(&d_valid,false, "valid", "Name of the component"))
    , m_internalData(this)
    , m_loaded(NULL) {
        DataEvent_Create(this) << this->m_value;

//        d_valid.addCallback([this]() {
//            if (d_valid.getValue()) validate();
//            else invalidate();
//        });
    }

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

    BaseParameter::WPtr getParam(const std::string & name) override {
        return getObjectFromName(name,m_setParams);
    }

    void load_object(core::helper::TreeElement::SPtr e) override {
        for (auto it=e->attributes().cbegin();it!=e->attributes().cend();it++) {
            if (it->first == "classname") continue;
            else if (it->first == "template") continue;
            else if (it->first == "id") {
                size_t id;
                std::stringstream ss(it->second);
                ss>>id;
                setId(id);
            } else setAttribute(it->first,it->second);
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
            auto d = (*itd);

            component->setAttribute(d->getName(), d->getValueString());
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

    bool load_connection(core::helper::TreeElement::SPtr ) override { return false; }

    void save_connection(core::helper::TreeElement::SPtr ) override {}

    virtual void init() override {
        DataEvent_Init(this) << this->m_value;
    }

private:
    InternalDataContainer m_internalData;
    helper::TreeElement::SPtr m_loaded;

    template<class P>
    inline std::weak_ptr<P> getObjectFromName(std::string name,const std::set<std::shared_ptr<P> > & ctx) {
        for (auto it=ctx.cbegin();it!=ctx.cend();it++) {
            if ((*it)->getName() == name) return (*it);
        }
        return std::weak_ptr<P>();
    }
};


}
