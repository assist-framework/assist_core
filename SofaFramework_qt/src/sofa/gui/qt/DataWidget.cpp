#include <sofa/gui/qt/DataWidget.h>
#include <sofa/gui/qt/SimpleDataWidget.h>

namespace sofa {

namespace gui {

namespace qt {

DataWidget * DataWidget::create(const CreatorArgument & arg) {
    return new SimpleDataWidget(arg.parent,arg.name.c_str(),arg.data);
}

}

}

}
