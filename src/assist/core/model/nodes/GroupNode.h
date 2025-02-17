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
#include <assist/core/model/nodes/BaseNode.h>

namespace assist::core {

class GroupNode : public BaseNode {
    friend class Context;

public:

    typedef std::shared_ptr<GroupNode> SPtr;
    typedef std::weak_ptr<GroupNode> WPtr;

    virtual ~GroupNode() {}

    const std::type_info& getTypeInfo() const override { return typeid(*this); }

    void load_object(core::helper::TreeElement::SPtr node) override;

    void save_object(core::helper::TreeElement::SPtr node) override;

    BaseConnectable * getConnectable(const std::string & /*name*/, const std::string & /*type*/) override;

private:
    void setup() override {
        m_className = core::helper::NameDecoder::decodeClassName(typeid(*this));
        m_templateName = core::helper::NameDecoder::decodeTemplateName(typeid(*this));
        m_namespaceName = core::helper::NameDecoder::decodeNamespaceName(typeid(*this));
        setName(m_className + std::to_string(getNbCreatedNodes()));
    }
};


}
