#include <sofa/core/objectmodel/Base.h>
#include <sofa/core/objectmodel/BaseObject.h>

static bool s_redirectLogging = true;

namespace sofa {

namespace core {

namespace objectmodel {

void Base::redirectLogging(bool b) {
    s_redirectLogging = b;
}

bool Base::loggingRedirected() {
    return s_redirectLogging;
}


}

}

}
