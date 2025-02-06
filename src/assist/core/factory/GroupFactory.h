#pragma once

#include <string>
#include <vector>
#include <iostream>
#include <assist/core/model/Base.h>
#include <assist/core/helper/NameDecoder.h>
#include <assist/core/model/nodes/DataNode.h>
#include <assist/core/ObjectFactory.h>
#include <assist/core/factory/ClassEntry.h>

namespace assist::core {

class GroupFactory : public ObjectFactory {
    friend class RegisterObject;
    friend class ObjectFactory;
public:
    void register_entry(ClassEntry::SPtr arg) override {
        m_entries.insert(arg);
    }

    const std::string getName() const override { return "Group"; }

    FactoryIterator::SPtr iterator() const override {
        return FactoryIterator::SPtr(new DefaultFactoryIterator(m_entries));
    }

    bool hasTask() const override { return false; }

    bool hasData() const override { return true; }

    static GroupFactory * getInstance();

private:
    std::set<ClassEntry::SPtr> m_entries;

    GroupFactory() {}
};

}
