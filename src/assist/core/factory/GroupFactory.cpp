#include <assist/core/factory/GroupFactory.h>

namespace assist::core {

GroupFactory * GroupFactory::getInstance() {
    static GroupFactory s_groupFactory;
    return &s_groupFactory;
}

}
