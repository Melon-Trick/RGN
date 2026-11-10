// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn.navigation.execution;

import rgn.navigation.profile.NavigationProfile;

/** Whole native execution section; selecting recovery creates no authority. */
public interface ProfileExecution {
    ProfileExecution recovery(NavigationRecovery value);
    NavigationProfile.Builder end();
}
