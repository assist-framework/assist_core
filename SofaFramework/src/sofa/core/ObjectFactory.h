#pragma once

#include <string>
#include <vector>
#include <iostream>
#include <sofa/core/objectmodel/Base.h>
#include <sofa/core/objectmodel/BaseObject.h>

namespace sofa {

namespace core {

namespace objectmodel {

class BaseObject;

} // objectmodel

class ObjectFactory {
public:

    class ClassInfo {
    public:
        std::string className;
        std::string templateName;
        std::string namespaceName;
    };

    class Creator {
    public:
        typedef std::shared_ptr<Creator> SPtr;

        template<class T>
        static core::objectmodel::BaseObject::SPtr creatorFunc() {
            return objectmodel::New<T>();
        }

        typedef core::objectmodel::BaseObject::SPtr (*CreatorFunction)();

        core::objectmodel::BaseObject::SPtr createInstance(objectmodel::BaseObjectDescription * desc) {
            core::objectmodel::BaseObject::SPtr  res = _creator();
            if (res == NULL) return NULL;

            for (auto it=desc->attributes.cbegin();it!=desc->attributes.cend();it++) {
                res->setAttribute(it->first.c_str(),it->second.c_str());
            }

            return res;
        }

        ClassInfo _info;
        CreatorFunction _creator;

        const ClassInfo * getClass() {
            return &_info;
        }
    };

    class ClassEntry {
    public:
        typedef std::shared_ptr<ClassEntry> SPtr;
        std::string _className;
        std::string _namespace;
        std::map<std::string, Creator::SPtr>  creatorMap;
    };

    void addEntry(ClassEntry entry) {
        m_entries[entry._className] = ClassEntry::SPtr(new ClassEntry(entry));
    }

    core::objectmodel::BaseObject::SPtr createObject(objectmodel::BaseObjectDescription* arg) {
        if (m_entries.find(arg->className) == m_entries.end()) {
            std::cerr << "Error class "  << arg->className << " is not registered" << std::endl;
            return NULL;
        }

        sofa::core::ObjectFactory::ClassEntry::SPtr entry = m_entries[arg->className];

        if (arg->templateName.empty()) {
            return entry->creatorMap.begin()->second->createInstance(arg);
        } else if (entry->creatorMap.find(arg->templateName) == entry->creatorMap.end()) {
            std::cerr << "Error : " << arg->className << " has no template " << arg->templateName << " registered " << std::endl;
            return NULL;//entry->creatorMap.begin()->createInstance(context, arg);
        } else {
            return entry->creatorMap[arg->templateName]->createInstance(arg);
        }
    }

    static ObjectFactory* getInstance() {
        static ObjectFactory* instance = NULL;
        if (instance == NULL) instance = new ObjectFactory();
        return instance;
    }

    void getAllEntries(std::vector<sofa::core::ObjectFactory::ClassEntry::SPtr> & vec) {
        for (auto it=m_entries.cbegin();it!=m_entries.cend();it++) {
            vec.push_back((*it).second);
        }
    }

private:
    std::map<std::string, sofa::core::ObjectFactory::ClassEntry::SPtr> m_entries;

    ObjectFactory() {}
};

class RegisterObject {
public:

    RegisterObject(const std::string& /*description*/) {}

    template<class RealObject>
    RegisterObject& add() {
        std::string name = sofa::helper::NameDecoder::decodeClassName(typeid(RealObject));
        std::string name_space = sofa::helper::NameDecoder::decodeNamespaceName(typeid(RealObject));
        std::string templateName = sofa::helper::NameDecoder::decodeTemplateName(typeid(RealObject));

        m_alias.insert(name);
        m_namespace.insert(name_space);
        m_creator[templateName] = &ObjectFactory::Creator::creatorFunc<RealObject>;

        return *this;
    }

    RegisterObject& addAlias(std::string val) {
        m_alias.insert(val);
        return *this;
    }

    operator int() {
        for (auto itn=m_namespace.cbegin();itn!=m_namespace.cend();itn++) {
            std::string namespaceName = *itn;
            for (auto it=m_alias.cbegin();it!=m_alias.cend();it++) {
                std::string className = *it;

                ObjectFactory::ClassEntry entry;
                entry._className = className;
                entry._namespace = namespaceName;

                for (auto itt=m_creator.cbegin();itt!=m_creator.cend();itt++) {
                    ObjectFactory::Creator::SPtr creator(new ObjectFactory::Creator());
                    creator->_info.className = className;
                    creator->_info.templateName = itt->first;
                    creator->_info.namespaceName = namespaceName;
                    creator->_creator = itt->second;
                    entry.creatorMap[itt->first] = creator;
                }

                ObjectFactory::getInstance()->addEntry(entry);
            }

        }

        return 0;
    }

private :
    std::set<std::string> m_alias;
    std::set<std::string> m_namespace;
    std::map<std::string, ObjectFactory::Creator::CreatorFunction> m_creator; //template<->creator
};

}

}
