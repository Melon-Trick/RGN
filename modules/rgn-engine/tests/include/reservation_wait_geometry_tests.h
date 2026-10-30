#pragma once

/// Runs delayed-path geometry checks synchronously on the calling thread.
/// Uses private plans/controllers per case; throws when a contract check fails.
/// Shared by the definition and the reservation execution test entry point.
void reservationWaitGeometryTests();
