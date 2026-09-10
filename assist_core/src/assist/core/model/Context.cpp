#include <assist/core/model/Context.h>
#include <assist/core/type/Vec.h>
#include <assist/core/type/vector.h>

namespace assist::core {

assist::core::RootContext * s_root = NULL;

assist::core::RootContext * RootContext::getRootContext() {
    if (s_root == NULL) s_root = new RootContext();
    return s_root;
}

}
