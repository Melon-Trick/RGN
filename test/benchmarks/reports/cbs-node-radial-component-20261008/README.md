# CBS : certificat de composantes et causes d'inéligibilité

PLAN-001 / ARCH-001, 8 octobre 2026, parent `521d8b6cf09f112704f2d368fb453280c25991ce`.
Diagnostic privé, aucun algorithme/ABI/Node modifié dans main, aucun ticket clos.

## Cinq catégories qualifiées

1. Contrats/composition : deux politiques distinctes (scalaire complet ou
   composantes d'un résultat terminé) derrière le même contrat, table immuable
   privée, un seul kernel de projection des corners. Le rayon typé du kernel
   radial existant conserve sa preuve même si son coût scalaire s'arrête au
   plafond : tous les déplacements relatifs strictement plus petits admis ont
   été exclus. Les corners eux-mêmes ne sont pas nécessairement libres.
   Routes fixées/identités/fenêtre/bornes/valeurs finies validées. Coût partiel
   et absence de capture sont distincts ; exception sans résultat ne certifie rien.
   Statistiques de complétude séparées de l'orchestration et de l'I/O, contexte
   emprunté, Node/cache/PMR inchangés. Aucun coût, prune ou noPath publié.
2. Oracles indépendants : 2096 intervalles issus de vraies matrices DBM,
   quatre layouts (dense64, diagonale nulle64, int8, int16), les deux
   orientations et tous les départs admis. `get(a,b)` impose
   `tick(b)-tick(a)>=borne` ; pour `tick(a)-tick(b)` l'adaptateur donne
   `[get(b,a),-get(a,b)]`. Puis 197676 optima pour les deux politiques,
   puis scalaire partiel injecté avec la même preuve composante ;262144 entrées
   de graphes physiques à plafonds finis/infinis et trois échelles0,125/1/16.
   Entrées sans contact initial ignorées par l'exclusion. 17 gardes scalaires,
   combinaisons de refus des composantes, pointeurs empruntés/interruption,
   valeurs de raisons et observateur désactivé. Quatre builds NDEBUG/Werror :
   GCC13 Windows, Clang22/GCC13 Linux et ASan/UBSan. Ce modèle ne qualifie pas
   toute la navigation réelle ni le coût flottant canonique de l'objectif entier.
3. Revue stricte native et fixture incluant le reporter, complexité≤17 dans
   la fixture, seuil/profil inchangés, pas de nouveau suppressor. Mutant
   compilable de l'entrée de composition2 remplacée par la politique complète
   rouge avec la fixture finale ; mutant compilable inversant l'adaptateur
   DBM initial rouge sur les vraies matrices. Tests initiaux et versions de production
   conservés. Un rejeu interrompu a perdu ses sorties temporaires Linux avant
   copie :aucune qualification pour ce passage, marqueur retained. Nouveau
   producteur sauvegarde chaque cas après finalisation de ses rapports Linux.
4. Douze replays :six témoins/six diagnostics, tous les champs hors temps
   identiques aux historiques. Deux12 arrivés aux mêmes objectifs ;quatre24
   refusés au million. Caps1000000 contrôles/4096 nœuds/64MiB et exact/facteur1
   inchangés. Configurations/routes/états/scratch conservés. Sécurité simulée
   sur les arrivées ;un quota ne prouve pas l'infaisabilité. Aucun verdict CPU.
5. Provenance14 sources finales identiques aux copies compilées et aux gardes
   des quatre builds de fixtures,68 sources livrées gardées, commandes/rapports/
   producteurs/captures/échecs/CRC/SHA et deux figures de sorties natives.
   Binaires exclus de l'archive, empreintes et copies locales retenues. Bleu :
   arrivée, rouge :quota ;axes cohérents,LinuxClang22 Release CPU sans mesure CPU.

## Mesures

| Cas | Inconnus | Inchangés | Renforcés | Projections vides | noPath complet sur routes fixées | Partiel sur routes fixées | Exemples renforcés au-dessus des ticks courants | Gain composante maximal échantillonné en ticks |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| catalog-12-volume-False | 94 | 29 | 0 | 0 | 0 | 0 | 0 | 0 |
| catalog-12-volume-True | 73 | 2 | 0 | 0 | 0 | 0 | 0 | 0 |
| catalog-24-volume-False | 215 | 29 | 0 | 0 | 0 | 0 | 0 | 0 |
| catalog-24-volume-True | 305 | 36 | 0 | 2 | 2 | 0 | 0 | 0 |
| catalog-24-volume-True-order | 316 | 37 | 0 | 4 | 2 | 0 | 0 | 0 |
| catalog-24-volume-True-transform | 312 | 37 | 0 | 4 | 2 | 0 | 0 | 0 |

Totaux :`{'unknown': 1315, 'unchanged': 170, 'strengthened': 0, 'impossible': 10, 'nonfixed': 1309, 'fixed_nopath': 6, 'fixed_partial': 0, 'fixed_complete': 180, 'fixed_missing_radius': 6}`. Corners impossibles ne signifient ici aucune décision du
moteur. Les deux dernières colonnes portent sur les exemples conservés seulement.
Le gain composante soustrait le maximum des ticks courants et de la somme
des floors plus le rayon ; il ne confond pas ce rayon déjà connu et l'effet DBM.
Pour chaque exemple éligible, vérification Python indépendante par énumération
des départs du premier agent et admission minimale du second, sans reprendre
la formule des deux corners C++. L'inéligibilité est comptée par cause, et les
exemples inconnus aux routes fixées sont conservés séparément des autres.

## Correction du diagnostic précédent

Le candidat du rapport `cbs-node-radial-projection-20261008` inversait
l'intervalle relatif de la DBM dans son adaptateur : une fenêtre `[-79,100]`
devenait `[100,-79]`. Son oracle entier pur ne couvrait pas cette conversion.
La conclusion « aucun scalaire complet sur routes fixées » était fausse :
180 résultats complets finis avaient un rayon, six noPath n'en avaient pas.
L'erratum du rapport précédent retire cette conclusion ; son archive et ses
replays restent conservés. Le passage initial de ce lot, lui aussi inversé,
est sous `screen-reversed-interval` et ne qualifie pas la qualité de la borne.
Les douze replays corrigés ci-dessus sont distincts et seuls utilisés pour
les mesures d'opportunité. Le CBS livré n'a jamais utilisé cet adaptateur.

Captures seulement sur calculs froids d'exclusion terminés :hits de cache,
paires non demandées et calculs interrompus inconnus. Maximum160 exemples par
requête,32 par statut plus32 inconnus fixés,buffer25KiB avant verrou hors PMR.
Aucun verdict mémoire totale,CPU ou progrès universel.

## Recherche et suite

[WDG §5–6](https://www.ijcai.org/proceedings/2019/0063.pdf) et le
[solveur de paires CBSH2-RTC](https://github.com/Jiaoyang-Li/CBSH2-RTC/blob/main/src/CBSHeuristic.cpp)
utilisent les contraintes du nœud et les incluent dans leur mémoïsation.
[CCBS auteurs](https://github.com/PathPlanning/Continuous-CBS/blob/master/cbs.cpp)
replanifie sous contraintes temporelles. Nos catalogues finis, départs
quantifiés et corps continus n'autorisent aucun transfert automatique de garantie.
Sources primaires consultées pour ces lots, aucun code externe copié.

Les dix projections vides sont une opportunité de refus de nœud à qualifier
séparément, avec routes/floors/rayon/snapshot identiques ; aucune décision du
moteur n'est publiée dans ce lot. Ce refus ne doit entrer ni dans le cache
scalaire ni dans le cache agrégé, dont les clés ne contiennent pas la matrice.
Un screen sous caps originaux reste nécessaire avant activation. Les lectures
déjà payées du cache scalaire restent une autre piste de diagnostic ; ne pas
déduire un rayon d'un coût scalaire, d'une absence ou d'un noPath. Le certificat
canonique entier reste nécessaire avant tout renforcement de coût.
Huit refus exacts large toujours ouverts ;borné1,25 conserve sa preuve datée.
Quatre autres grands exacts,Recast,Java,GUI et timings non rejoués ici.
