#pragma once

#include <typeinfo>
#include <memory>

namespace assist::core::helper {

class CanCast {
public:
    typedef std::unique_ptr<CanCast> UPtr;

    virtual bool canCast(const std::type_info &) = 0;

    virtual bool isEq(const std::type_info & p) = 0;

    virtual void doCast(const std::type_info & p,void ** obj,void * data) = 0;

    static UPtr create(const std::type_info & p);
};

}
