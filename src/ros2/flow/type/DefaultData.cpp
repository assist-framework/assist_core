#include <ros2/flow/ObjectFactory.h>
#include <ros2/flow/model/DataNode.h>
#include <ros2/flow/type/Vec.h>
#include <ros2/flow/type/FileName.h>
#include <ros2/flow/type/RigidTypes.h>
#include <ros2/flow/type/vector.h>
#include <ros2/flow/type/DataListOption.h>

namespace ros2::flow
{

int DataBoolClass = RegisterObject("bool")
                           .add < DataNode < bool > > ();

int DataIntClass = RegisterObject("int")
                           .add < DataNode < int > > ();

int DataUnsignedClass = RegisterObject("unsigned")
                           .add < DataNode < unsigned > > ();

int DataDoubleClass = RegisterObject("double")
                           .add < DataNode < double > > ();

int DataFloatClass = RegisterObject("float")
                           .add < DataNode < float > > ();

int DataStringClass = RegisterObject("string")
                           .add < DataNode < std::string > > ();

int DataRigidClass = RegisterObject("Rigid")
                           .add < DataNode < Rigid3dTypes::Coord > > ();



int DataVec3Class = RegisterObject("Vec3")
                           .add < DataNode < Vec3u > > ()
                           .add < DataNode < Vec3i > > ()
                           .add < DataNode < Vec3f > > ()
                           .add < DataNode < Vec3d > > ();

int DataVectorClass = RegisterObject("Vector")
                           .add < DataNode < std::vector<unsigned > > > ()
                           .add < DataNode < std::vector<int > > > ()
                           .add < DataNode < std::vector<float > > > ()
                           .add < DataNode < std::vector<double > > > ();

}