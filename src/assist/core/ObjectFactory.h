#pragma once

#include <string>
#include <vector>
#include <iostream>
#include <assist/core/model/Base.h>
#include <assist/core/helper/NameDecoder.h>

namespace assist::core {

class BaseObjectDescription {
public:
     std::string className;
     std::string templateName;
     std::map<std::string, std::string> attributes;

     void setAttribute(const std::string name, const std::string val) {
        attributes[name] = val;
     }

	 std::string getAttribute(const std::string name) const {
		 std::map<std::string, std::string>::const_iterator it;
	 	if((it = attributes.find(name)) != attributes.cend())
        	return it->second;
		 else
		 	return std::string("");
     }

};

class ClassEntry{
public:
    typedef std::function<BaseNode*()> CreatFunc;

    ClassEntry() {}

    ClassEntry(const ClassEntry & c)
    : _classname(c._classname)
    , _namespace(c._namespace)
    , _templateName(c._templateName)
    , _creatorFunc(c._creatorFunc) {}

    ClassEntry(const std::string & name, const std::string & name_space, const std::string & templateName, CreatFunc f)
    : _classname(name)
    , _namespace(name_space)
    , _templateName(templateName)
    , _creatorFunc(f) {}

    ClassEntry & operator=(const ClassEntry & e) {
        _classname = e._classname;
        _namespace = e._namespace;
        _templateName = e._templateName;
        _creatorFunc = e._creatorFunc;
        return *this;
    }

    std::string _classname;
    std::string _namespace;
    std::string _templateName;
    CreatFunc _creatorFunc;
};

class ObjectFactory {
    friend class Context;
    friend class RegisterObject;

public:
    typedef std::map<std::string,std::map<std::string, ClassEntry> > EntryMap;

    static ObjectFactory* getInstance();

    const EntryMap & getEntries() { return m_entries; }

private:
    void addEntry(const std::string & class_name,const std::string & name_space,const std::string & templateName,ClassEntry::CreatFunc creatorFunc) {
        auto it = m_entries.find(class_name);
        if (it!=m_entries.cend()) {
            std::map<std::string,ClassEntry > & creationMap = it->second;
            auto it_template = creationMap.find(templateName);
            if (it_template!=creationMap.cend()) {
                std::cerr << "Error " << class_name << " is already registered for template" << templateName << std::endl;
            }

            creationMap[templateName] = ClassEntry(class_name,name_space,templateName,creatorFunc);
        } else {
            m_entries[class_name][templateName] = ClassEntry(class_name,name_space,templateName,creatorFunc);
        }
    }

    BaseNode * createObject(BaseObjectDescription* arg) {
        auto it = m_entries.find(arg->className);
        if (it == m_entries.cend()) {
            std::cerr << "Error class "  << arg->className << " is not registered" << std::endl;
            return NULL;
        }

        std::map<std::string,ClassEntry> & entry = it->second;

        if (arg->templateName.empty()) {
            return createObject(entry.cbegin()->second,arg);
        }

        auto it_template = entry.find(arg->templateName);

        if (it_template == entry.cend()) {
            std::cerr << "Error : " << arg->className << " has no template " << arg->templateName << " registered " << std::endl;
            return NULL;
        }

        return createObject(it_template->second,arg);
    }

    BaseNode * createObject(const ClassEntry & entry) {
        BaseNode *  res = entry._creatorFunc();
        if (res == NULL) return NULL;

        res->m_className = entry._classname;
        res->m_templateName = entry._templateName;
        res->setName(entry._classname + std::to_string((long)res));

        return res;
    }

    BaseNode * createObject(const ClassEntry & entry, BaseObjectDescription * desc) {
        BaseNode *  res = createObject(entry);

        for (auto it=desc->attributes.cbegin();it!=desc->attributes.cend();it++) {
            res->setAttribute(it->first.c_str(),it->second.c_str());
        }

        return res;
    }

private:
    EntryMap m_entries;

    ObjectFactory() {}

};

class RegisterObject {
public:

    RegisterObject(const std::string& /*description*/) {}

    template<class T>
    static BaseNode * create() {
        return new T();
    }

    template<class RealObject>
    RegisterObject& add() {
        std::string name = helper::NameDecoder::decodeClassName(typeid(RealObject));
        std::string name_space = helper::NameDecoder::decodeNamespaceName(typeid(RealObject));
        std::string templateName = helper::NameDecoder::decodeTemplateName(typeid(RealObject));

        ObjectFactory::getInstance()->addEntry(name,name_space,templateName,
                                               &create<RealObject>);

        return *this;
    }

    operator int() { return 0; }

};

}
