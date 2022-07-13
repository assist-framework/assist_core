//#include <ros2/flow/qt/components/QGLRendering.h>
//#include <ros2/flow/gl/VisualFactory.h>
//#include <ros2/flow/BaseObject.h>

//namespace ros2::gui {

////void VisualView::objectCreated(FlowObject * obj) {
////    m_tree->addItemObj(obj);

////    ros2::flow::BaseObject::SPtr obj_sptr = obj->getObject()->getContext()->getSPtr(obj->getObject());
////    if (obj_sptr == NULL) {
////        std::cerr << "Cannot get Sptr for visual" << std::endl;
////        return;
////    }

////    ros2::flow::gl::BaseVisualModel::SPtr visual_sptr = ros2::flow::gl::VisualFactory::create(obj_sptr);

////    if (visual_sptr==NULL) return;

////    m_visuals[obj] = visual_sptr;
////    m_opengl->addVisual(visual_sptr.get());
////}

////void VisualView::objectDeleted(FlowObject * obj) {
////    m_tree->removeItemObj(obj);

////    auto it = m_visuals.find(obj);
////    if (it == m_visuals.cend()) return;
////    m_opengl->removeVisual(it->second.get());
////}

////void VisualView::registerData(FlowObject * ,FlowData * ) {

////}

////void VisualView::unRegisterData(FlowObject * ,FlowData * ) {

////}

//}
