#pragma once

#include <string>
#include <vector>
#include <iostream>
#include <assist/core/model/Base.h>
#include <assist/core/helper/NameDecoder.h>
#include <assist/core/model/TaskNode.h>
#include <assist/core/factory/ClassEntry.h>
#include <assist/core/ObjectFactory.h>

namespace assist::core {

class TaskFactory : public ObjectFactory {
    friend class RegisterObject;
    friend class ObjectFactory;
private:
/*
    class ClassEntry {

    public:
        typedef std::function<core::TaskNode*()> CreatFunc_TaskNode;

        ClassEntry() {}

        ClassEntry(const ClassEntry & c)
        : _classname(c._classname)
        , _namespace(c._namespace)
        , _templateName(c._templateName)
        , _creatorFuncTask(c._creatorFuncTask) {}

        ClassEntry(const std::string & name, const std::string & name_space, const std::string & templateName,
                       CreatFunc_TaskNode f_task)
        : _classname(name)
        , _namespace(name_space)
        , _templateName(templateName)
        , _creatorFuncTask(f_task) {}

        ClassEntry & operator=(const ClassEntry & e) {
            _classname = e._classname;
            _namespace = e._namespace;
            _templateName = e._templateName;
            _creatorFuncTask = e._creatorFuncTask;
            return *this;
        }

        std::string getDefaultName() {
            _ncreated++;
            return std::string("Task_") + _classname + std::to_string(_ncreated);
        }

        std::string _classname;
        std::string _namespace;
        std::string _templateName;
        CreatFunc_TaskNode _creatorFuncTask;
        unsigned _ncreated;
    };

    typedef std::map<std::string, std::map<std::string, ClassEntry> > EntryMap;

    static const EntryMap & getEntries() {
        return getInstance()->m_task_entries;
    }

    static ClassEntry * getEntry(core::BaseObjectDescription * args) {
        auto it = getInstance()->m_task_entries.find(args->className);
        if (it == getInstance()->m_task_entries.cend()) return NULL;

        auto it_template = it->second.find(args->templateName);
        if (it_template == it->second.end()) return NULL;

        return &it_template->second;
    }

private:
    static TaskFactory* getInstance();

    template<class T>
    static core::TaskNode * create_task() {
        return new T();
    }

    void addEntry(const std::string & class_name,const std::string & name_space,const std::string & templateName,
                  ClassEntry::CreatFunc_TaskNode creatorFunc_task) {
        auto it = m_task_entries.find(templateName);
        if (it!=m_task_entries.cend()) {
            std::map<std::string, ClassEntry> & class_template_data = m_task_entries[class_name];

            auto it_template = class_template_data.find(templateName);
            if (it_template!=class_template_data.cend()) {
                std::cerr << "Error " << class_name << " has already registered template " << templateName << std::endl;
            }

            class_template_data[templateName] = ClassEntry(class_name,name_space,templateName,
                                                               creatorFunc_task);
        } else {
            m_task_entries[class_name][templateName] = ClassEntry(class_name,name_space,templateName,
                                                                  creatorFunc_task);
        }
    }

    template<class RealObject>
    static void add() {
        std::string name = core::helper::NameDecoder::decodeClassName(typeid(RealObject));
        std::string name_space = core::helper::NameDecoder::decodeNamespaceName(typeid(RealObject));
        std::string templateName = core::helper::NameDecoder::decodeTemplateName(typeid(RealObject));

        TaskFactory::getInstance()->addEntry(name,name_space,templateName,
                                             &create_task<RealObject>);
    }
*/
    typedef std::map<std::string, std::map<std::string, ClassEntry::SPtr> > EntryMap;

    ClassEntry::SPtr getEntry(BaseObjectDescription* arg) override {
        std::string className = arg->className;
        std::string templateName = arg->templateName;
        std::string namespaceName = arg->namespaceName;

        for (auto it=m_entries.cbegin();it!=m_entries.cend();it++) {
            ClassEntry::SPtr entry = *it;

            if (entry->_className == className &&
                (templateName.empty() || templateName==arg->templateName) &&
                (namespaceName.empty() || namespaceName==arg->namespaceName)) {
                return entry;
            }
        }

        return NULL;
    }

    void register_entry(ClassEntry::SPtr entry) override {
        m_entries.insert(entry);

//        auto it = m_task_entries.find(entry->_templateName);
//        if (it!=m_task_entries.cend()) {
//            std::map<std::string, ClassEntry::SPtr> & class_template_data = m_task_entries[entry->_className];

//            auto it_template = class_template_data.find(entry->_templateName);
//            if (it_template!=class_template_data.cend()) {
//                std::cerr << "Error " << entry->_className << " has already registered template " << entry->_templateName << std::endl;
//            }

//            class_template_data[entry->_templateName] = entry;
//        } else {
//            m_task_entries[entry->_className][entry->_templateName] = entry;
//        }
    }

    const std::string getName() const override { return "Task"; }

    FactoryIterator::SPtr iterator() const override {
        return FactoryIterator::SPtr(new DefaultFactoryIterator(m_entries));
    }

private:
//    EntryMap m_task_entries;
//    EntryMap m_task_entries;
    std::set<ClassEntry::SPtr> m_entries;

    TaskFactory() {}

};

}
