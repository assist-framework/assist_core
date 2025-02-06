#pragma once

#include <string>
#include <vector>
#include <iostream>
#include <assist/core/model/Base.h>
#include <assist/core/helper/NameDecoder.h>
#include <assist/core/model/nodes/TaskNode.h>
#include <assist/core/factory/ClassEntry.h>
#include <assist/core/ObjectFactory.h>

namespace assist::core {

class TaskFactory : public ObjectFactory {
    friend class RegisterObject;
    friend class ObjectFactory;
public:
    void register_entry(ClassEntry::SPtr entry) override {
        m_entries.insert(entry);
    }

    const std::string getName() const override { return "Task"; }

    FactoryIterator::SPtr iterator() const override {
        return FactoryIterator::SPtr(new DefaultFactoryIterator(m_entries));
    }

    bool hasTask() const override { return true; }

    bool hasData() const override { return false; }

    static TaskFactory * getInstance();

private:
    std::set<ClassEntry::SPtr> m_entries;

    TaskFactory() {}
};

}
