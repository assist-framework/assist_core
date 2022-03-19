#pragma once

#include <sofa/type/Vec.h>
#include <string>
#include <iostream>
#include <vector>

namespace sofa {

namespace core {

namespace visual {

class DrawTool {
public :

    virtual void setMaterial(const type::Vec4f &/*colour*/) const {}

    virtual void resetMaterial(const type::Vec4f &/*colour*/) const {}

    virtual void resetMaterial() const {}

    virtual void drawTriangleFan(const std::vector<type::Vector3> &/*points*/, const std::vector<type::Vector3>  &/*normal*/, const type::Vec4f & /*colour*/) const {}

    virtual void drawTriangleStrip(const std::vector<type::Vector3> &/*points*/, const std::vector<type::Vector3>  &/*normal*/, const type::Vec4f & /*colour*/) const {}

    virtual void drawCone(const type::Vector3& /*p1*/, const type::Vector3 &/*p2*/, double /*radius1*/, double /*radius2*/, const type::Vec4f& /*colour*/, int /*subd*/=16) const {}

    virtual void drawCylinder(const type::Vector3& /*p1*/, const type::Vector3 &/*p2*/, double /*radius*/, const type::Vec4f & /*colour*/,  int /*subd*/=16) const {}

    virtual void drawArrow(const type::Vector3 & /*P*/, const type::Vector3 & /*N*/, double /*radius*/, const type::Vec4f &/*colour*/, int /*subd*/=16) const {}

    virtual void drawLine(const type::Vector3 &/*p1*/, const type::Vector3 &/*p2*/, const type::Vec4f& /*colour*/) const {}

    virtual void drawSphere( const type::Vector3 &/*p*/, float /*radius*/) const {}

    virtual void draw3DText(const type::Vector3 &/*p*/, float /*scale*/, const type::Vec4f &/*color*/, const char* /*text*/) const {}

    static DrawTool *& drawTool() {
        static DrawTool * s_drawTool;
        return s_drawTool;
    }
};


class EmptyDrawTool : public DrawTool {
public :

    virtual void setMaterial(const type::Vec4f &) const {}

    virtual void resetMaterial(const type::Vec4f &) const {}

    virtual void resetMaterial() const {}

    virtual void drawTriangleFan(const std::vector<type::Vector3> &, const std::vector<type::Vector3>  &, const type::Vec4f & ) const {}

    virtual void drawTriangleStrip(const std::vector<type::Vector3> &, const std::vector<type::Vector3>  &, const type::Vec4f & ) const {}

    virtual void drawCone(const type::Vector3& , const type::Vector3 &, double , double , const type::Vec4f& , int ) const {}

    virtual void drawCylinder(const type::Vector3& , const type::Vector3 &, double , const type::Vec4f & ,  int ) const {}

    virtual void drawArrow(const type::Vector3 & , const type::Vector3 & , double , const type::Vec4f &, int ) const {}

    virtual void drawLine(const type::Vector3 &, const type::Vector3 &, const type::Vec4f& ) const {}

    virtual void drawSphere( const type::Vector3 &, float ) const {}

    virtual void draw3DText(const type::Vector3 &, float , const type::Vec4f &, const char* ) const {}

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

}

}
