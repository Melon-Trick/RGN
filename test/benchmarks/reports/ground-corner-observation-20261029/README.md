# Progression représentable et réponse de l’hôte

KIN-001 / ARCH-001, 29 octobre 2026. Base
`022fc3ff676c1131e8b097813f040be37378e448`.

Trois défauts indépendamment reproduits expliquent une partie de la stagnation :

- Le helper ne corrigeait l’arrondi que si toute la position restait identique.
  Une composante Z virtuelle mobile masquait donc un X/Y perdu, alors que la
  gravité et le contact de l’hôte pouvaient empêcher ce Z de bouger réellement.
- Près de zéro, le produit vitesse × pas pouvait devenir zéro subnormal.
  La seule demi-ULP de position et huit incréments du facteur ne suffisaient pas
  à franchir le palier de représentation de la vitesse.
- Le servo Lab calculait sa force avant l’amortissement Jolt. Une commande juste
  représentable pouvait redevenir trop petite après cet amortissement, même
  sans gravité ni contact. L’ordre force/gravité puis amortissement est celui de
  [MotionProperties.inl](../../../integrations/jolt/Jolt/Physics/Body/MotionProperties.inl).

Le calcul pur détecte maintenant les composantes demandées perdues, inclut le
quantum minimal du produit et conserve une multiplication commune positive de
la vitesse, son plafond original et les huit tentatives locales. Aucune coordonnée
n’est projetée ou forcée. Les appelants gardent leurs contrôles de dynamique et
de balayage. Coût documenté au code : O(DR)=O(1), D=3, R=8, stockage O(D), aucune
allocation ni rétention ; les coûts des certificats restent ceux de l’appelant.

L’hôte observe l’amortissement du corps sous son verrou, inverse seulement cette
réponse passive pour former sa cible, puis applique le même plafond de force.
Un intervalle non inversible ou une force non représentable refuse avant force
ou mouvement de l’obstacle. Les observations restent celles de Jolt ; gravité,
contacts, clamps du solveur et arrondis ne sont pas annulés artificiellement.
La limite d’accélération borne la force propre par unité de masse, pas toute
l’accélération nette du contact. Le coût scalaire reste O(1), hors verrou/jobs/
callbacks/allocations du moteur ; aucun gain CPU n’est revendiqué.

Ces corrections composent les propriétaires existants : Intent explicite Engine,
Candidate et Certificate natifs, Admission inchangée, unique autorité physique
`PhysicsWorld::step`. Aucun nouvel Engine, mode, ABI, chemin concurrent,
tolérance, budget ou défaut numérique. Les anciens calculs remplacés disparaissent.

| Vérification ciblée | Résultat retenu |
| --- | --- |
| Noyau numérique, par OS | 360 variantes mixtes axes/signes/échelles/cadences ; contrôles de plafond, pas déjà représentable et perte totale ; 36 subnormales ; les 150 milieux et endpoints falsifiés restent passants |
| Servo physique, par OS | 54 livraisons libres à trois cadences/échelles/axes et deux signes ; 108 refus de préflight sans nouvel état publié, puis pas valide |
| Sol plat, par OS | 24 arrivées, 16 198 observations, 768 maintiens et 12 retours explicites avec le même corps |
| Consommateurs directs | Sept seuls CTests par OS, nommés ci-dessous ; trois autres scènes Lab Windows comparées avant/après |
| Analyse et ressources | Trois unités × revue stricte/cognitive, toutes propres ; Memcheck du noyau : zéro erreur et zéro octet restant |

Les sept CTests sont `kinematic-position`, `lab-ground-physics`, `path-following`,
`movement-controller`, `controller-frontier`, `lab-procedural-hills` et
`editor-route-trace`. Ce sont les consommateurs directs du helper ou de l’hôte
modifiés. Aucun test Java, autre suite Studio, campagne native globale ou benchmark
sans rapport sélectionné. Le nouveau scope `kinematic-progress` ne sélectionne
que `rgn.kinematic-position` pour le retour court.

Le replay Recast Windows conserve **24/32 arrivées**, aucune perdue ni récupérée,
et les mêmes 32 tableaux de routes. Quatre parcours Recast-2 incomplets et quatre
routes indisponibles restent ouverts. Le premier comparatif lu avant terminaison
du driver est explicitement préliminaire et exclu ; le comparatif autoritatif
est recalculé après terminaison et conservé avec `LastTest.log`.

Les trois scènes historiques Windows `dynamic_interception`, `narrow_tunnel` et
`large_agent` passent avant et après, mêmes entrées, géométrie, exigences de
séparation/clearance/réparations et absence de contact obstacle. Leurs trajectoires
physiques changent avec le servo : elles ne sont pas identiques au bit près.
Par exemple, clearance minimale dynamique 0,89259→0,74687, toujours au-dessus de
0,4 inchangé ; séparation minimale 0,62949→0,48331, au-dessus de 0,1 inchangé.
Le passage étroit termine en 623→576 pas et le grand corps en 761→758 ; pas de
gain universel déduit. Les deux sources originales ont été temporairement
restaurées pour la référence, puis les octets finaux restaurés et recompilés.
Seuls les arguments de sortie des CTests générés ont été déplacés ; leurs
métadonnées originales sont restaurées. Les autres fichiers du checkout ont été
préservés. Aucun second SDK, changement de cache/toolchain ou seuil relâché.

Le seul benchmark `navigation-engine`, consommateur du suivi, passe ses deux
contrats absolus et huit comparaisons contrôlées : médiane processus
51,190→54,849 ms, sous 56,309 ms ; contrôle 50,852 ms stable dans les deux sens.
Résultats/ressources identiques aux exigences du framework partagé ; workload et
baseline inchangés. Cette hausse mesurée d’environ 7,1 % reste sous le seuil
historique, elle n’est pas une optimisation CPU. Aucun rejeu pour obtenir un vert.
Ce comparatif unique ne qualifie pas les 21 benchmarks du projet. Le noyau seul
est passé sous Valgrind : le Memcheck Jolt intégral incompatible AVX n’a pas été
relancé. L’essai cognitif initial à 27 est retenu ; extraction de la phase scalaire
partagée, puis revue finale sans suppression.

![Coin physique : progrès local et refus conservé](physical-corner.png)

Orange : ancien plateau ; vert : observation réelle après les corrections.
À gauche, même échelle X/Y et boîte réelle ; à droite, X observé au cours des pas.
Le premier coin est franchi, puis l’observation sort de l’enveloppe baked admise :
refus au pas 340. Le tracé vert s’arrête à ce refus, sans prolongement artificiel.
Figure produite depuis les CSV natifs conservés et inspectée.

Les ablations sont retenues : correction numérique seule toujours bloquée par
l’amortissement, servo seul toujours bloqué par la perte d’une composante ; leur
composition franchit le premier coin. L’audit final des 12 variantes de boîte
échoue encore par OS : **sept refus et cinq parcours au plafond de 2 048 pas**.
Un aller à demi-échelle/axes permutés termine, son retour refuse : aucun des
12 allers-retours n’est qualifié. Les cinq timeouts restants ne sont pas tous
le même défaut subnormal. Ces refus ne sont pas des arrivées ou une récupération
automatique ; le runner `--barrier` retourne bien 1 et demeure séparé du CTest plat.

La suite doit contractualiser le lien entre réponse physique réellement observée
et support conservateur baked, puis isoler les refus de progression encore produits
par le façonnage/certificat. Aucun snap XY/Z, gravité ou damping nul de contournement,
marge ajoutée, fallback ou budget augmenté. La réponse physique au refus, les
mutations, autres corps/modèles, profils extrêmes et enveloppes nettes restent
ouverts. Sous ARCH-001 : amortissements de création Lab hérités encore littéraux,
à migrer vers la configuration propriétaire ; un échec tardif de `Jolt::Update`
n’est pas un rollback, et la fraîcheur de l’observation exposée après cet échec
reste à qualifier. Aucun de ces constats n’est déclaré corrigé ici.

`remaining.md` reste **128/222**, **94 ouverts**. Ce lot ferme des défauts précis,
pas sa case physique composite.

L’archive conserve 301 fichiers, les versions des essais rouges, ablations,
commandes, reçus, CSV et six archives indexées ou contrôlées par empreinte.
108 623 060 octets bruts sont conservés dans 10 780 488 octets compressés ; le
contrôle vérifie aussi les manifestes imbriqués. Les sources qualifiées sont
épinglées par SHA-256 LF. Les scratchs Linux sont archivés/vérifiés avant leur
retrait dans leur processus propriétaire. Voir [stockage](storage.json) pour le
retrait vérifié des copies Windows et du binaire de comparaison terminé ; la
référence physique active de la boîte demeure conservée.

```text
python test/benchmarks/reports/ground-corner-observation-20261029/verify.py --check-source
```
