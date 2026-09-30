# Construction de navigation Studio

`INavigationBuilder` reçoit une vue synchrone de la géométrie, des capacités et
des réglages. Le résultat possède providers, variantes, inspections, diagnostic
et métriques. Il ne possède ni Document, ni Runner, ni simulation/Jolt.

`nativeNavigationBuilder()` sélectionne une stratégie native immuable. Ground,
variantes par capacités et Volume sont des étapes privées distinctes ; elles
réutilisent les constructeurs natifs. Les variantes identiques partagent un
provider au sein du build. Un échec conserve les artefacts de diagnostic et ne
constitue jamais une simulation admise. Les exceptions remontent au job.

Le Runner publie le résultat, construit la collision et prépare les agents.
Le snapshot de debug Ground final reste pris après cette préparation, comme
avant cette extraction. Les temps collision/planification sont donc remplis
par le Runner, les autres par le constructeur. Aucun nouveau mode SDK/ABI.

Cible `bts_editor_navigation_build`, garde transitif `editor-boundaries`, contrat
`editor-navigation-build`. Étendre par une implémentation du port ; ne pas y
introduire de règles de publication UI ou de déplacement.
