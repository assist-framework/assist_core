#pragma once

#include <string>
#include <vector>
#include <iostream>
#include <assist/core/model/Base.h>
#include <assist/core/helper/NameDecoder.h>
#include <assist/core/model/links/BaseLinks.h>
#include <assist/core/model/links/DataLinks.h>
#include <assist/core/model/links/DataOut.h>
#include <assist/core/factory/ClassEntry.h>

namespace assist::core {

class LinkFactory {
    friend class RegisterObject;
private:
    class LinkClassEntry {
    public:
        typedef std::function<core::BaseDataLinkIn*(const core::BaseLink::InitLink &)> CreatFunc_BaseDataLinkIn;
        typedef std::function<core::BaseDataLinkOut*(const core::BaseLink::InitLink &)> CreatFunc_BaseDataLinkOut;
        typedef std::function<core::BaseDataLinkInOut*(const core::BaseLink::InitLink &)> CreatFunc_BaseDataLinkInOut;
        typedef std::function<core::BaseDataLinkContainer*(const core::BaseLink::InitLink &)> CreatFunc_BaseDataDataOut;

        LinkClassEntry() {}

        LinkClassEntry(const LinkClassEntry & c)
        : _classname(c._classname)
        , _namespace(c._namespace)
        , _templateName(c._templateName)
        , _creatorFuncLinkIn(c._creatorFuncLinkIn)
        , _creatorFuncLinkOut(c._creatorFuncLinkOut)
        , _creatorFuncLinkInOut(c._creatorFuncLinkInOut)
        , _creatorFuncDataOut(c._creatorFuncDataOut) {}

        LinkClassEntry(const std::string & name, const std::string & name_space, const std::string & templateName,
                       CreatFunc_BaseDataLinkIn f_in,CreatFunc_BaseDataLinkOut f_out,CreatFunc_BaseDataLinkInOut f_inout,CreatFunc_BaseDataDataOut f_dataout)
        : _classname(name)
        , _namespace(name_space)
        , _templateName(templateName)
        , _creatorFuncLinkIn(f_in)
        , _creatorFuncLinkOut(f_out)
        , _creatorFuncLinkInOut(f_inout)
        , _creatorFuncDataOut(f_dataout) {}

        LinkClassEntry & operator=(const LinkClassEntry & e) {
            _classname = e._classname;
            _namespace = e._namespace;
            _templateName = e._templateName;
            _creatorFuncLinkIn = e._creatorFuncLinkIn;
            _creatorFuncLinkOut = e._creatorFuncLinkOut;
            _creatorFuncLinkInOut = e._creatorFuncLinkInOut;
            _creatorFuncDataOut = e._creatorFuncDataOut;
            return *this;
        }

        std::string _classname;
        std::string _namespace;
        std::string _templateName;
        CreatFunc_BaseDataLinkIn _creatorFuncLinkIn;
        CreatFunc_BaseDataLinkOut _creatorFuncLinkOut;
        CreatFunc_BaseDataLinkInOut _creatorFuncLinkInOut;
        CreatFunc_BaseDataDataOut _creatorFuncDataOut;
    };

public:
    typedef std::map<std::string, std::map<std::string, LinkClassEntry> > EntryMap;

    static const EntryMap & getEntries() {
        return getInstance()->m_link_entries;
    }

    static core::BaseDataLinkIn * create_link_in(core::BaseObjectDescription * args,core::BaseLinkContainer * owner) {
        LinkClassEntry * entry = getEnty(args);
        if (entry==NULL) {
            std::cerr << "Error class "  << args->className << " is not registered for template = " << args->templateName << std::endl;
            return NULL;
        }

        return entry->_creatorFuncLinkIn(core::BaseLink::InitLink(args->getAttribute("name"),
                                                                  args->getAttribute("help"),
                                                                  owner));
    }

    static core::BaseDataLinkInOut * create_link_inout(core::BaseObjectDescription * args,core::BaseLinkContainer * owner) {
        LinkClassEntry * entry = getEnty(args);
        if (entry==NULL) {
            std::cerr << "Error class "  << args->className << " is not registered for template = " << args->templateName << std::endl;
            return NULL;
        }

        return entry->_creatorFuncLinkInOut(core::BaseLink::InitLink(args->getAttribute("name"),
                                                                     args->getAttribute("help"),
                                                                     owner));
    }

    static core::BaseDataLinkOut * create_link_out(core::BaseObjectDescription * args,core::BaseLinkContainer * owner) {
        LinkClassEntry * entry = getEnty(args);
        if (entry==NULL) {
            std::cerr << "Error class "  << args->className << " is not registered for template = " << args->templateName << std::endl;
            return NULL;
        }

        return entry->_creatorFuncLinkOut(core::BaseLink::InitLink(args->getAttribute("name"),
                                                                   args->getAttribute("help"),
                                                                   owner));
    }


    static core::BaseDataLinkContainer * create_data_out(core::BaseObjectDescription * args,core::BaseLinkContainer * owner) {
        LinkClassEntry * entry = getEnty(args);
        if (entry==NULL) {
            std::cerr << "Error class "  << args->className << " is not registered for template = " << args->templateName << std::endl;
            return NULL;
        }

        return entry->_creatorFuncDataOut(core::BaseLink::InitLink(args->getAttribute("name"),
                                                                   args->getAttribute("help"),
                                                                   owner));
    }


    template<class RealObject>
    static void add() {
        std::string name = core::helper::NameDecoder::decodeClassName(typeid(RealObject));
        std::string name_space = core::helper::NameDecoder::decodeNamespaceName(typeid(RealObject));
        std::string templateName = core::helper::NameDecoder::decodeTemplateName(typeid(RealObject));

        LinkFactory::getInstance()->addEntry(name,name_space,templateName,
                                             &create_link_in<RealObject>,
                                             &create_link_out<RealObject>,
                                             &create_link_inout<RealObject>,
                                             &create_data_out<RealObject>);
    }

private:
    static LinkFactory * getInstance() {
        static LinkFactory s_link_instance;
        return &s_link_instance;
    }

    template<class T>
    static core::BaseDataLinkIn * create_link_in(const core::BaseLink::InitLink & init) {
        return new DataLinkIn<T>(init);
    }

    template<class T>
    static core::BaseDataLinkOut * create_link_out(const core::BaseLink::InitLink & init) {
        return new DataLinkOut<T>(init);
    }

    template<class T>
    static core::BaseDataLinkInOut * create_link_inout(const core::BaseLink::InitLink & init) {
        return new DataLinkInOut<T>(init);
    }

    template<class T>
    static core::BaseDataLinkContainer * create_data_out(const core::BaseLink::InitLink & init) {
        return new DataOut<T>(init);
    }

    void addEntry(const std::string & class_name,const std::string & name_space,const std::string & templateName,
                  LinkClassEntry::CreatFunc_BaseDataLinkIn creatorFunc_link_in,
                  LinkClassEntry::CreatFunc_BaseDataLinkOut creatorFunc_link_out,
                  LinkClassEntry::CreatFunc_BaseDataLinkInOut creatorFunc_link_inout,
                  LinkClassEntry::CreatFunc_BaseDataDataOut creatorFunc_dataout) {
        auto it = m_link_entries.find(templateName);
        if (it!=m_link_entries.cend()) {
            std::map<std::string, LinkClassEntry> & class_template_data = m_link_entries[class_name];

            auto it_template = class_template_data.find(templateName);
            if (it_template!=class_template_data.cend()) {
                std::cerr << "Error " << class_name << " has already registered template " << templateName << std::endl;
            }

            class_template_data[templateName] = LinkClassEntry(class_name,name_space,templateName,
                                                               creatorFunc_link_in,creatorFunc_link_out,creatorFunc_link_inout,creatorFunc_dataout);
        } else {
            m_link_entries[class_name][templateName] = LinkClassEntry(class_name,name_space,templateName,
                                                                      creatorFunc_link_in,creatorFunc_link_out,creatorFunc_link_inout,creatorFunc_dataout);
        }
    }

    static LinkClassEntry * getEnty(core::BaseObjectDescription * args) {
        auto it = getInstance()->m_link_entries.find(args->className);
        if (it == getInstance()->m_link_entries.cend()) return NULL;

        auto it_template = it->second.find(args->templateName);
        if (it_template == it->second.end()) return NULL;

        return &it_template->second;
    }

private:
    EntryMap m_link_entries;

    LinkFactory() {}

};

//class LinkRegisterFactory {
//public:

//    LinkRegisterFactory(const std::string& /*description*/) {}

//    template<class RealObject>
//    LinkRegisterFactory& add() {
//        LinkFactory::add<RealObject>();
//        return *this;
//    }

//    operator int() { return 0; }

//};

}
