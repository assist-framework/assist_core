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

class GroupNode : public BaseNode {
public:

    typedef std::shared_ptr<GroupNode> SPtr;
    typedef std::weak_ptr<GroupNode> WPtr;

    Params<std::string> d_name;
    Params<bool> d_printLog;

    GroupNode()
    : d_name(initParams(&d_name, "name", "Name of the component"))
    , d_printLog(initParams(&d_printLog, false, "printLog", "Print the log of the component on terminal"))
    , m_internalData(this)
    {}

    virtual ~GroupNode() {}

    void setName(const std::string & name) override { d_name.setValue(name); }

    virtual const std::string & getName() const override { return d_name.getValue(); }

    InternalDataContainer & internalData() override { return m_internalData; }

    const InternalDataContainer & internalData() const  { return m_internalData; }

    const std::type_info& getTypeInfo() const override { return typeid(*this); }

    virtual void load_object(core::helper::TreeElement::SPtr /*node*/) override {}

    virtual void save_object(core::helper::TreeElement::SPtr /*node*/) override {}

    virtual bool load_connection(core::helper::TreeElement::SPtr /*connection*/) override { return true; }

    virtual void save_connection(core::helper::TreeElement::SPtr /*root*/) override {}

    virtual const std::set<BaseNode::SPtr> & get_grouped_nodes() const { return m_grouped_nodes; }

    virtual void add_grouped_node(BaseNode::SPtr n) { m_grouped_nodes.insert(n); }

    virtual void del_grouped_node(BaseNode::SPtr n) { m_grouped_nodes.erase(n); }

protected:
    InternalDataContainer m_internalData;
    std::set<BaseNode::SPtr> m_grouped_nodes;
};


}
