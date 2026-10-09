#pragma once
#include <rgn/motion/control/cbs/search/retention/canonical_key.h>
#include <rgn/motion/control/cbs/search/retention/whole_node.h>
namespace rgn::coordination_detail {
// Private storage composition; no algorithm/public mode or host ABI identity.
using CbsDefaultNodeRetention = CbsCanonicalKeyRetention;
} // namespace rgn::coordination_detail
