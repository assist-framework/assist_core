#pragma once

#include <ros2/flow/type/Vec.h>
#include <string>
#include <iostream>
#include <vector>

namespace ros2::flow::gl {

class DrawTool {
public :

    void setMaterial(const Vec4f &colour) const;

    void resetMaterial(const Vec4f &colour) const;

    void resetMaterial() const;

    void drawTriangleFan(const std::vector<Vector3> &points, const std::vector<Vector3>  &normal, const Vec4f & colour) const;

    void drawTriangleStrip(const std::vector<Vector3> &points, const std::vector<Vector3>  &normal, const Vec4f & colour) const;

    void drawCone(const Vector3& p1, const Vector3 &p2, double radius1, double radius2, const Vec4f& colour, int subd=16) const;

    void drawCylinder(const Vector3& p1, const Vector3 &p2, double radius, const Vec4f & colour,  int subd=16) const;

    void drawArrow(const Vector3 & P, const Vector3 & N, double radius, const Vec4f &colour, int subd=16) const;

    void drawLine(const Vector3 &p1, const Vector3 &p2, const Vec4f& colour) const;

    void drawSphere( const Vector3 &p, float radius) const;

    void draw3DText(const Vector3 &p, float scale, const Vec4f &color, const char* text) const;

    static DrawTool *& drawTool() {
        static DrawTool * s_drawTool;
        return s_drawTool;
    }
};

class DisplayFlags {
public:

    DisplayFlags() {
        for (unsigned i=0;i<N_VISUAL_FLAG;i++) m_display[i] = false;
        m_display[VisualModels] = true;
    }

    typedef enum {
        All,
        Visual,
        VisualModels,
        Behavior,
        BehaviorModels,
        ForceFields,
        InteractionForceFields,
        Collision,
        CollisionModels,
        BoundingCollisionModels,
        Mapping,
        Mappings,
        MechanicalMappings,
        Options,
        AdvancedRendering,
        WireFrame,
        Normals,
        N_VISUAL_FLAG,
    } VISUAL_FLAG;


    bool isVisualActive(unsigned flag) const {
        return m_display[flag];
    }

    void setVisualFlag(unsigned flag,bool val) {
        m_display[flag] = val;
    }

private:
    mutable bool m_display[N_VISUAL_FLAG];

};

class VisualParams {
public:

    VisualParams() {}

    const DrawTool * drawTool() const {
        return DrawTool::drawTool();
    }

    const DisplayFlags & displayFlags() const {
        return m_flags;
    }

    DisplayFlags & displayFlags() {
        return m_flags;
    }

    friend std::istream& operator >> ( std::istream& in, VisualParams & ) { return in; }

    /// Write to an output stream
    friend std::ostream& operator << ( std::ostream& out, const VisualParams & ) { return out; }

private:
    DisplayFlags m_flags;

};

}
