#include <assist/core/model/Context.h>
#include <assist/ast/AstParser.h>
#include <filesystem>
#include <assist/core/helper/FileRepository.h>
#include <assist/core/helper/PluginRepository.h>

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
    if (ext == ".flow") core::helper::PluginRepository::load_plugin("assist_xml");
    else if (ext == ".view") core::helper::PluginRepository::load_plugin("assist_xml");
    else if (ext == ".xml") core::helper::PluginRepository::load_plugin("assist_xml");
    else if (ext == ".ts") core::helper::PluginRepository::load_plugin("assist_ts");
    else if (ext == ".scn") core::helper::PluginRepository::load_plugin("assist_sofa_ast");

    auto it = s_parsersByExt.find(ext);
    if (it == s_parsersByExt.end()) return nullptr;
    return it->second();
}

AstParserSPtr AstParserRegistry::getParserByFilename(const std::string &l) {
    std::filesystem::path file(l);
    std::string ext = file.extension();
    return getParserByExt(ext);
}

std::vector<std::string> AstParserRegistry::getRegisteredParsers() {
    std::vector<std::string> res;
    for (auto p: s_parsersByName) {
        res.push_back(p.first);
    }
    return res;
}

void AstParserRegistry::internal_register(const char * name,const char * ext,std::function<AstParserSPtr()>f) {
    // Enregistrement par nom
    s_parsersByName[name] = f;

    // Découpage des extensions
    std::string extensions(ext);
    std::stringstream ss(extensions);
    std::string token;

    while (std::getline(ss, token, ';')) {
        if (!token.empty()) {
            s_parsersByExt[token] = f;
        }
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


private:

    static void restoreTree(const AstElementPtr& e) {
        if (!e) return;

        e->setStatus(AstElement::AST_RESTORED);

        if (auto node = std::dynamic_pointer_cast<AstNodeElement>(e)) {
            for (auto& [_, attr] : node->getAttributes())
                attr->setStatus(AstElement::AST_RESTORED);

            for (auto& s : node->getSections())
                restoreTree(s);
        } else if (auto section = std::dynamic_pointer_cast<AstSectionElement>(e)) {
            for (auto& c : section->getChilds())
                restoreTree(c);
        } else if (auto root = std::dynamic_pointer_cast<AstRootElement>(e)) {
            for (auto& s : root->getSections())
                restoreTree(s);
        }
    }

    static void merge_children(std::vector<AstElementPtr>& current,const std::vector<AstElementPtr>& loaded) {
        std::vector<AstElementPtr> result;

        std::vector<bool> used(current.size(), false);

        for(auto& loaded_element : loaded) {
            size_t found = current.size();

            for(size_t i=0;i<current.size();++i) {
                if(!used[i] && current[i]->equal(loaded_element.get())) {
                    found = i;
                    break;
                }
            }

            if(found != current.size()) {
                auto runtime = current[found];

                used[found] = true;
                runtime->setStatus(AstElement::AST_MERGED);

                result.push_back(runtime);

                merge_element(runtime,loaded_element);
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


    static void merge_element(const AstElementPtr& current,const AstElementPtr& loaded) {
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

            merge_children(current_sections,loaded_sections);

            std::vector<AstSectionElement::SPtr> sections;

            for(auto& s : current_sections) {
                auto section = std::dynamic_pointer_cast<AstSectionElement>(s);

                if(section)
                    sections.push_back(section);
            }

            c->setSections(sections);

            return;
        }

        if(auto c = std::dynamic_pointer_cast<AstSectionElement>(current)) {
            auto l = std::dynamic_pointer_cast<AstSectionElement>(loaded);
            if(!l) return;

            std::vector<AstElementPtr> childs;

            for(auto& e : c->getChilds())
                childs.push_back(e);

            merge_children(childs,l->getChilds());
            c->setChilds(childs);

            return;
        }
    }

    static void merge_attributes(AstNodeElement* current,AstNodeElement* loaded) {
        auto& current_attrs = current->getAttributes();

        for(auto& [name, loaded_attr] : loaded->getAttributes()) {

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

void AstParserRegistry::save(const std::string & fn) { s_save(fn); }

void AstParserRegistry::load(const std::string & fn) { s_load(fn); }

void AstParserRegistry::setSave(std::function<void(const std::string&)> fn) { s_save = fn; }

void AstParserRegistry::setLoad(std::function<void(const std::string&)> fn) { s_load = fn; }

}
