#pragma once

#include <assist/ast/AstElement.h>
#include <assist/ast/AstFactory.h>
#include <memory>
#include <iostream>

namespace assist::ast {

class AstParser {
public:

    virtual ~AstParser() {}

    virtual bool read(std::istream& in,ast::AstElement *root) = 0;

    virtual bool write(std::ostream& ss,const AstElement * elmt,unsigned indent = 0) = 0;

    virtual const char * getName() const = 0;

};

using AstParserSPtr=std::shared_ptr<AstParser>;

class AstParserRegistry {
public:

    static AstParserSPtr getParserByName(const std::string & l);

    static AstParserSPtr getParserByExt(const std::string & l);

    static AstParserSPtr getParserByFilename(const std::string & l);

    static std::vector<std::string> getRegisteredParsers();

    template<class T>
    static int registerParser() {
        internal_register(T::parser_name(),T::parser_ext(),[](){ return AstParserSPtr(new T());});
        return 0;
    }

    static void save(const std::string & fn);

    static void load(const std::string & fn);

    static void setSave(std::function<void(const std::string&)> fn);

    static void setLoad(std::function<void(const std::string&)> fn);

    static AstRootElement::SPtr increment(const AstRootElement::SPtr loaded, AstRootElement::SPtr new_root);

    // Incremental merge for viewer/internal-data ASTs.
    static AstInternalDataContainer::SPtr increment(const AstInternalDataContainer::SPtr loaded,
                                                     AstInternalDataContainer::SPtr new_root);

private:
    static void internal_register(const char * name,const char * ext,std::function<AstParserSPtr()>f);

};

}
