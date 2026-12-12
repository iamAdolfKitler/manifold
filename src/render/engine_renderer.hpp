#pragma once

#include "render/canvas_2d.hpp"
#include "sim/manifold_session.hpp"

namespace mf {

class EngineRenderer {
public:
    void draw(Canvas2D& c, float vx, float vy, float vw, float vh, const ManifoldSession& session);
};

} // namespace mf
