#pragma once

#include <set>
#include <map>
#include <string>
#include <iostream>
#include <typeinfo>
#include <limits>
#include <math.h>
#include <iostream>
#include <sstream>
#include <vector>
#include <functional>
#include <memory>

#include <assist/core/model/Base.h>
#include <assist/core/model/Params.h>

namespace assist::core {

class DataInitializer {
public:
    DataInitializer(BaseCompositeContainer * owner)
    : m_owner(owner){}

    void registerDataComposite(const BaseDataComposite * c) {
        m_owner->registerDataComposite((BaseDataComposite*) c);
    }

private:
    BaseCompositeContainer * m_owner;
};

template<class T>
const T& operator<<(DataInitializer &,const T & v) {
    return v;
}

template<class T>
class DataNode : virtual public BaseTDataContainer<T>, virtual public BaseDataNode, public virtual BaseCompositeContainer  {
private:
    std::set<BaseDataComposite*> m_composite;

public:
    Params<std::string> d_name;
    Params<bool> d_saveValue;
    Params<bool> d_loadValue;

    DataNode()
    : d_name(initParams(&d_name, "name", "Name of the component"))
    , d_saveValue(initParams(&d_saveValue,true, "saveValue", "Name of the component"))
    , d_loadValue(initParams(&d_loadValue,d_saveValue.getValue(), "loadValue", "Name of the component")) {
        DataInitializer i(this);
        i<<this->m_value;
    }

    virtual ~DataNode() {}

    const std::string & getName() const override { return d_name.getValue(); }

    void setName(const std::string & name) override { d_name.setValue(name); }

    InternalDataContainer & internalData() override { return m_internalData; }

    const std::type_info & getTypeInfo() const override { return typeid(T); }

    bool saveValue() override { return d_saveValue.getValue(); }

    bool loadValue() override { return d_loadValue.getValue(); }

    void registerDataComposite(BaseDataComposite * c) { m_composite.insert(c); }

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

private:
    InternalDataContainer m_internalData;

};


}
