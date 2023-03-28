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

template<class T>
class DataNode : virtual public BaseTDataContainer<T>, virtual public BaseDataNode  {
public:


    DataNode()
    : d_name(initParams(&d_name, "name", "Name of the component"))
    , d_saveValue(initParams(&d_saveValue,true, "saveValue", "Name of the component"))
    , d_loadValue(initParams(&d_loadValue,d_saveValue.getValue(), "loadValue", "Name of the component")) {}

    virtual ~DataNode() {}

    std::string getName() const override {
        return d_name.getValue();
    }

    void setName(const std::string & name) override {
        d_name.setValue(name);
    }

	virtual InternalDataContainer & internalData() override { return m_internalData; }


	virtual const std::type_info & getTypeInfo() const override { return typeid(T); }

	virtual bool saveValue() { return d_saveValue.getValue(); }

	virtual bool loadValue() { return d_loadValue.getValue(); }

    Params<std::string> d_name;
    Params<bool> d_saveValue;
    Params<bool> d_loadValue;

private:
    InternalDataContainer m_internalData;

};


}
