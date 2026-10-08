# CBS : projection radiale sous contraintes du nœud

PLAN-001 / ARCH-001, 8 octobre 2026, parent `bb8864cd784d2691f528e3c1127107a22c9903ba`.
Diagnostic privé ; aucun algorithme ou ABI ajouté à main, aucun ticket clos.

## Cinq catégories qualifiées

1. Contrats/ownership : un port observateur noexcept, identité copiée du nœud,
   contexte empruntant les quatre callbacks sans copie, un helper entier pur,
   consommateur du kernel radial existant, I/O séparée après les verrous.
   Matrice `get(a,b)` signifie `tick(b)-tick(a)>=borne` ; l'intervalle
   pour `tick(a)-tick(b)` est `[get(b,a),-get(a,b)]`.
   **Erratum : le candidat archivé utilisait ces deux bornes dans l'ordre
   inverse.** Son adaptateur diagnostic était erroné ; le CBS livré ne l'était pas.
   Pour un corner `(X,Y)` et `L<=x-y<=U`, sa fermeture minimale est
   `x=max(X,Y+L),y=max(Y,X-U)`, puis vérification des caps. Le radius certifié
   fournit deux orthants inférieurs ; leur projection reste une relaxation.
   Routes fixées, identités concordantes, résultat scalaire fini complet,
   radius non nul et bornes numériques admises exigés. Partiel reste inconnu.
   Le diagnostic ne publie ni coût, ni prune, ni état impossible dans le moteur.
2. Oracle indépendant : 197676 minima entiers exhaustifs et 262144 entrées de
   graphes physiques (les entrées sans collision initiale n'appellent pas
   l'exclusion), 17 cas non supportés/extrêmes, callbacks empruntés et interruption
   propagée sans publication. GCC13 Windows, Clang22/GCC13 Linux et ASan/UBSan,
   NDEBUG, Werror, quatre builds. Ce modèle ne prouve pas toute la navigation.
3. Revue stricte native et fixture, seuil17 inchangé, aucun nouveau suppressor.
   Mutant compilable inversant le signe de la borne rouge. Échecs conservés :
   formatage ignoré renvoyant des fichiers vides dans le prototype (restaurés
   depuis producteurs, sortie non vide désormais exigée), include de type
   manquant dans le vrai TU, durée de vie de l'observateur, imports directs et
   linkage de fixtures. Revue réparée passant ; aucune source livrée altérée.
4. Douze replays natifs : six témoins et six diagnostics, mêmes scènes/caps,
   objectif exact/facteur1, deux12 arrivent et quatre24 au million. Tous les
   champs hors temps identiques aux historiques : routes, arrivée, états,
   travail, scratch et configuration. Sécurité simulée seulement sur les
   arrivées ; le refus au quota ne prouve pas l'infaisabilité. Caps originaux
   1000000 contrôles,4096 nœuds,64MiB.
5. Provenance/CRC/SHA et deux figures issues des sorties natives, source finale
   identique à la copie compilée. Témoin et diagnostic recompilés après revue
   des inclusions/fixtures, bibliothèques/headless bit-identiques aux replays.
   Sources/producers/commandes/échecs/raw captures retenus ; binaires exclus de
   l'archive mais empreintes et copies locales conservées. Figures : bleu
   arrivée, rouge quota, mêmes axes, LinuxClang22 Release CPU sans verdict CPU.

## Mesures

Comptes de tous les calculs froids d'exclusion terminés ; les exemples sont
limités à32 par catégorie/requête. Les hits de cache, captures interrompues et
paires non demandées restent inconnus. Aucun solve/oracle supplémentaire,
Node inchangé. Buffer diagnostique préalloué hors PMR avant verrou ; aucun
verdict mémoire totale/CPU. Les ticks plus forts ne sont pas un certificat
de coût flottant canonique de l'objectif entier.

| Cas | Inconnus | Inchangés | Renforcés | Corners impossibles | Exemples au-dessus des ticks courants |
| --- | ---: | ---: | ---: | ---: | ---: |
| catalog-12-volume-False | 123 | 0 | 0 | 0 | 0 |
| catalog-12-volume-True | 75 | 0 | 0 | 0 | 0 |
| catalog-24-volume-False | 244 | 0 | 0 | 0 | 0 |
| catalog-24-volume-True | 343 | 0 | 0 | 0 | 0 |
| catalog-24-volume-True-order | 357 | 0 | 0 | 0 | 0 |
| catalog-24-volume-True-transform | 353 | 0 | 0 | 0 | 0 |

Les exemples complets sont revérifiés par énumération indépendante Python
des départs du premier agent et admission minimale du second. Le dernier
compte est limité aux exemples conservés et ne mesure pas toute la recherche.
Ne pas confondre renforcement de la relaxation et hausse de la borne déjà livrée.
**Erratum de diagnostic du même lot :** les 1495 résultats inconnus ne
mesurent pas l'éligibilité du certificat. L'adaptateur inversait les bornes
relatives de la vraie matrice ; par exemple une fenêtre valide `[-79,100]`
devenait `[100,-79]`. Parmi les 186 captures aux routes fixées, le diagnostic
suivant distingue 180 résultats scalaires complets finis avec rayon et six
noPath sans rayon. La conclusion initiale « aucun scalaire complet aux routes
fixées » était donc fausse et est retirée. Les données brutes et l'archive
initiale restent conservées comme reproduction de cet échec.

L'oracle entier pur et les replays historiques identiques restent valides
dans leurs périmètres ; ils n'avaient pas testé cet adaptateur. Le
[lot corrigé](../cbs-node-radial-component-20261008/README.md) ajoute 2096
intervalles issus de vraies matrices dans quatre layouts, les deux orientations
et un mutant compilable de l'adaptateur initial qui échoue. Seules ses captures
corrigées peuvent servir à mesurer le gain sous contraintes du nœud.

## Sources primaires et suite

[WDG §5–6](https://www.ijcai.org/proceedings/2019/0063.pdf) impose les contraintes
du nœud aux deux agents et distingue calcul paresseux/mémoïsation.
[CBSH2-RTC solve2Agents](https://github.com/Jiaoyang-Li/CBSH2-RTC/blob/main/src/CBSHeuristic.cpp)
reconstruit ces contraintes ; dépendance positive ne certifie pas à elle seule
la cardinalité de chaque branche.
[CCBS auteurs](https://github.com/PathPlanning/Continuous-CBS/blob/master/cbs.cpp)
replanifie sous contraintes temporelles. Ces solveurs n'ont pas le même domaine
que nos catalogues finis/départs quantifiés/corps continus ; garanties non transférées.
Les sources ont été revérifiées lors du lot, sans code externe copié.

Suite : utiliser les mesures du lot corrigé et distinguer le rayon typé du
coût scalaire. Une interruption sans résultat, une capture absente ou un noPath
scalaire ne remplace pas ce certificat. Avant tout raccordement, établir le
certificat canonique entier et sa provenance, puis le rejouer sous les budgets
originaux. Ne pas réutiliser un coût contraint sous la clé scalaire actuelle
sans cette matrice : cette clé n'inclut pas ses bornes.
Huit refus exacts large toujours ouverts. Le borné1,25 conserve sa qualification
datée ; quatre autres grands cas,Recast,Java,GUI et timings non rejoués ici.
