#include <assist/core/model/Context.h>
#include <assist/ast/AstParser.h>
#include <assist/ast/AstPluginMetadata.h>
#include <filesystem>
#include <assist/core/helper/FileRepository.h>

namespace assist::ast {

static std::function<void(const std::string &)> s_load = [](const std::string &) { std::cerr << "[AST Parser] No application load callback has been configured." << std::endl; };
static std::function<void(const std::string &)> s_save = [](const std::string &) { std::cerr << "[AST Parser] No application save callback has been configured." << std::endl; };

using ParserFactory = std::function<AstParserSPtr()>;
static std::unordered_map<std::string, ParserFactory> s_parsersByName;
static std::unordered_map<std::string, ParserFactory> s_parsersByExt;

AstParserSPtr AstParserRegistry::getParserByName(const std::string & name) {
    auto it = s_parsersByName.find(name);
    if (it == s_parsersByName.end()) return nullptr;
    return it->second();
}

AstParserSPtr AstParserRegistry::getParserByExt(const std::string & ext) {
    // Parser plugins are discovered from [ast-loader] metadata and loaded only
    // when their advertised extension is requested. No extension/plugin pair is
    // hard-coded in assist_ast anymore.
    AstPluginMetadata::loadForExtension(ext);

    auto it = s_parsersByExt.find(ext);
    if (it == s_parsersByExt.end()) return nullptr;
    return it->second();
}

AstParserSPtr AstParserRegistry::getParserByFilename(const std::string &l) {
    std::filesystem::path file(l);
    std::string ext = file.extension().string();
    return getParserByExt(ext);
}

std::vector<std::string> AstParserRegistry::getRegisteredParsers() {
    std::vector<std::string> res;
    for (auto p: s_parsersByName) {
        res.push_back(p.first);
    }
    return res;
}

void AstParserRegistry::internal_register(const char* name,const char* ext,std::function<AstParserSPtr()> f) {
    s_parsersByName[name] = f;

    std::string extensions(ext);
    std::stringstream ss(extensions);
    std::string token;

    while (std::getline(ss, token, ';')) {
        if (!token.empty())
            s_parsersByExt[token] = f;
    }
}


class AstIncremental {
public:

    static AstRootElement::SPtr merge(const AstRootElement::SPtr& loaded,const AstRootElement::SPtr& saved) {
        if(!loaded || !saved) return nullptr;

        auto result = std::dynamic_pointer_cast<AstRootElement>(saved->clone());

        std::vector<AstElementPtr> current;
        for(auto& s : result->getSections())
            current.push_back(s);


        std::vector<AstElementPtr> source;
        for(auto& s : loaded->getSections())
            source.push_back(s);

        merge_children(current, source);

        std::vector<AstSectionElement::SPtr> sections;

        for(auto& e : current) {
            auto section = std::dynamic_pointer_cast<AstSectionElement>(e);
            if(section) sections.push_back(section);
        }

        result->setSections(sections);

        return result;
    }

    static AstInternalDataContainer::SPtr merge(const AstInternalDataContainer::SPtr& loaded,
                                                 const AstInternalDataContainer::SPtr& saved) {
        if(!loaded || !saved) return nullptr;
        auto result = std::dynamic_pointer_cast<AstInternalDataContainer>(saved->clone());
        if(!result) return nullptr;
        std::vector<AstElementPtr> current;
        for(auto& child : result->getChilds()) current.push_back(child);
        std::vector<AstElementPtr> source;
        for(auto& child : loaded->getChilds()) source.push_back(child);
        merge_children(current, source);
        std::vector<AstInternalDataElement::SPtr> children;
        for(auto& element : current)
            if(auto child = std::dynamic_pointer_cast<AstInternalDataElement>(element))
                children.push_back(child);
        result->setChilds(children);
        return result;
    }


private:

    static void restoreTree(const AstElementPtr& e) {
        if (!e) return;

        e->setStatus(AstElement::AST_RESTORED);

        if (auto node = std::dynamic_pointer_cast<AstNodeElement>(e)) {
            for (auto& [_, attr] : node->getAttributes())
                attr->setStatus(AstElement::AST_RESTORED);

            for (auto& s : node->getSections())
                restoreTree(s);
        } else if (auto data = std::dynamic_pointer_cast<AstInternalDataElement>(e)) {
            for (auto& [_, attr] : data->getAttributes())
                attr->setStatus(AstElement::AST_RESTORED);
            for (auto& child : data->getChilds())
                restoreTree(child);
        } else if (auto section = std::dynamic_pointer_cast<AstSectionElement>(e)) {
            for (auto& c : section->getChilds())
                restoreTree(c);
        } else if (auto root = std::dynamic_pointer_cast<AstRootElement>(e)) {
            for (auto& s : root->getSections())
                restoreTree(s);
        }
    }

    // SOFA rebuilds its C++ objects on load. Their bind addresses cannot be
    // used as stable XML identities. Only inside one matched @xml subtree do
    // we fall back to the source class and sibling-local name. Unnamed nodes
    // are eligible only if their class is unique at that sibling level.
    static bool sameXmlNode(const AstElementPtr& currentNode,
                            const AstElementPtr& loadedNode,
                            const std::vector<AstElementPtr>& siblings,
                            const std::vector<AstElementPtr>& loadedSiblings) {
        auto* a = dynamic_cast<AstNodeElement*>(currentNode.get());
        auto* b = dynamic_cast<AstNodeElement*>(loadedNode.get());
        if (!a || !b || a->getClassName() != b->getClassName()) return false;
        const auto name = [](const AstNodeElement* node) {
            auto attr = node->getAttribute("name");
            return attr && attr->hasValue() ? attr->getValue() : std::string{};
        };
        const std::string firstName = name(a), secondName = name(b);
        if (!firstName.empty() || !secondName.empty())
            return !firstName.empty() && firstName == secondName;
        const auto countClass = [&](const std::vector<AstElementPtr>& nodes) {
            std::size_t count = 0;
            for (const auto& element : nodes)
                if (auto* node = dynamic_cast<AstNodeElement*>(element.get()))
                    if (node->getClassName() == a->getClassName()) ++count;
            return count;
        };
        return countClass(siblings) == 1 && countClass(loadedSiblings) == 1;
    }

    static void merge_children(std::vector<AstElementPtr>& current,
                               const std::vector<AstElementPtr>& loaded,
                               bool insideXml = false) {
        std::vector<AstElementPtr> result;

        std::vector<bool> used(current.size(), false);

        for(auto& loaded_element : loaded) {
            size_t found = current.size();

            for(size_t i=0;i<current.size();++i) {
                if (used[i]) continue;
                bool same = current[i]->equal(loaded_element.get());
                if (!same && insideXml)
                    same = sameXmlNode(current[i], loaded_element, current, loaded);
                // In a matched SofaRoot AST node, the embedded @xml section
                // identifies the same document even if plugin load order or
                // wrapper reconstruction changed its non-owning bind address.
                // The comparison is *within that one parent only*: never match
                // unrelated sections from another SofaRoot.
                if (!same) {
                    const auto currentXml =
                        std::dynamic_pointer_cast<AstSectionElement>(current[i]);
                    const auto loadedXml =
                        std::dynamic_pointer_cast<AstSectionElement>(loaded_element);
                    same = currentXml && loadedXml &&
                           currentXml->getParser() == "xml" &&
                           loadedXml->getParser() == "xml" &&
                           currentXml->getSectionName() == loadedXml->getSectionName();
                }
                if (same) {
                    found = i;
                    break;
                }
            }

            if(found != current.size()) {
                auto runtime = current[found];

                used[found] = true;
                runtime->setStatus(AstElement::AST_MERGED);

                result.push_back(runtime);

                merge_element(runtime,loaded_element,insideXml);
            } else {
                auto clone = loaded_element->clone();
                restoreTree(clone);
                result.push_back(clone);
            }
        }

        // éléments présents uniquement dans saved
        for(size_t i=0;i<current.size();++i) {
            if(!used[i])
                result.push_back(current[i]);
        }

        current.swap(result);
    }


    static void merge_element(const AstElementPtr& current,const AstElementPtr& loaded,
                              bool insideXml) {
        if(!current || !loaded)
            return;


        if(auto c = std::dynamic_pointer_cast<AstNodeElement>(current)) {
            auto l = std::dynamic_pointer_cast<AstNodeElement>(loaded);
            if(!l) return;

            merge_attributes(c.get(),l.get());

            std::vector<AstElementPtr> current_sections;

            for(auto& s : c->getSections())
                current_sections.push_back(s);

            std::vector<AstElementPtr> loaded_sections;

            for(auto& s : l->getSections())
                loaded_sections.push_back(s);

            merge_children(current_sections,loaded_sections,insideXml);

            std::vector<AstSectionElement::SPtr> sections;

            for(auto& s : current_sections) {
                auto section = std::dynamic_pointer_cast<AstSectionElement>(s);

                if(section)
                    sections.push_back(section);
            }

            c->setSections(sections);

            return;
        }

        if(auto c = std::dynamic_pointer_cast<AstInternalDataElement>(current)) {
            auto l = std::dynamic_pointer_cast<AstInternalDataElement>(loaded);
            if(!l) return;
            merge_attributes(c.get(), l.get());
            std::vector<AstElementPtr> children;
            for(auto& child : c->getChilds()) children.push_back(child);
            std::vector<AstElementPtr> loaded_children;
            for(auto& child : l->getChilds()) loaded_children.push_back(child);
            merge_children(children, loaded_children,insideXml);
            std::vector<AstInternalDataElement::SPtr> typed_children;
            for(auto& child : children)
                if(auto data = std::dynamic_pointer_cast<AstInternalDataElement>(child))
                    typed_children.push_back(data);
            c->setChilds(typed_children);
            return;
        }

        if(auto c = std::dynamic_pointer_cast<AstSectionElement>(current)) {
            auto l = std::dynamic_pointer_cast<AstSectionElement>(loaded);
            if(!l) return;

            // Retain the original section text for an exact no-change write.
            // The XML writer compares it with the merged AST before using it.
            if (l->hasSourceText()) c->setSourceText(l->getSourceText());

            std::vector<AstElementPtr> childs;

            for(auto& e : c->getChilds())
                childs.push_back(e);

            // Enter the stable class/name matching policy only inside SOFA
            // XML; ordinary ASSIST AST nodes continue to use bind identity.
            merge_children(childs,l->getChilds(),
                           insideXml || (c->getParser() == "xml" &&
                                         l->getParser() == "xml"));
            c->setChilds(childs);

            return;
        }
    }

    static void merge_attributes(AstParamContainer* current,AstParamContainer* loaded) {
        auto& current_attrs = current->getAttributes();

        for(auto& [name, loaded_attr] : loaded->getAttributes()) {
            if(current->isExcluded(name)) continue;

            auto it = current_attrs.find(name);

            if(it == current_attrs.end()) {
                // attribut nouveau venant du loaded
                auto clone = std::dynamic_pointer_cast<AstAttribute>(loaded_attr->clone());
                clone->setStatus(AstElement::AST_RESTORED);
                current->addAttribute(clone);
                continue;
            }

            auto& current_attr = it->second;
            if(current_attr->equal(loaded_attr.get())) {
                if (current_attr->same_value(loaded_attr.get())) current_attr->setStatus(AstElement::AST_MERGED);
                else current_attr->setStatus(AstElement::AST_MODIFIED);

                // Keep connections that existed in the source but were removed at
                // runtime. Writers render these separately as inactive source.
                for (const auto& path : loaded_attr->getConnectionPaths()) {
                    const auto& active = current_attr->getConnectionPaths();
                    if (std::find(active.begin(), active.end(), path) == active.end())
                        current_attr->addRestoredConnectionPath(path);
                }
            } else {
                current_attr->setStatus(AstElement::AST_MODIFIED);
            }
        }
    }
};

AstRootElement::SPtr AstParserRegistry::increment(const AstRootElement::SPtr loaded,const AstRootElement::SPtr saved) {
    return AstIncremental::merge(loaded,saved);
}

AstInternalDataContainer::SPtr AstParserRegistry::increment(
    const AstInternalDataContainer::SPtr loaded,
    const AstInternalDataContainer::SPtr saved) {
    return AstIncremental::merge(loaded,saved);
}

void AstParserRegistry::save(const std::string & fn) { s_save(fn); }

void AstParserRegistry::load(const std::string & fn) { s_load(fn); }

void AstParserRegistry::setSave(std::function<void(const std::string&)> fn) { s_save = fn; }

void AstParserRegistry::setLoad(std::function<void(const std::string&)> fn) { s_load = fn; }

}
