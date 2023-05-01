#pragma once

#include <string>
#include <vector>
#include <iostream>
#include <assist/core/model/Base.h>
#include <assist/core/helper/NameDecoder.h>
#include <assist/core/model/TaskNode.h>
#include <assist/core/factory/ClassEntry.h>

namespace assist::core::factory {

class TaskFactory {
    friend class RegisterObject;
public:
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

    static NamespaceMapEntries::SPtr getEntries() {
        NamespaceMapEntries::SPtr sptr(new NamespaceMapEntries());

        for (auto it=getInstance()->m_task_entries.cbegin();it!=getInstance()->m_task_entries.cend();it++) {
            for (auto it2=it->second.cbegin();it2!=it->second.cend();it2++) {
                const core::factory::TaskFactory::ClassEntry & entry = it2->second;
                sptr->add(entry._namespace,entry._classname,entry._templateName);
            }
        }

        return sptr;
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

private:
    EntryMap m_task_entries;

    TaskFactory() {}

};

}
