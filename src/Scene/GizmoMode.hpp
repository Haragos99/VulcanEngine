#pragma once
// -----------------------------------------------------------------------------
// GizmoMode: how an axis drag on the gizmo is interpreted. Lives on its own so
// the UI does not have to include the whole scene-object hierarchy for it.
// -----------------------------------------------------------------------------

enum class GizmoMode {
    Move,
    Scale
};
