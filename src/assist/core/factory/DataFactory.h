#pragma once

#include <string>
#include <vector>
#include <iostream>
#include <assist/core/model/Base.h>
#include <assist/core/helper/NameDecoder.h>
#include <assist/core/model/DataNode.h>
#include <assist/core/factory/ClassEntry.h>
#include <assist/core/factory/LinkFactory.h>

namespace assist::core::factory {

class DataFactory {
    friend class RegisterObject;
public:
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

    static NamespaceMapEntries::SPtr getEntries() {
        NamespaceMapEntries::SPtr sptr(new NamespaceMapEntries());

        for (auto it=getInstance()->m_data_entries.cbegin();it!=getInstance()->m_data_entries.cend();it++) {
            for (auto it2=it->second.cbegin();it2!=it->second.cend();it2++) {
                const core::factory::DataFactory::ClassEntry & entry = it2->second;
                sptr->add(entry._namespace,entry._classname,entry._templateName);
            }
        }

        return sptr;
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

private:
    EntryMap m_data_entries;

    DataFactory() {}

};

}
