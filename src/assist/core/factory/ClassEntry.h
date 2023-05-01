#pragma once

#include <string>
#include <vector>
#include <iostream>
#include <set>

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

struct NamespaceMapEntries {
public:
    typedef std::shared_ptr<NamespaceMapEntries> SPtr;

    void add(const std::string & name_space,const std::string & class_name, const std::string & template_name) {
        if (name_space.empty()) {
            m_class_template.push_back(std::pair<std::string,std::string>(class_name,template_name));
        } else {
            std::stringstream in(name_space);
            std::string level_namespace;

            std::shared_ptr<NamespaceMapEntries> sptr;
            auto it = m_childs.find(name_space);
            if (it==m_childs.cend()) {
                sptr = SPtr(new NamespaceMapEntries());
                m_childs[name_space] = sptr;
            } else {
                sptr=it->second;
            }

            if (! std::getline(in, level_namespace, ':')) {
                sptr->add("",class_name,template_name);
            } else {
                if (name_space.size()<=level_namespace.size()+2) {
                    sptr->add("",class_name,template_name);
                } else {
                    std::string next_level = name_space.substr(level_namespace.size()+2);
                    sptr->add(next_level,class_name,template_name);
                }
            }
        }
    }

    std::vector<std::pair<std::string,std::string> > m_class_template;
    std::map<std::string, SPtr > m_childs;
};

}
