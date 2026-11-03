#pragma once
#include <rgn/motion/control/navigation_reservation_cbs_settings.h>
namespace rgn_editor {
// GUI adapter: borrows editable public settings for this call only; returns
// whether they changed. Algorithm identities come from the native catalogue.
bool drawReservationCbsSearchControls(rgn::NavigationReservationCbsSettings& settings);
bool drawReservationCbsBudgetControls(rgn::NavigationReservationCbsSettings& settings);
} // namespace rgn_editor
