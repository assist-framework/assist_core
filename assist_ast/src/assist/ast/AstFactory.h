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
        std::cerr << "[AST Save] No save handler is registered for type "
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
        std::cerr << "[AST Load] No load handler is registered for type "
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
    static AstConnectionPath defaultHandler(void * /*data*/, const std::type_info & runtime_type) {
        // not found in top-level children
        std::cerr << "[AST Path] No path handler is registered for type "
                  << core::helper::NameDecoder::decodeFullName(runtime_type)
                  << std::endl;

        return {};
    }

    // Factory pour le LOAD de n’importe quel type T
    using Factory = assist::core::TreeFactory<AstGetConnectablePathTag,    // Tag unique
                                              AstConnectionPath             // RETURN
    >;
};


struct AstGetConnectableTag{
    static core::BaseConnectable* defaultHandler(void * /*data*/, const std::type_info & runtime_type,const AstConnectionPath & path) {
        std::cerr << "[AST Path] Cannot find a connectable endpoint on type "
                  << core::helper::NameDecoder::decodeFullName(runtime_type) << " at '" << path.path_node << "|" << path.node_attribute << "'."
                  << std::endl;
        return NULL;
    }

    using Factory = assist::core::TreeFactory<AstGetConnectableTag,
                                              core::BaseConnectable*, //return
                                              const AstConnectionPath & //path params
    >;
};

struct AstConnectFactoryTag{
    static bool defaultHandler(void * /*data*/, const std::type_info & runtime_type,core::BaseConnectable * c,std::stringstream  & error) {
        error << "[AST Connection] No connection handler is registered for type "
                  << core::helper::NameDecoder::decodeFullName(runtime_type) << " and endpoint '" << c->getName() << "'."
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
