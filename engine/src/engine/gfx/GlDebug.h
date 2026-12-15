#pragma once

namespace engine::gfx {

/// Routes OpenGL debug messages to the log. No-op unless the context is a debug context.
void enableDebugOutput();

} // namespace engine::gfx
