#include <ros2/flow/qt/DataWidgetFactory.h>
#include <ros2/flow/qt/data/DefaultWidget.h>
#include <ros2/flow/qt/data/ListObjectWidget.h>
#include <ros2/flow/qt/data/ListOptionWidget.h>

namespace ros2::flow::qt {

//Register common types
int regClassWidgets = DataWidgetFactory::RegisterClass()
.add<Data<bool>,QtDataBoxEdit>()
.add<Data<flow::vector<Vec<3,double> > >, QDataVecVector<3, double> > ()
.add<Data<flow::vector<Vec<3,unsigned> > >, QDataVecVector<3, unsigned> > ()
.add<Data<flow::vector<Vec<4,unsigned> > >, QDataVecVector<4, unsigned> > ()
.add<Data<Filename>, QDataFilename > ()
.add<Data<Vec<2,double> > , QDataVec<2,double> > ()
.add<Data<Vec<3,double> > , QDataVec<3,double> > ()
.add<Data<Vec<4,double> > , QDataVec<4,double> > ()
.add<Data<Vec<5,double> > , QDataVec<5,double> > ()
.add<Data<Vec<6,double> > , QDataVec<6,double> > ()
.add<Data<Vec<7,double> > , QDataVec<7,double> > ()

.add<Data<Vec<2,int> > , QDataVec<2,int> > ()
.add<Data<Vec<3,int> > , QDataVec<3,int> > ()
.add<Data<Vec<4,int> > , QDataVec<4,int> > ()
.add<Data<Vec<5,int> > , QDataVec<5,int> > ()
.add<Data<Vec<6,int> > , QDataVec<6,int> > ()
.add<Data<Vec<7,int> > , QDataVec<7,int> > ()

.add<Data<Vec<2,bool> > , QDataVec<2,bool> > ()
.add<Data<Vec<3,bool> > , QDataVec<3,bool> > ()
.add<Data<Vec<4,bool> > , QDataVec<4,bool> > ()
.add<Data<Vec<5,bool> > , QDataVec<5,bool> > ()
.add<Data<Vec<6,bool> > , QDataVec<6,bool> > ()
.add<Data<Vec<7,bool> > , QDataVec<7,bool> > ()

.add<Data<Vec<2,unsigned> > , QDataVec<2,unsigned> > ()
.add<Data<Vec<3,unsigned> > , QDataVec<3,unsigned> > ()
.add<Data<Vec<4,unsigned> > , QDataVec<4,unsigned> > ()
.add<Data<Vec<5,unsigned> > , QDataVec<5,unsigned> > ()
.add<Data<Vec<6,unsigned> > , QDataVec<6,unsigned> > ()
.add<Data<Vec<7,unsigned> > , QDataVec<7,unsigned> > ()

.add<Data<gl::VisualParams> , VisualParamsWidget >()


.add<Data<std::set<BaseObject*> > , ListObjectWidget >()


.add<Data<flow::ListOption<std::vector<std::string> > > , ListOptionWidget<std::vector<std::string> > >()

;

}
