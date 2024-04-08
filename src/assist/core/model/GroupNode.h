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
#include <unordered_set>

#include <assist/core/model/links/Params.h>
#include <assist/core/model/links/DataLinks.h>
#include <assist/core/model/links/DataOut.h>
#include <assist/core/model/links/Signals.h>
#include <assist/core/helper/AdvancedTimer.h>
#include <assist/core/helper/NameDecoder.h>
#include <assist/core/model/TaskEvent.h>
#include <assist/core/model/LocalTask.h>

namespace assist::core {

class GroupNode : public virtual InternalDataOwner, public ParametricObject {
    friend class Context;

public:

    typedef std::shared_ptr<GroupNode> SPtr;
    typedef std::weak_ptr<GroupNode> WPtr;

    Params<std::string> d_name;
    Params<bool> d_printLog;

    GroupNode()
    : d_name(initParams(&d_name, "name", "Name of the component"))
    , d_printLog(initParams(&d_printLog, false, "printLog", "Print the log of the component on terminal"))
    , m_internalData(this)
    , m_id((long) this)
    {}

    virtual ~GroupNode() {}

    void setName(const std::string & name) { d_name.setValue(name); }

    virtual const std::string & getName() const { return d_name.getValue(); }

    const std::type_info& getTypeInfo() const { return typeid(*this); }

    InternalDataContainer & internalData() override { return m_internalData; }

    const InternalDataContainer & internalData() const  { return m_internalData; }

    size_t getId() { return m_id; }

private:
    InternalDataContainer m_internalData;
    size_t m_id;
};


}
