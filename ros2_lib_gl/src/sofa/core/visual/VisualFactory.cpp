#include <sofa/core/visual/VisualFactory.h>

namespace sofa::core::visual {

static VisualFactory * s_factory = NULL;

VisualFactory * VisualFactory::getFactory() {
    if (s_factory == NULL) s_factory = new VisualFactory();
    return s_factory;
}

}
