#pragma once

#include <iostream>
#include <assist/ast/AstElement.h>
#include <assist/core/model/BaseData.h>
#include <assist/core/model/nodes/BaseNode.h>
#include <cxxabi.h>
#include <assist/core/factory/TreeFactory.h>

namespace assist::ast {

struct AstSaveTag {

    static bool defaultHandler(void * /*data*/, const std::type_info & runtime_type, AstElement*) {
        // not found in top-level children
        std::cerr << "[AstSaveTag] : Cannot find handler for type "
                  << core::helper::NameDecoder::decodeFullName(runtime_type)
                  << std::endl;

        return false;
    }

    // Factory pour le SAVE de n’importe quel type T
    using Factory = assist::core::TreeFactory<
        struct AstSaveTag,    // Tag unique
        bool,             // RETURN
        AstElement*          // ARGS...
    >;

};

struct AstLoadTag{

    static bool defaultHandler(void * /*data*/, const std::type_info & runtime_type, AstElement*) {
        // not found in top-level children
        std::cerr << "[AstLoadTag] : Cannot find handler for type "
                  << core::helper::NameDecoder::decodeFullName(runtime_type)
                  << std::endl;

        return false;
    }

    // Factory pour le LOAD de n’importe quel type T
    using Factory = assist::core::TreeFactory<
        struct AstLoadTag,    // Tag unique
        bool,             // RETURN
        AstElement*          // ARGS...
    >;
};


struct AstGetConnectablePathTag {
    static std::string defaultHandler(void * /*data*/, const std::type_info & runtime_type) {
        // not found in top-level children
        std::cerr << "[AstPathTag] : Cannot find handler for type "
                  << core::helper::NameDecoder::decodeFullName(runtime_type)
                  << std::endl;

        return "";
    }

    // Factory pour le LOAD de n’importe quel type T
    using Factory = assist::core::TreeFactory<struct AstGetConnectablePathTag,    // Tag unique
        std::string             // RETURN
    >;
};


struct AstGetConnectableTag{
    static core::BaseConnectable* defaultHandler(void * /*data*/, const std::type_info & runtime_type,const std::string & name) {
        std::cerr << "[GetConnectableFactory] : Cannot find BaseConnectable for type "
                  << core::helper::NameDecoder::decodeFullName(runtime_type) << " with name " << name
                  << std::endl;
        return NULL;
    }

    using Factory = assist::core::TreeFactory<AstGetConnectableTag,
                                                core::BaseConnectable*, //return
                                                const std::string & //path params
                                               >;
};

struct AstConnectFactoryTag{
    static bool defaultHandler(void * /*data*/, const std::type_info & runtime_type,core::BaseConnectable * c,std::stringstream  & error) {
        error << "[AstConnectFactoryTag] : Cannot find BaseConnectable for type "
                  << core::helper::NameDecoder::decodeFullName(runtime_type) << " with name " << c->getName()
                  << std::endl;
        return false;
    }

    using Factory = assist::core::TreeFactory<AstConnectFactoryTag,
                                                bool, //return
                                                core::BaseConnectable * , //params connect to
                                                std::stringstream  &  //error param
                                               >;
};

using AstSaveFactory = AstSaveTag::Factory;
using AstLoadFactory = AstLoadTag::Factory;

using AstConnectFactory = AstConnectFactoryTag::Factory;
using AstGetConnectablePathFactory = AstGetConnectablePathTag::Factory;
using AstGetConnectableFactory = AstGetConnectableTag::Factory;

}

