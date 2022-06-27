#pragma once

#include <ros2/flow/gl/VisualModel.h>

namespace ros2::flow::gl {

class DisplayFlags {
public:

    DisplayFlags() {
        for (unsigned i=0;i<N_VISUAL_FLAG;i++) m_display[i] = false;
        m_display[VisualModels] = true;
    }

    friend std::istream& operator >> ( std::istream& in, DisplayFlags & ) { return in; }

    /// Write to an output stream
    friend std::ostream& operator << ( std::ostream& out, const DisplayFlags & ) { return out; }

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

}
