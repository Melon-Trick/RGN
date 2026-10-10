# CBS : preuves de paires complètes, marge et coût

PLAN-001 / ARCH-001, **10 octobre 2026**, référence de code `fbf12659`,
suivi `6f3b7981`. **Les huit grands exacts restent ouverts.** Sur le seul
aller standard24 testé ici, les preuves supplémentaires relèvent le plancher
initial d’environ117,73 à120,38 secondes, mais les deux portées épuisent encore
le million de contrôles, sans arrivée. Aucun prototype intégré.

## Cinq catégories

1. **Observation et substitution.** Le port privé readonly emprunté observe une
   racine conflictuelle déjà admise et décline.512 substitutions exact/borné,
   tailles1–4,quotas1–32,conflit présent/absent : résultats,refus,travail,
   admissions et allocations identiques ;192 notifications,PMR live zéro.
   Deux replays sur le même catalogue ne diffèrent dans leurs scènes que par
   l’algorithme et le facteur1/1,25. Tous les champs catalogue natifs égalent
   leurs références datées : exact603 états/million ;borné226 états/674233
   contrôles et24 arrivées sûres. Les scalaires imprimés ont **six chiffres
   significatifs** : comparaison de marge approximative, jamais preuve numérique.
2. **Oracle fini et portée.**576 catalogues indépendamment énumérés3^n,tailles
   2–5,24 graines,ordre direct/inversé,trois échelles,unaires occupées et routes
   alternatives.576 recherches avec calcul complet à chaque état puis576 avec
   calcul à la racine conservent exactement faisabilité/coût optimal.588 racines
   renforcées sur ces1152 exécutions. Les17 cas du port initial puis18 du port
   scoped distinguent cache complet/inconnu,noPath payé,normalisation immédiate,
   témoin clair,absence de preuve d’objectif,largeur65,vide,nombres hors grille
   et borne déjà plus forte. Les576 modèles n’ont pas produit de noPath de paire ;
   les refus complets sont couverts par les substitutions du port, séparément.
3. **Ownership,interruptions et mutants.**94 préfixes de travail interrompus
   et huit préfixes d’allocation refusés sur le modèle de contrôle,PMR libérée
   sur retour/exception. Cela ne couvre pas tous les préfixes de tous les
   modèles. Clang22.1.8,NDEBUG,ASan/UBSan avec détection des fuites :trois fixtures
   vertes (observation,collecte complète,deux portées). Quatre mutants compilent
   puis sont rejetés :double comptage,inconnu transformé en noPath,normalisation
   perdue,portée racine inversée. Refus initiaux d’include de fixture et d’else
   ambigu du mutant retenus ;aucun refus de compilation compté comme mutant
   comportemental rejeté. L’ancien header de mutant après extraction provoquait
   une redéfinition ;déplacé hors de ses includes,refus conservé,mutant final
   compilé puis rejeté. Les portées ont leurs fichiers propres ;identité
   de l’objet optimisé avant/après extraction vérifiée avant réemploi des replays.
4. **Consommateurs et physique.** Trois anciens objets de fixtures reliés à
   chacune des trois archives privées :catalog,reservations,domain-composition,
   neuf exécutions vertes. Les deux essais exacts du même aller24 conservent
   caps1000000/4096/64MiB,1800 pas et120 secondes ;ils refusent au budget,
   physique `not_simulated`. Le root complet normalise aussi les supports :
   son coût unaire115,6 diffère du114,8 de référence. Racine244072 contrôles
   contre155947 ;les descendants héritent du plancher dans la portée racine.
   Moins d’états ou de scratch à budget épuisé ne démontre pas un meilleur solveur.
5. **Contrats,services et provenance.** Collecte payée sous port distinct de
   raffinement retained-only ;normalisation oblige à reprendre avant gel de clé.
   Port de portée pure et implémentations dans leurs fichiers ;composition
   privée centralisée,domaines/frontier/CBSloop partagés. Unaires exactes,
   conversion dyadique,affectation Hungarian et certificat cyclique existants
   réutilisés ;aucun autre solver,pool,moteur CBS,ABI,mode public ou Java ajouté.
   Scratch local PMR.384 membres par archive,383 identiques à la référence,
   seul l’objet CBS remplacé. CRC et chaque SHA des ZIP vérifiés ;figure inspectée.
   Ces fixtures ne qualifient pas le port physique parent,les projections,
   l’I/O privé pendant la requête,la revue stricte/complexité ni l’unité native
   Clang complète. `constrainedPairBounds` préexistant22 reste ARCH-001/PLAN-001.

| Essai | Coût unaire racine s | Plancher racine s | Travail à la notification | Travail total | États | Scratch octets | Arrivées |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| Observation exacte | 114.8 | 117.733 | 155947 | 1000000 | 603 | 5379844 | 0 |
| Observation bornée1,25 | 114.8 | 117.733 | 164097 | 674233 | 226 | 5100928 | 24 |
| Preuves à chaque état | 115.6 | 120.375 | 244072 | 1000000 | 106 | 5016172 | 0 |
| Preuves à la racine | 115.6 | 120.375 | 244072 | 1000000 | 280 | 5152708 | 0 |

![Travail aux quotas d’origine](work.png)

Bleu :arrivées vérifiées ;rouge :refus au quota. Même axe en contrôles ;les
deux colonnes d’observation comparent chaque algorithme à sa propre référence.
Configuration Windows x86_64,GCC13 Release,CPU. Aucun verdict temporel/RSS.

## Décision et suite

Les [matrices connues du 8 octobre](../cbs-paid-weight-graphs-20261008/README.md)
avaient déjà un agrégat optimal dans leur scope. L’essai présent **paie de
nouvelles preuves** sur les conflits courants, puis utilise le calcul partagé.
Il ne refait pas une simple réagrégation ni l’ancien candidat glouton sans
prunage. Un témoin courant clair donne un gain nul ;une donnée retained inconnue
reprend le solve payé, jamais une conclusion d’impossibilité.

[Li et al.,IJCAI2019,§5–6](https://www.ijcai.org/proceedings/2019/0063.pdf) et
[l’implémentation EECBS des auteurs](https://github.com/Jiaoyang-Li/EECBS)
motivent la distinction entre dépendances payées et leur agrégation. RGN garde
son catalogue physique fini,quantum,fenêtre,corps et tiers :aucun gain ni garantie
de grille transféré. Le borné réalisable133,41667362488806 s n’est pas un optimum
exact et ne remplace pas le refus exact.

Prochaine action :capturer au même snapshot le graphe payé et les domaines
discrets de coût, puis mesurer avec un oracle indépendant la marge qu’ils
permettent. Ne pas ajouter un nouveau solve physique si ce modèle n’apporte
aucune borne utile. Garder les [six partitions refusées](../cbs-root-departure-partitions-20261010/README.md)
et les caps ;pas de seuil assoupli,aucun ancien test supprimé.

Sept autres grands cas,Recast,Java,GUI,timings contrôlés,RSS et qualification
globale ne sont pas rejoués dans ce lot. EES reste retiré ;code livré fbf12659.
PLAN-001/ARCH-001 restent ouverts,aucune case de comportement cochée.

`evidence.zip` :77 entrées,
SHA-256 `5214751214a157abbc1fa5c4cbf30e961397ea9cfd22f42717dd7e0145e0f79f`.
`producers.zip` :73 sources,
SHA-256 `20214c4b0ca5cbfe19a4a5644ed11213d53c69d562de51dbe877f53d41c26fdb`.
Binaires conservés sous build,commandes/hashes/refus/producteurs dans les ZIP.
