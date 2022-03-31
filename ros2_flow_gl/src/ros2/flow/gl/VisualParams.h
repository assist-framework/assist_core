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

class VisualParams {
public:
    enum  DisplayMode {
        VISUAL,
        BEHAVIOR,
        FORCEFIELD,
        MAPPING,
        COLLISION,
        INTERACTION,
        WIREFRAME,
        NORMALS,
        Nflag
    };

    enum Pass
    {
        Std,		///< Standard pass
        Transparent,	///< Transparent pass
        Shadow 		///< Shadow pass
    };

    class DisplayFlag {
    public:
        DisplayFlag() {
            flag = 0;
        }

        DisplayFlag(int f) {
            flag = f;
        }

        bool isActive(DisplayMode m) const {
            return flag & (1<<m);
        }

        void switchMode(DisplayMode mode) {
            if (isActive(mode)) flag &= ~(1<<mode);
            else flag |= (1<<mode);
        }

        void setMode(DisplayMode mode,bool b) {
            if (b) {
                if (! isActive(mode)) switchMode(mode);
            } else {
                if (isActive(mode)) switchMode(mode);
            }
        }

        bool getShowVisualModels() const {
            return isActive(VISUAL);
        }

        bool getShowBehaviorModels() const {
            return isActive(BEHAVIOR);
        }

        bool getShowForceFields() const {
            return isActive(FORCEFIELD);
        }

        bool getShowCollisionModels() const {
            return isActive(COLLISION);
        }

        bool getShowMappings() const {
            return isActive(MAPPING);
        }

        bool getShowInteractionForceFields() const {
            return isActive(INTERACTION);
        }

        bool getShowNormals() const {
            return isActive(NORMALS);
        }

        bool getShowBoundingCollisionModels() {
            return isActive(COLLISION);
        }

        bool getShowWireFrame() {
            return isActive(WIREFRAME);
        }

        int flag;
    };

    VisualParams() : VisualParams(1<<VISUAL) {}

    VisualParams(DisplayFlag flag) : m_displayFlag(flag), m_pass(Pass::Std) {}

    DisplayFlag & displayFlags() const {
        return m_displayFlag;
    }

    const DrawTool * drawTool() const {
        return DrawTool::drawTool();
    }

//    static const VisualParams * defaultInstance() {
//        static VisualParams m_visual(VisualParams::DisplayFlag::VISUAL);
//        return &m_visual;
//    }

    inline friend std::ostream& operator << (std::ostream& out, const VisualParams& a) {
        out<<a.m_displayFlag.flag;
        return out;
    }

    inline friend std::istream& operator >> (std::istream& in, VisualParams& a) {
        in>>a.m_displayFlag.flag;
        return in;
    }

    Pass & pass() {
        return m_pass;
    }

private :
    mutable DisplayFlag m_displayFlag;
    Pass m_pass;
};

}
