#include <assist/ast/AstElement.h>
#include <assist/core/model/BaseData.h>
#include <assist/core/model/nodes/BaseNode.h>
#include <assist/core/model/nodes/DataNode.h>
#include <assist/core/model/Context.h>
#include <assist/ast/AstFactory.h>

namespace assist::ast {

bool AstRootElement::load_connections() {
    std::vector<AstConnectionPtr> connections;
    collect_connections(connections);

    // Load connections until a complete pass makes no further progress.
    bool new_connection=true;
    while(new_connection) {
        new_connection=false;
        for(auto connection:connections) {
            if(connection->isLoaded())
                continue;
            new_connection |= connection->load_connection();
        }
    }

    bool allLoaded = true;
    for (auto connection : connections) {
        if (!connection->isLoaded()) {
            allLoaded = false;
            std::cerr << "[AST Connection] Failed to restore connection: " << connection->error().str() << std::endl;
        }
    }

    return allLoaded;
}

}
