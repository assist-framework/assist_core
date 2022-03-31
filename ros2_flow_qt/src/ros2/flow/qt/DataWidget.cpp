#include <ros2/flow/qt/DataWidget.h>
#include <ros2/flow/qt/SimpleDataWidget.h>

namespace ros2::flow::qt {

DataWidget * DataWidget::create(const CreatorArgument & arg) {
    return new SimpleDataWidget(arg.parent,arg.name.c_str(),arg.data);
}

}
