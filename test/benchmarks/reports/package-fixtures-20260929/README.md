# Architecture fixture resolution

ARCH-001, 29 September 2026. The full functional campaign exposed an obsolete
fixture expectation after include resolution became mandatory. Its missing
owned header is now rejected before module-owner lookup. Existing package-owner
coverage remains in `unknown_package`; no production check was weakened.

The Motion and Planning reverse-dependency fixtures now contain their declared
headers, so their failure proves the intended forbidden dependency instead of
an unresolved file. The multi-domain planner fixture is likewise real and owned.
All 40 isolated configurations pass their exact positive/negative expectations
with the production validator; see [results.json](results.json). This does not
close the full architecture audit.
