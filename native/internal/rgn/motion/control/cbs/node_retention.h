#pragma once
#include <rgn/motion/control/node_retention/canonical_key.h>
#include <rgn/motion/control/node_retention/whole_node.h>
namespace rgn::coordination_detail {
// Private storage composition; no algorithm/public mode or host ABI identity.
using CbsDefaultNodeRetention = CbsCanonicalKeyRetention;
} // namespace rgn::coordination_detail
