#pragma once

#include <assist/core/model/Base.h>
#include <assist/core/model/links/Params.h>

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

    DataNode()
    : d_name(initParams(&d_name, "name", "Name of the component"))
    , d_saveValue(initParams(&d_saveValue,true, "saveValue", "Name of the component"))
    , m_internalData(this) {
        DataEvent_Create(this) << this->m_value;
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

    template<class R>
    static inline std::string decodeClassName() {
        return helper::NameDecoder::decodeClassName(typeid(R));
    }

    static const std::type_info & getTemplateTypeInfo() { return typeid(T); }

    template<class R>
    static inline std::string decodeNamespaceName() {
        return helper::NameDecoder::decodeNamespaceName(R::getTemplateTypeInfo());
    }

    template<class R>
    static inline std::string decodeTemplateName() {
        return helper::NameDecoder::decodeTemplateName(typeid(R));
    }

    BaseParameter::WPtr getParam(const std::string & name) override {
        return getObjectFromName(name,m_setParams);
    }

    void load_object(core::helper::TreeElement::SPtr e) override {
        for (auto it=e->attributes().cbegin();it!=e->attributes().cend();it++) {
            if (it->first == "classname") continue;
            else if (it->first == "template") continue;
            else if (it->first == "value") continue;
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

        if(saveValue()) save_value(component);

        node->insertEndChild(component);
    }

    void load_value(helper::TreeElement::SPtr e) {
        for(unsigned i=0;i<e->childs().size();i++) {
            if (e->childs()[i]->Value() == "Value") {
                if (e->childs()[i]->Attribute("value")) {
                    for (auto it=e->childs()[i]->attributes().cbegin();it!=e->childs()[i]->attributes().cend();it++) {
                        if (it->first == "value") {
                            std::stringstream ss(it->second);
                            ss >> this->beginEdit();
                            endEdit();
                        } else {
                            std::cerr << "Cannot load param " << it->first << " in Value of data node" << std::endl;
                        }
                    }
                } else {
                    std::cerr << "Cannot load Datanode Value since param value is not found" << std::endl;
                }
            } else {
                std::cerr << "Cannot load Datanode child " << e->childs()[i]->Value() << std::endl;
            }
        }
    }

    void save_value(helper::TreeElement::SPtr node) {
        helper::TreeElement::SPtr value = helper::TreeElement::create("Value");
//            component->setAttribute("value",getValueString());
        std::ostringstream ss;
        ss << this->m_value;
        value->setAttribute("value",ss.str());

        node->insertEndChild(value);
    }

    void load_connection(core::helper::TreeElement::SPtr ) override {}

    void save_connection(core::helper::TreeElement::SPtr ) override {}

    virtual void init() override {
        DataEvent_Init(this) << this->m_value;
    }

private:
    InternalDataContainer m_internalData;

    template<class P>
    inline std::weak_ptr<P> getObjectFromName(std::string name,const std::set<std::shared_ptr<P> > & ctx) {
        for (auto it=ctx.cbegin();it!=ctx.cend();it++) {
            if ((*it)->getName() == name) return (*it);
        }
        return std::weak_ptr<P>();
    }
};


}
