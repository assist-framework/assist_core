#include <assist/core/ObjectFactory.h>
#include <assist/core/model/DataNode.h>
#include <assist/core/type/Vec.h>
#include <assist/core/type/FileName.h>
#include <assist/core/type/RigidTypes.h>
#include <assist/core/type/vector.h>
#include <assist/core/type/DataListOption.h>
#include <assist/core/type/TextFile.h>

namespace assist::core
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


int DataVec2Class = RegisterObject("Vec2")
		.add < DataNode < Vec2u > > ()
		.add < DataNode < Vec2i > > ()
		.add < DataNode < Vec2f > > ()
		.add < DataNode < Vec2d > > ();

int DataVec3Class = RegisterObject("Vec3")
                           .add < DataNode < Vec3u > > ()
                           .add < DataNode < Vec3i > > ()
                           .add < DataNode < Vec3f > > ()
                           .add < DataNode < Vec3d > > ();


int DataVec4Class = RegisterObject("Vec4")
		.add < DataNode < Vec4u > > ()
		.add < DataNode < Vec4i > > ()
		.add < DataNode < Vec4f > > ()
		.add < DataNode < Vec4d > > ();

int DataVec6Class = RegisterObject("Vec6")
        .add < DataNode < Vec6f > > ()
        .add < DataNode < Vec6d > > ();


int DataVectorClass = RegisterObject("Vector")
                           .add < DataNode < std::vector<unsigned > > > ()
                           .add < DataNode < std::vector<int > > > ()
                           .add < DataNode < std::vector<float > > > ()
                           .add < DataNode < std::vector<double > > > ()
						   .add < DataNode < std::vector<Vec3u > > > ()
                           .add < DataNode < std::vector<Vec3i > > > ()
                           .add < DataNode < std::vector<Vec3f > > > ()
                           .add < DataNode < std::vector<Vec3d > > > ()
                           .add < DataNode < std::vector<Vec6d > > > ()
                           .add < DataNode < std::vector<Vec6f > > > ()
						   .add < DataNode < std::vector<Vec4u > > > ()
                           .add < DataNode < std::vector<Vec4i > > > ()
                           .add < DataNode < std::vector<Vec2u > > > ()
                           .add < DataNode < std::vector<Vec2i > > > ()
                           .add < DataNode < std::vector< Rigid3dTypes::Coord>> > ()
                           .add < DataNode < std::vector< Rigid3fTypes::Coord>> > ()
                           .add < DataNode < std::vector<std::vector<double> > > > ()
                           ;

int DataFilename = RegisterObject("Filename")
.add< DataNode <Filename> >()
.add< DataNode <TextFile> >();
}
