# Comparaison des observations de cohorte

20 octobre 2026 — PLAN-001 / ARCH-001. Extraction indépendante du lot natif en cours.

Le comparateur CLI exige toujours des scènes strictement identiques. Son contrat
de comparaison des observations est maintenant dans `campaign/progress.py`, sans
lecture/écriture de fichiers. Le CLI réexporte les fonctions historiques ; ses
options et son garde d'identité sont conservés. Aucun rapport source n'est modifié.

Un appelant comparant deux politiques doit prouver séparément les différences
d'entrée autorisées et les enregistrer. Le nouveau contrat ne démontre aucune
équivalence de configuration. Il impose néanmoins une cohorte complète identique,
des appartenances booléennes et un horizon fini strictement égal. Chaque arrivée
et état terminal antérieurs doivent être conservés individuellement ; un gain
sur un autre acteur ne compense jamais une perte. Les verdicts natifs restent
distincts de cette observation, comme l'audit physique de sûreté.

Validation retenue : `tools/test/development.py`, scope privé `comparison-only`
du fichier joint, arbre `build/Windows/editor`. Un CTest `editor-crowd-audit`
passe, exécutant 27 tests Python en 16,498 s. Les deux nouveaux contrats couvrent
le refus du CLI en cas de politique différente, l'absence de mutation, les
horloges, cohortes et booléens invalides et la perte individuelle masquée par un
gain ailleurs. Les autres gardes historiques restent exécutés. La recette
complète, commandes et statut terminal figurent dans `regression.json` et
`tests.xml` ; les trois sources sont empreintées dans `sources.json`.

Complexité documentée sur le contrat : temps attendu O(A+B+n+m) et stockage
auxiliaire O(e+f+n+m), pour A/B acteurs configurés, e/f activés et n/m lignes
émises ; aucun gain CPU n'est revendiqué. Le durcissement des appartenances est
nécessaire aux comparaisons de politiques, les scènes identiques passant déjà
par les mêmes gardes. Pas de nouveau réglage, seuil ou dépendance.

Limites : ce lot ne valide ni visibilité différée native, ni replay d'une foule,
ni sécurité, ni exécution collective. Les neuf grands refus Ground restent
ouverts ; aucune case `remaining` n'est clôturée. Le prochain travail consiste
à qualifier les exécutables finaux puis à rejouer les scènes historiques sous
relations d'entrée explicites et audit physique séparé.
