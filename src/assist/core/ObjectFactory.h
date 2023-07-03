#pragma once

#include <string>
#include <vector>
#include <iostream>
#include <assist/core/model/Base.h>
#include <assist/core/helper/NameDecoder.h>
#include <assist/core/factory/DataFactory.h>
#include <assist/core/factory/LinkFactory.h>
#include <assist/core/factory/TaskFactory.h>

namespace assist::core {

class ObjectFactory {
    friend class Context;

    static BaseNode::SPtr createObject(BaseObjectDescription* arg) {
        if (BaseNode::SPtr node = createData(arg)) return node;
        else if (TaskNode::SPtr task = createTask(arg)) return task;
        else return NULL;
    }

    static BaseDataNode::SPtr createData(BaseObjectDescription* arg) {
        if (factory::DataFactory::ClassEntry * entry = core::factory::DataFactory::getEntry(arg)) {
            auto res = entry->_creatorFuncData();
            res->m_className = entry->_classname;
            res->m_templateName = entry->_templateName;
            res->setName(entry->getDefaultName());
            for (auto it=arg->attributes.cbegin();it!=arg->attributes.cend();it++) {
                res->setAttribute(it->first.c_str(),it->second.c_str());
            }
            return BaseDataNode::SPtr(res);
        }

        return NULL;
    }

    static TaskNode::SPtr createTask(BaseObjectDescription* arg) {
        if (factory::TaskFactory::ClassEntry * entry = core::factory::TaskFactory::getEntry(arg)) {
            auto res = entry->_creatorFuncTask();
            res->m_className = entry->_classname;
            res->m_templateName = entry->_templateName;
            res->setName(entry->getDefaultName());
            for (auto it=arg->attributes.cbegin();it!=arg->attributes.cend();it++) {
                res->setAttribute(it->first.c_str(),it->second.c_str());
            }
            return TaskNode::SPtr(res);
        }

        return NULL;
    }


};


namespace factory {

class RegisterObject {
public:

    RegisterObject(const std::string& /*description*/) {}

    template<class RealObject>
    RegisterObject& add_task() {
        factory::TaskFactory::add<RealObject>();
        return *this;
    }

    template<class RealObject>
    RegisterObject& add_data() {
        factory::DataFactory::add<RealObject>();
        return *this;
    }

    operator int() { return 0; }

};

}

typedef factory::RegisterObject RegisterObject;

}
