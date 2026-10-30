# Identité des revues lors d'un déplacement — ARCH-001

Le contrôle de duplication accepte le propriétaire physique `modules/rgn-java`
en gardant son espace d'identité de revue sérialisé. Il lit toujours le fichier
actuel : aucun fallback vers l'ancien dossier. Le hash du fragment complet et
le multiensemble des occurrences restent authentifiés ; modifications, ajouts,
retraits, inventaires périmés et raisons absentes restent refusés.

Le contrôle du manifeste délègue toujours au même inventaire Tree-sitter ; seules
les opérations d'identité/revue peuvent être importées sans cette dépendance
optionnelle. Aucun ID ni décision de `duplication-review.json` n'est modifié par
ce commit. Il prépare le déplacement Java, livré dans un commit distinct.

Cinq catégories : déplacement sans changement d'ID ; diagnostics/chemins actuels
sous Windows et Unix ; modification et multiplicité refusées ; absence de fallback
et manifeste périmé refusés ; anciens contrats d'inventaire/raison/suppression.
**Huit tests Python par OS** via le seul `--python-test test_duplication_contract.py`
sous `--scope tools` passent. Ils incluent les cinq cas existants du garde.
L'ancien garde est rejoué sur le seul cas de déplacement : refus
`unknown source root: modules/rgn-java/...` conservé. Le shim du témoin retire
uniquement l'import d'inventaire optionnel, sans changer la logique de revue.
Le premier échec Temp du harness est conservé séparément et ne qualifie rien.

Les reçus et sorties réels sont dans `windows/` et `linux/`. Le scratch Linux
`/tmp/rgn-review-source-nony0yb3` est copié avec comparaison SHA256 puis retiré.
Les sources qualifiées et empreintes des preuves figurent dans `qualification.json`.
Le contrôle ne lance ni parser global, ni build natif/Java/Studio, ni nouveau scan
de duplication. Les revues héritées peuvent rester périmées pour d'autres raisons ;
aucune approbation ou qualification globale n'est déduite. Compteur128/222 inchangé.
