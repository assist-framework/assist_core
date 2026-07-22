#pragma once

#include <assist/ast/AstElement.h>
#include <assist/ast/AstFactory.h>
#include <memory>
#include <iostream>

namespace assist::ast {

class AstWriteOptions : public core::InternalData {
public:
    AstRootElement::SPtr m_loaded_model;
    AstInternalDataElement::SPtr m_loaded_view;
    bool m_write_incremental_model;

    AstWriteOptions()
    : m_loaded_model(NULL)
    , m_loaded_view(NULL)
    , m_write_incremental_model(true)
    {}
};

class AstParser {
public:

    virtual ~AstParser() {}

    virtual bool read(std::istream& in,ast::AstElement *root) = 0;

    virtual bool write(std::ostream& ss,const AstElement * elmt) = 0;

};

using AstParserSPtr=std::shared_ptr<AstParser>;

class AstParserRegistry {
public:

    static AstParserSPtr getParserByName(const std::string & l);

    static AstParserSPtr getParserByExt(const std::string & l);

    static AstParserSPtr getParserByFilename(const std::string & l);

    template<class T>
    static int registerParser(const char * name,const char * ext) {
        internal_register(name,ext,[](){ return AstParserSPtr(new T());});
        return 0;
    }

    static void save(const std::string & fn);

    static void load(const std::string & fn);

    static void setSave(std::function<void(const std::string&)> fn);

    static void setLoad(std::function<void(const std::string&)> fn);

    static AstRootElement::SPtr make_incremental(const AstRootElement::SPtr loaded,AstRootElement::SPtr new_root);

private:
    static void internal_register(const char * name,const char * ext,std::function<AstParserSPtr()>f);

};

}
