#include <ros2/flow/qt/DataWidgetFactory.h>

namespace ros2::flow::qt {

static DataWidgetFactory * s_factory = NULL;

DataWidgetFactory * DataWidgetFactory::getFactory() {
    if (s_factory == NULL) s_factory = new DataWidgetFactory();
    return s_factory;
}

}
