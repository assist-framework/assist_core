#include <sofa/gui/qt/DefaultWidget.h>
#include <sofa/gui/qt/GenericWidget.h>
#include <sofa/gui/qt/SimpleDataWidget.h>
#include <sofa/helper/Factory.h>

namespace sofa {

namespace gui {

namespace qt {

//sofa::helper::Creator<sofa::gui::qt::DataWidgetFactory, GenericDataWidget< Data<std::string>, QtDataEdit> >	DWClass_string("string",true);
sofa::helper::Creator<sofa::gui::qt::DataWidgetFactory, GenericDataWidget< Data<bool>, QtDataBoxEdit > >	DWClass_bool("bool",true);

sofa::helper::Creator<sofa::gui::qt::DataWidgetFactory, GenericDataWidget< Data<type::vector<type::Vec<3,double> > > , QDataVecVector<3, double> > >  DWClass_vector3d("Vector3d",true);
sofa::helper::Creator<sofa::gui::qt::DataWidgetFactory, GenericDataWidget< Data<type::vector<type::Vec<3,unsigned> > > , QDataVecVector<3, unsigned> > >  DWClass_vector3u("Vector3u",true);
sofa::helper::Creator<sofa::gui::qt::DataWidgetFactory, GenericDataWidget< Data<type::vector<type::Vec<4,unsigned> > > , QDataVecVector<4, unsigned> > >  DWClass_vector4u("Vector4u",true);

sofa::helper::Creator<sofa::gui::qt::DataWidgetFactory, GenericDataWidget< sofa::core::objectmodel::DataFileName, QDataFilename> >	DWClass_datafilename("DataFilename",true);


sofa::helper::Creator<sofa::gui::qt::DataWidgetFactory, GenericDataWidget< Data<type::Rigid3dTypes > , QDataRigid > >  DWClass_rigid("WidgetRigid",true);



sofa::helper::Creator<sofa::gui::qt::DataWidgetFactory, GenericDataWidget< Data<type::Vec<2,double> > , QDataVec<2,double> > >  DWClass_vec2d("WidgetVec2d",true);
sofa::helper::Creator<sofa::gui::qt::DataWidgetFactory, GenericDataWidget< Data<type::Vec<3,double> > , QDataVec<3,double> > >  DWClass_vec3d("WidgetVec3d",true);
sofa::helper::Creator<sofa::gui::qt::DataWidgetFactory, GenericDataWidget< Data<type::Vec<4,double> > , QDataVec<4,double> > >  DWClass_vec4d("WidgetVec4d",true);
sofa::helper::Creator<sofa::gui::qt::DataWidgetFactory, GenericDataWidget< Data<type::Vec<6,double> > , QDataVec<6,double> > >  DWClass_vec6d("WidgetVec6d",true);
sofa::helper::Creator<sofa::gui::qt::DataWidgetFactory, GenericDataWidget< Data<type::Vec<7,double> > , QDataVec<7,double> > >  DWClass_vec7d("WidgetVec7d",true);


sofa::helper::Creator<sofa::gui::qt::DataWidgetFactory, GenericDataWidget< Data<type::Vec<2,int> > , QDataVec<2,int> > >  DWClass_vec2i("WidgetVec2i",true);
sofa::helper::Creator<sofa::gui::qt::DataWidgetFactory, GenericDataWidget< Data<type::Vec<3,int> > , QDataVec<3,int> > >  DWClass_vec3i("WidgetVec3i",true);
sofa::helper::Creator<sofa::gui::qt::DataWidgetFactory, GenericDataWidget< Data<type::Vec<4,int> > , QDataVec<4,int> > >  DWClass_vec4i("WidgetVec4i",true);
sofa::helper::Creator<sofa::gui::qt::DataWidgetFactory, GenericDataWidget< Data<type::Vec<6,int> > , QDataVec<6,int> > >  DWClass_vec6i("WidgetVec6i",true);
sofa::helper::Creator<sofa::gui::qt::DataWidgetFactory, GenericDataWidget< Data<type::Vec<7,int> > , QDataVec<7,int> > >  DWClass_vec7i("WidgetVec7i",true);


sofa::helper::Creator<sofa::gui::qt::DataWidgetFactory, GenericDataWidget< Data<type::Vec<2,bool> > , QDataVec<2,bool> > >  DWClass_vec2b("WidgetVec2b",true);
sofa::helper::Creator<sofa::gui::qt::DataWidgetFactory, GenericDataWidget< Data<type::Vec<3,bool> > , QDataVec<3,bool> > >  DWClass_vec3b("WidgetVec3b",true);
sofa::helper::Creator<sofa::gui::qt::DataWidgetFactory, GenericDataWidget< Data<type::Vec<4,bool> > , QDataVec<4,bool> > >  DWClass_vec4b("WidgetVec4b",true);
sofa::helper::Creator<sofa::gui::qt::DataWidgetFactory, GenericDataWidget< Data<type::Vec<6,bool> > , QDataVec<6,bool> > >  DWClass_vec6b("WidgetVec6b",true);
sofa::helper::Creator<sofa::gui::qt::DataWidgetFactory, GenericDataWidget< Data<type::Vec<7,bool> > , QDataVec<7,bool> > >  DWClass_vec7b("WidgetVec7b",true);


sofa::helper::Creator<sofa::gui::qt::DataWidgetFactory, GenericDataWidget< Data<type::Vec<2,unsigned> > , QDataVec<2,unsigned> > >  DWClass_vec2u("WidgetVec2u",true);
sofa::helper::Creator<sofa::gui::qt::DataWidgetFactory, GenericDataWidget< Data<type::Vec<3,unsigned> > , QDataVec<3,unsigned> > >  DWClass_vec3u("WidgetVec3u",true);
sofa::helper::Creator<sofa::gui::qt::DataWidgetFactory, GenericDataWidget< Data<type::Vec<4,unsigned> > , QDataVec<4,unsigned> > >  DWClass_vec4u("WidgetVec4u",true);
sofa::helper::Creator<sofa::gui::qt::DataWidgetFactory, GenericDataWidget< Data<type::Vec<6,unsigned> > , QDataVec<6,unsigned> > >  DWClass_vec6u("WidgetVec6u",true);
sofa::helper::Creator<sofa::gui::qt::DataWidgetFactory, GenericDataWidget< Data<type::Vec<7,unsigned> > , QDataVec<7,unsigned> > >  DWClass_vec7u("WidgetVec7u",true);

}

}

}
