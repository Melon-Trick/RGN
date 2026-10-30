#include <rgn/ffi/abi/driven_dispatch.h>
#include <rgn/native_api.h>

namespace rgn::ffi_detail {
void bindDrivenMotion(RgnNativeApi& api) noexcept {
    api.driven_step = &rgn_driven_step;
    api.driven_schedule = &rgn_driven_schedule;
    api.driven_reserved_step = &rgn_driven_reserved_step;
    api.driven_recover = &rgn_driven_recover;
    api.engine_model_recover_reservations = &rgn_navigation_engine_model_recover_reservations;
    api.engine_model_replan_reservations = &rgn_navigation_engine_model_replan_reservations;
    api.engine_model_navigate_reservations = &rgn_navigation_engine_model_navigate_reservations;
    api.engine_model_navigate_formation = &rgn_navigation_engine_model_navigate_formation;
    api.engine_model_reconsider_reservations = &rgn_navigation_engine_model_reconsider_reservations;
    api.engine_driven_step = &rgn_navigation_engine_driven_step;
    api.engine_driven_schedule = &rgn_navigation_engine_driven_schedule;
    api.driven_step_with_receipt = &rgn_driven_step_with_receipt;
    api.driven_reserved_step_with_receipt = &rgn_driven_reserved_step_with_receipt;
    api.engine_driven_step_with_receipt = &rgn_navigation_engine_driven_step_with_receipt;
}
} // namespace rgn::ffi_detail
