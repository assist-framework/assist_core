#pragma once

#include <string>
#include <vector>
#include <iostream>
#include <assist/core/model/Base.h>
#include <assist/core/helper/NameDecoder.h>
#include <assist/core/model/DataNode.h>
#include <assist/core/ObjectFactory.h>
#include <assist/core/factory/LinkFactory.h>
#include <assist/core/factory/ClassEntry.h>

namespace assist::core {

class DataFactory : public ObjectFactory {
    friend class RegisterObject;
    friend class ObjectFactory;
public:

/*
    class ClassEntry {
    public:
        typedef std::function<core::BaseDataNode*()> CreatFunc_BaseDataNode;

        ClassEntry() {}

        ClassEntry(const ClassEntry & c)
        : _classname(c._classname)
        , _namespace(c._namespace)
        , _templateName(c._templateName)
        , _creatorFuncData(c._creatorFuncData) {}

        ClassEntry(const std::string & name, const std::string & name_space, const std::string & templateName,
                       CreatFunc_BaseDataNode f_data)
        : _classname(name)
        , _namespace(name_space)
        , _templateName(templateName)
        , _creatorFuncData(f_data) {}

        ClassEntry & operator=(const ClassEntry & e) {
            _classname = e._classname;
            _namespace = e._namespace;
            _templateName = e._templateName;
            _creatorFuncData = e._creatorFuncData;
            return *this;
        }

        std::string getDefaultName() {
            _ncreated++;
            return std::string("Data_") + _classname + std::to_string(_ncreated);
        }

        std::string _classname;
        std::string _namespace;
        std::string _templateName;
        CreatFunc_BaseDataNode _creatorFuncData;
        unsigned _ncreated;
    };

    typedef std::map<std::string, std::map<std::string, ClassEntry> > EntryMap;

    static const EntryMap & getEntries() {
        return getInstance()->m_data_entries;
    }

    static ClassEntry * getEntry(core::BaseObjectDescription * arg) {
        auto it = getInstance()->m_data_entries.find(arg->className);
        if (it == getInstance()->m_data_entries.cend()) return NULL;

        auto it_template = it->second.find(arg->templateName);
        if (it_template == it->second.end()) return NULL;

        return &it_template->second;
    }

private:
    static DataFactory* getInstance();

    template<class T>
    static core::BaseDataNode * create_data() {
        return new DataNode<T>();
    }

    void addEntry(const std::string & class_name,const std::string & name_space,const std::string & templateName,
                  ClassEntry::CreatFunc_BaseDataNode creatorFunc_data) {
        auto it = m_data_entries.find(templateName);
        if (it!=m_data_entries.cend()) {
            std::map<std::string, ClassEntry> & class_template_data = m_data_entries[class_name];

            auto it_template = class_template_data.find(templateName);
            if (it_template!=class_template_data.cend()) {
                std::cerr << "Error " << class_name << " has already registered template " << templateName << std::endl;
            }

            class_template_data[templateName] = ClassEntry(class_name,name_space,templateName,
                                                               creatorFunc_data);
        } else {
            m_data_entries[class_name][templateName] = ClassEntry(class_name,name_space,templateName,
                                                                      creatorFunc_data);
        }
    }

    template<class RealObject>
    static void add() {
        std::string name = core::helper::NameDecoder::decodeClassName(typeid(RealObject));
        std::string name_space = core::helper::NameDecoder::decodeNamespaceName(typeid(RealObject));
        std::string templateName = core::helper::NameDecoder::decodeTemplateName(typeid(RealObject));

        DataFactory::getInstance()->addEntry(name,name_space,templateName,
                                             &create_data<RealObject>);

        LinkFactory::add<RealObject>();
    }
*/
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

    void register_entry(ClassEntry::SPtr arg) override {
        m_entries.insert(arg);
    }

    const std::string getName() const override { return "Data"; }

    FactoryIterator::SPtr iterator() const override {
        return FactoryIterator::SPtr(new DefaultFactoryIterator(m_entries));
    }

private:
//    EntryMap m_data_entries;
    std::set<ClassEntry::SPtr> m_entries;
    DataFactory() {}

};

}
