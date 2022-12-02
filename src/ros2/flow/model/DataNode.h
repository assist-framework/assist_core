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

#include <ros2/flow/model/Base.h>
#include <ros2/flow/model/Params.h>

namespace ros2::flow {

template<class T>
class DataNode : public BaseDataNode, virtual public BaseTDataContainer<T> {
public:

    Params<std::string> d_name;

    DataNode()
    : d_name(initParams(&d_name, "name", "Name of the component")) {}

    virtual ~DataNode() {}

    std::string getName() const override {
        return d_name.getValue();
    }

    void setName(const std::string & name) override {
        d_name.setValue(name);
    }

    InternalDataContainer & internalData() override { return m_internalData; }

    const std::type_info & getTypeInfo() const { return typeid(T); }

    void save(TiXmlElement & component) override {

        for (auto itd=getParams().cbegin();itd!=getParams().cend();itd++) {
            auto d = (*itd);

//            if (! d->isModified()) continue;
//            if (d->hasOption(DataOption::NO_SAVE)) continue;

            component.SetAttribute(d->getName(), d->getValueString());
        }
    }

private:
    InternalDataContainer m_internalData;

};


}
