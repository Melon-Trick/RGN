#pragma once

#include <stdint.h>

/// @file
/// Persisted built-in identities are protocol values, independent of product branding.
/// They are shared by C, C++ and Java; renaming a product must not recompute them.
/// Application-owned names retain their separate byte-exact FNV-1a identifier contract.
/// Built-in Ground navigation-domain identity.
#define RGN_NAVIGATION_DOMAIN_GROUND UINT64_C(1078695491815567197)
/// Built-in Volume navigation-domain identity.
#define RGN_NAVIGATION_DOMAIN_VOLUME UINT64_C(7321773233912512452)
/// Built-in Surface navigation-domain identity.
#define RGN_NAVIGATION_DOMAIN_SURFACE UINT64_C(11626159027743021041)
/// Built-in jump traversal-action identity.
#define RGN_NAVIGATION_ACTION_JUMP UINT64_C(4334361179619447834)
/// Built-in guided traversal-action identity.
#define RGN_NAVIGATION_ACTION_GUIDED UINT64_C(16612555437960261986)
/// Built-in Ground-link traversal-action identity.
#define RGN_NAVIGATION_ACTION_GROUND_LINK UINT64_C(5563679953730385344)
