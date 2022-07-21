#include <ros2/flow/qt/data/RangeDataWidget.h>
#include <ros2/flow/qt/SimpleDataWidget.h>
#include <ros2/flow/qt/GenericWidget.h>
#include <ros2/flow/qt/DataWidgetFactory.h>

namespace ros2::flow::qt {

int regWidgetsRange = flow::qt::DataWidgetFactory::RegisterClass()
.add<Data<Range1> , QTrackBarWidget<1,double> >()
.add<Data<Range2> , QTrackBarWidget<2,double> >()
.add<Data<Range3> , QTrackBarWidget<3,double> >()
.add<Data<intRange1> , QTrackBarWidget<1,int> >()
.add<Data<intRange2> , QTrackBarWidget<2,int> >()
;

}
