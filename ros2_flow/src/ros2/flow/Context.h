#pragma once

#include <ros2/flow/BaseObject.h>

namespace ros2::flow {

class Context {
public:
    typedef std::shared_ptr<Context> SPtr;

    static Context::SPtr & getRootContext() {
        static Context::SPtr rootCtx = NULL;
        if (rootCtx == NULL) rootCtx = std::shared_ptr<Context>(new Context());
        return rootCtx;
    }

    std::vector<BaseObject::SPtr> & getObjects() { return m_objects; }

    const std::vector<BaseObject::SPtr> & getObjects() const { return m_objects; }

private:
    Context() {}

    std::vector<BaseObject::SPtr> m_objects;
};

}
