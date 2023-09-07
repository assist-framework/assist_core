#pragma once

#include <assist/core/model/Base.h>
#include <assist/core/model/links/Params.h>

namespace assist::core {

template<class T>
class DataLinkOut;

template<class T>
class DataNode : virtual public BaseTDataContainer<T>, virtual public BaseDataNode {
public:
	Params<std::string> d_name;
    Params<bool> d_saveValue;

    DataNode()
    : d_name(initParams(&d_name, "name", "Name of the component"))
    , d_saveValue(initParams(&d_saveValue,true, "saveValue", "Name of the component"))
    , m_internalData(this) {
        DataEvent_Init init(this);
        init<<this->m_value;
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

//    void addWriter(BaseDataLinkOut* link ) override { m_writer.insert(link); }

//    void delWriter(BaseDataLinkOut* link ) override { m_writer.erase(link); }

//    bool hasWriter() const override { return !m_writer.empty(); }

//    BaseDataContainer*  getData() override { return this; }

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

    void load_object(core::helper::TreeElement::SPtr node) override {
        if (node->Attribute("id")) {
            size_t id;
            std::stringstream ss(node->Attribute("id"));
            ss>>id;
            setId(id);
        }
    }


    void save_object(core::helper::TreeElement::SPtr node) override {
        auto object = this;

        helper::TreeElement::SPtr component = helper::TreeElement::create("DataNode");
        component->setAttribute("classname", object->getClassName().c_str());

        for (auto itd=object->getParams().cbegin();itd!=object->getParams().cend();itd++) {
            auto d = (*itd);

            component->setAttribute(d->getName(), d->getValueString());
        }

        if (! object->getTemplateName().empty())
            component->setAttribute("template", object->getTemplateName().c_str());
        if (! object->getNamespaceName().empty())
            component->setAttribute("namespace", object->getNamespaceName().c_str());
        if(object->saveValue())
            component->setAttribute("value",object->getValueString());

        component->setAttribute("id",object->getId());

        node->insertEndChild(component);
    }

private:
    InternalDataContainer m_internalData;
//    std::set<BaseDataLinkOut*> m_writer;

    template<class P>
    inline std::weak_ptr<P> getObjectFromName(std::string name,const std::set<std::shared_ptr<P> > & ctx) {
        for (auto it=ctx.cbegin();it!=ctx.cend();it++) {
            if ((*it)->getName() == name) return (*it);
        }
        return std::weak_ptr<P>();
    }
};


}
