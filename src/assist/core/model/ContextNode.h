#pragma once

#include <set>
#include <map>
#include <string>
#include <iostream>
#include <typeinfo>
#include <limits>
#include <cmath>
#include <iostream>
#include <sstream>
#include <vector>
#include <functional>
#include <memory>

#include <assist/core/model/Base.h>
#include <assist/core/model/links/Params.h>
#include <assist/core/Context.h>

namespace assist::core {

class ContextNode : virtual public Context, virtual public BaseNode {
public:
    typedef std::shared_ptr<ContextNode> SPtr;
    typedef std::weak_ptr<ContextNode> WPtr;

	Params<std::string> d_name;


	ContextNode()
    : d_name(initParams(&d_name, "name", "Name of the component"))
	{}

    virtual ~ContextNode() {}

    const std::string & getName() const override { return d_name.getValue(); }

    void setName(const std::string & name) override { d_name.setValue(name); }

	virtual InternalDataContainer & internalData() { return m_internalDatas; }

	virtual const InternalDataContainer & internalData() const { return m_internalDatas; }

};


}
