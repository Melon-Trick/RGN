# Ground : reprise entre buts distincts proches — 17 octobre 2026

Les six flux lents à quatre sphères passent de **2/4 à 4/4 arrivées** avec leurs
buts, rayons, profils, Hermite initial et budgets inchangés. Le garde permanent
`rgn.editor-nearby-arrivals` qualifie **18/18 scènes par plateforme**, soit 72 arrivées
Windows et 72 Linux. L’extension comparative Linux atteint **54/54 navigations,
216 arrivées**, sans ancien succès perdu. Il s’agit d’évitement réactif, pas de CBS.

Le correctif reste dans `motion/avoidance/intents/strategies/stopping_arrival.cpp`,
derrière le contrat privé existant. Il reconnaît les régions explicites proches
pendant la reprise et compare chaque voisin avec **son propre** but. La somme des
rayons d’arrivée et de clearance de navigation définit seulement une éligibilité ;
le certificat collectif conserve les vrais corps et toutes les trajectoires
jusqu’au repos. Les buts distincts utilisent la loi native d’arrivée avec le
`slowdownDistance` du contrôleur. Le but partagé conserve sa proposition de
dégagement historique. La proposition ne redémarre pas un corps au repos, ne
remplace pas un freinage volontaire et refuse les profils contraints en orientation.
Elle n’alloue pas et ne possède aucun état retenu propre ; aucun réglage ou mode ajouté.
ABI 1.128, schéma et baseline 164 inchangés.

## Cinq catégories de validation

1. **Contrats et contre-exemples.** 54 configurations natives font varier trois axes,
   deux sens, trois échelles et trois ralentissements ; trois configurations
   supplémentaires caractérisent le dégagement partagé. Préfixes retournant près
   du départ, zéro/héritage, repos, freinage explicite, profil contraint en
   orientation, refus du terrain et quotas restent couverts. Le même test échoue
   sur la production `b78a4d7d`, puis passe après correction. Une autre régression
   refuse l’essai qui ralentissait aussi le dégagement partagé.
2. **Consommateurs et géométrie.** 76/76 contrats Windows, dont 47 Studio,
   puis toute la suite Gradle `check nativeTest build verifyPublication` ;
   63/63 contrats Linux. Recast externe édité dans les deux directions,
   contrôleurs, intentions, réservations, codecs et bindings sont repris.
   Les trois familles historiques 2/3/9 conservent leurs 108 scènes par plateforme.
   Les 18 paires du nouveau garde sont exactes pour les trajectoires, arrivées,
   refus et pas Windows/Linux. Desktop compilé ; aucune session GUI interactive
   ni qualification globale des 125 tests Studio.
3. **Modèles et ressources.** Les 108 rapports comparatifs passent l’oracle indépendant
   de corps balayés et de dynamique, sans augmenter les tolérances. Tous les buts
   et réglages d’entrée sont identiques entre référence et candidat. Pic de payload
   de prévision : 28 144 octets sur 2 Mio, distinct du RSS. GCC 13 et Clang 22 passent
   ASan/UBSan sur la stratégie changée et les trois unités de la fixture complète
   d’intentions physiques ; les autres bibliothèques restent Release, donc cette
   instrumentation est partielle.
4. **Anciens benchmarks et profils.** 21 contrats historiques et 21 comparatifs
   contrôlés passent dans la première campagne, sans reprise temporelle ni
   modification de politique, charges ou baselines. Même compilateur Release,
   anciens objets de harness protégés et archives identifiées. Les faits des quatre
   captures CPU sont identiques à leurs propres replays non instrumentés pour les trajectoires,
   arrivées, refus et compteurs ; aucun symbole inconnu ni perte signalée.
5. **Architecture et revue.** Trois unités strictes Clang 22 passent sans nouvelle
   suppression ; complexité cognitive maximale 12 dans la stratégie, 8 dans la
   fixture d’arrivée. Dispatch typé immuable conservé, loi d’arrivée et enveloppe
   cinématique réutilisées, ownership emprunté synchrone. Les consommateurs ne
   contiennent aucun nouvel algorithme ou branche de mode. Les images issues des
   sorties natives ont été inspectées ; le rendu côte à côte adapte son format
   aux axes pour éviter une grande zone vide. PLAN-001/ARCH-001 restent partiels.

## Extension Linux : navigation et qualification des courbes

| Topologie, quatre sphères | Navigation référence | Navigation corrigée | Garde strict corrigé |
| --- | ---: | ---: | ---: |
| Flux opposés | 12/18 | 18/18 | 18/18 |
| Porte | 18/18 | 18/18 | 18/18 |
| Îlot | 18/18 | 18/18 | 9/18 |

Trois dynamiques, deux poses, trois ordres par topologie ; Hermite 1 explicite.
Les neuf entrées de l’îlot en pose identité n’ont que deux plans courbes sur quatre,
avant comme après. Elles arrivent toutes au repos, passent l’audit et conservent
les régions demandées ; **le garde exigeant quatre courbes reste négatif**.
Qualification stricte globale 39/54→45/54 ; navigation 48/54→54/54. Ces neuf entrées
ne doivent être ni comptées comme qualifiées en courbes, ni présentées comme des
blocages de navigation. Les rapports et verdicts originaux sont conservés.

Les régions originales sont capturées avant la répartition des buts dans les
fixtures. Le contrat ordinaire Ground mesure l’arrivée autour du bout de chemin
projeté ; il ne crée pas une boule 3D stricte au but pré-projection. Aucune réduction
de rayon ou réaffectation de destination n’est livrée par ce correctif.

![Deux puis quatre arrivées](identity.png)

![Même correction après transformation](quarter-turn.png)

Vert : arrivé ; rouge : premier échec ; ocre : non terminé ; pointillés : rayons
finaux en projection XY. Axes de même échelle avant/après ; durées simulées,
jamais mesures de gain CPU entre un refus et une arrivée complète.

## Quatre profils CPU

499 Hz, `cpu-clock:u`, DWARF 64 Kio, GCC 13 Release. Ces captures courtes attribuent
le travail ; elles ne constituent pas une comparaison de vitesse entre des
exécutions qui n’accomplissent pas la même tâche. Les parts inclusives se recouvrent.

| Profil | Arrivées | Pas | CPU échantillonné ms | Prévision d’arrêt incluse |
| --- | ---: | ---: | ---: | ---: |
| reference / identité | 2/4 | 1195 | 488.98 | 67.21 % |
| reference / quart de tour | 2/4 | 1195 | 496.99 | 69.76 % |
| candidate / identité | 4/4 | 1226 | 535.07 | 67.04 % |
| candidate / quart de tour | 4/4 | 1226 | 496.99 | 62.90 % |

![Prévision du cas corrigé](candidate-identity.png)

Largeur : temps CPU échantillonné ; hauteur : pile ; couleurs sans signification
métier. Zéro échantillon dans un helper court ne signifie pas coût nul.
[Référence identité](reference-identity.svg), [corrigé identité](candidate-identity.svg),
[référence transformée](reference-quarter-turn.svg), [corrigé transformé](candidate-quarter-turn.svg).
Faits et compteurs : [profils](profiles.json), [mesures](summary.json),
[comparaison et qualification des entrées](analysis.json).

## Essais rejetés et limites restantes

L’admission anticipée de tous les buts proches et son premier correctif réactif
restent rejetés. Le premier essai de ralentissement uniforme passe 137 contrats,
mais perd deux variantes en spline naturelle :13/16 au lieu de 16/16. Son passage
large est arrêté à 138 contrats, un échec et 16 non exécutés ; Java n’est pas atteint.
Ces 16 contrats sont repris dans le périmètre final. Le comportement de dégagement
partagé est rétabli puis les 36 variantes de spline naturelle repassent, avec la
nouvelle régression native. Les reçus provisoires et négatifs restent identifiés
dans l’archive ; ils ne deviennent pas une qualification globale 125/125.

Cette campagne finie couvre des buts proches à quatre, des sphères et les
consommateurs historiques sélectionnés. Les anciennes matrices locales 18/27,
grandes réservations 40/54 ou 42/54 selon fenêtre, flux opposés à seize et accès
aux places occupées restent à rejouer/traiter dans leurs périmètres propres.
Parité C/Java des topologies à huit, corps mixtes/inclinés, oracles correspondants
et physique d’un hôte restent ouverts. Le mode CBS borné livré conserve son
[périmètre accepté](../../../../docs/cbs_delivery_scope.md) ; les huit grands
optimums exacts ne sont pas des critères de clôture et ne sont pas déclarés résolus.

## Reproduction et intégrité

```powershell
python tools/test/development.py --scope nearby-arrivals --build build/Windows/editor --configuration Release --jobs 2 --publication
```

Le scope permanent est un retour ciblé de 20 contrats ; les périmètres élargis,
comparatifs et variantes sont enregistrés avec leurs commandes et sélections.
[Archive de preuves](evidence.tar.xz), [SHA256 et contrôle des membres](evidence.json).
Elle contient scènes, rapports natifs, JUnit, logs, hypothèses rejetées, sources
des fixtures et recettes adaptées aux arbres de build conservés ; elle ne fournit
pas un SDK binaire. Les archives/runners gelés et les `perf.data` restent sous
`build` et Linux, identifiés par SHA256 ; les sources/objets historiques protégés
et commandes de liaison sont enregistrés. Chaque membre est vérifié après
compression. Aucun succès universel ou gain CPU global n’est revendiqué.
