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
#include <assist/core/model/links/DataComposite.h>

namespace assist::core {

template<class T>
class DataNode : virtual public BaseTDataContainer<T>, virtual public BaseDataNode  {
public:

    Params<std::string> d_name;
    Params<bool> d_saveValue;
    Params<bool> d_loadValue;

    DataNode()
    : d_name(initParams(&d_name, "name", "Name of the component"))
    , d_saveValue(initParams(&d_saveValue,true, "saveValue", "Name of the component"))
    , d_loadValue(initParams(&d_loadValue,d_saveValue.getValue(), "loadValue", "Name of the component")) {}

    virtual ~DataNode() {}

    const std::string & getName() const override { return d_name.getValue(); }

    void setName(const std::string & name) override { d_name.setValue(name); }

    InternalDataContainer & internalData() override { return m_internalData; }

    const std::type_info & getTypeInfo() const override { return typeid(T); }

    bool saveValue() override { return d_saveValue.getValue(); }

    bool loadValue() override { return d_loadValue.getValue(); }

private:
    InternalDataContainer m_internalData;

};


}
