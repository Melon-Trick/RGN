// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
%module(jniclassname="BudgetJni") BudgetBindings
%pragma(java) jniclassclassmodifiers="final class"
%include <stdint.i>
%{
#include <rgn/support/work_budget.h>
#include "jni/support/call.h"
#include <bit>
%}
%include "policies/java_owner.i"
RGN_UNIQUE_OWNER(rgn::WorkBudget)
// Declarations are read from the real product header, never mirrored here.
%include <rgn/support/work_budget.h>
