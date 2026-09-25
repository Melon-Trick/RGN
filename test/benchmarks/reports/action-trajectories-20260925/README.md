# PLAN-001 — courbes pures partagées

Base `7c5ad31d`, Windows ARM64 Release, LLVM MinGW 20260826, ABI 1.95.
[Contrat et exemples](../../../../docs/action_trajectories.md).

L’évaluation des courbes de Studio passe dans deux stratégies natives séparées,
balistique et guidée, derrière une abstraction immuable. C++/C/Java exposent la
même préparation et le même échantillonnage ; la configuration est chaînée et
indépendante d’Engine. Studio conserve ses contrôles de capacité/collision.

| Validation | Résultat |
| --- | --- |
| Fonctionnels complets, hors benchmarks | 202/202, 315,10 s |
| Profil minimal | 144/144, 123,15 s |
| Derniers contrôles ABI/trajectoire | 3/3 complets, 2/2 minimaux, puis refus non supporté 1/1 et décodeur commun 4/4 |
| Java | Suite FFM/layouts, build, documentation et publication |
| clang-tidy | 9 unités, aucun diagnostic final |
| Parité | 480 fonctions et 46 familles de configuration |
| Benchmarks ciblés | 3/3 : kinematic-pathfinding, link-publication, trajectory |

Les mesures utilisent le framework existant contre `209a4af3`, huit paires
alternées et contrôles de référence, sans autre compilation/test lourd concurrent.
Seuils et métriques inchangés. Le champ `diagnostic_passed` est vrai ; `passed`
reste faux car le script n’appelle pas l’orchestrateur complet. Les 21 comparaisons
du lot Engine précédent restent conservées séparément. Le présent changement
ne modifie aucun algorithme de recherche ; ces trois mesures couvrent liens et
trajectoires, les suites complètes couvrent les autres consommateurs.

Quatre replays headless d’échelle/parkour, dans les deux sens, réussissent avant
et après. Durées, actions réalisées et phases lentes sont strictement identiques.
L’écart maximal des échantillons est de 1,43 micromètre, dû à la réévaluation
algébrique en flottants. Le binaire avant est celui conservé avant l’adaptation
formation du lot précédent, pas une compilation exacte de `7c5ad31d`. Son hash
est conservé. Le code headless 3 indique une navigation réussie sans certification
physique générale. Le catalogue provient des rapports natifs et a été inspecté.

Les tests contrôlent apex analytique, gravité sur un autre axe, vitesse de
réception non annulée, temps invalides, budget des guides, points répétés,
directions et vitesse imposée, copie des guides C et lectures concurrentes.
Une action non contrainte renvoie explicitement `NOT_SUPPORTED` ; le SDK
n’invente pas de courbe pour une téléportation. La suite historique inclut les
corpus Recast, terrains édités et variantes de sens. Les dernières corrections
après suite complète portent sur inclusions, opérations spéciales et diagnostics
ABI ; les contrats concernés sont rejoués.

`evidence.tar.xz` conserve journaux, scripts, résultats négatifs intermédiaires,
JUnit, scènes et replays, analyses et mesures brutes. Trois clones d’imports
Java restent signalés par jscpd (0,03 %, seuil zéro refusé). L’audit AST (168 fichiers partiellement parsés)
ne permet pas de conclure à zéro duplication ou zéro code mort ; aucune inspection
GUI CLion globale n’est annoncée.

```powershell
ctest --test-dir build/Windows/native-dev -R 'action-trajectory|editor-(fluidity|port|reports|dynamics)' --output-on-failure
ctest --test-dir build/Windows/native-dev -j 4 -LE benchmark --output-on-failure
python tools/test/check_java_api_parity.py
```

La composition des actions dans les réservations, les stratégies personnalisées
C/Java, les consommateurs incrémentaux/flow fields, formations mobiles, CBS
physique et GPU restent ouverts. Aucun ticket clos, aucune nouvelle preuve Linux/macOS.
