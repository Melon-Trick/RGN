# Consommateurs du terrain retenu — 18 octobre 2026

Les quatre rétentions ciblées du lot précédent sont migrées : observations
physiques Studio, formations Studio, formations Engine et adaptateur corporel
Ground. Tous conservent désormais l'oracle de terrain par son propriétaire
partagé, via `MotionPlanSupportAccess`, en gardant les stamps/clearance et les
gardes de scène/requête. Aucun réglage, budget, mode ou résultat d'arrivée ajouté.
Les wrappers MotionPlan uniquement utilisés pour posséder un oracle sont retirés.

## Contrats et complexité

L'adaptateur Ground compose toujours le même oracle de navigation avec le même
BodyAudit Jolt, derrière TrajectoryConstraint et ConcurrentTrajectoryQueries.
`makeGroundBodySupport` expose cette composition et son ownership explicite ;
aucun algorithme de collision n'est recopié. Null pour support/audit absent.
La fonction reste un service de consommateur Editor, pas une nouvelle API native
C/Java ni une nouvelle politique de physique hôte.

Pour D wrappers et I IDs de profil copiés : capture O(D+I)/stockage propre O(I),
une allocation du BodySupport comme avant, plus allocations du profil inchangées.
Chaque requête utilise directement l'oracle retenu ;ses coûts physiques/nav restent
séparés. P+C octets propres de source/courbe ne sont plus épinglés par cet adaptateur.
Le premier fit est conservé ;le base plan est détruit avant correction/second fit,
sans retirer sa validation. Reset de façade O(1),destruction O(P+C) et allocateur
hors de ce coût. Aucune suppression des dépendances d'une contrainte hôte opaque.

Les deux formations retirent une allocation de façade MotionPlan par membre.
Lookup O(D)/espace local O(1),au lieu d'une copie O(1) plus cette allocation et la
rétention inutile du payload P+C. Les buffers du groupe/profils restent O(n+I)
pour n membres et I IDs copiés ;contrôles,réservations et forecast inchangés.
Les observations gardent leur terrain sans aliasser la durée de vie du plan.
Les anciens plans peuvent mourir après annulation/remplacement ;les read-sets
qui nécessitent vraiment un contrôleur/plan complet gardent leurs propres captures.
Les commentaires propriétaires détaillent ces coûts ;aucun gain CPU/RSS revendiqué.

## Cinq catégories de validation

1. Rouge/vert : deux refus originaux retenus. Un groupe Engine vivant conservait
   le plan d'un membre annulé ;BodySupport retenait son plan source même avec le
   seul terrain encore utilisé. Les deux régressions deviennent vertes.
2. Contrat physique/ownership :72 variantes =trois échelles,deux rotations,deux
   corps,trois lissages,deux capacités concurrentes. Source/courbe libérées pendant
   que navigation et audit restent vivants ;libération des deux oracles au dernier
   support. Corps capturé par valeur,stamps,preferredRoom,refus nav et mur balayé
   inchangés. Les72 signatures sont identiques hors seul champ de rétention :72→0.
   Le mode diagnostique observe l'ancien défaut,mais le CTest courant l'interdit.
3. Consommateurs :50 contrats Windows et Java FFM/publication locale ;formations
   Engine/ABI,Ground/Volume Studio,croisements,groupes et exécution asynchrone,
   anciens contrôleurs,intentions,Recast et gardes de configuration. Desktop
   compilé,sans session GUI interactive ni passage global de tous les CTests.
4. Portabilité :GCC/Clang et sanitaires partiels,revue stricte/cognitive ciblée ;
   source/cache/SDK protégés et reçus exacts dans l'archive. Un premier build
   découvre l'include privé manquant du compositeur de fixture ;corrigé dans sa
   cible uniquement,sans exposer les internals aux consommateurs publics.
5. Historique :trois compositions physiques privées à64,anciens benchmarks et
   profil CPU courant ;sécurité,dynamique,arrivées et refus originaux conservés
   dans le périmètre documenté,aucune progression universelle revendiquée.

## Limites et suite

Ce lot ferme les quatre rétentions nommées dans ce scan ciblé ;il ne constitue
pas un audit mémoire global. Les propriétés internes d'une contrainte opaque,
l'admission transversale du scratch et des profils et la physique hôte arbitraire
restent hors qualification. Le mode borné CBS reste livré dans son périmètre
accepté,les huit optimums exacts restent hors clôture et leurs refus sont gardés.

Le noyau de guidance stationnaire est toujours à composer dans les propriétaires
produit,avec permissions,observations immuables,freinage,construction admise et
publication collective,C++/C/Java/Studio. Les deux capsules lentes et les autres
blocages Ground ne sont pas clos par ce correctif de durée de vie.

## Résolution réelle des profils

Le compteur historique `unknown_percent` cherche le marqueur littéral [unknown]
dans les piles pliées. Une bibliothèque connue avec une fonction non résolue
peut être renommée par stackcollapse et échapper à ce compteur. Il ne faut donc
pas le décrire comme une mesure de tous les symboles résolus.

Audit des piles brutes :profil d1be20d6,0/7066 échantillons avec cadre non résolu ;
profil007dd826,2/6875 dans libstdc++ ;profil initial du lot à options mixtes,2/8133 (un symbole libstdc++
et une pile tronquée/non résolue jusqu’à0x3ffff). Le marqueur plié de cette capture initiale pèse
0,0123%,mais les deux échantillons incomplets représentent0,0246% des échantillons.
Aucune perte signalée ;les faits natifs restent identiques. Les README des deux
rapports parents précisent cette métrique,sans réécrire leurs archives brutes.

Cette flamme initiale reste une attribution partielle :aucune qualification de
résolution complète ou des boucles globales. Parts inclusives chevauchantes :
LocalAvoidanceSystem87,11%,improveStops35,03%,forecastIntentActor27,23%,proposant
spatial1,83%. Une absence peut venir de l’inlining ;aucun coût nul déduit.
Le temps CPU échantillonné16,299s contre13,778s du parent motive un comparatif
contrôlé séparé ;ces deux captures seules n’établissent pas une régression.

Le comparatif contrôlé aligné passe sans gain CPU :référence14,597s,candidat15,404s
(+5,53%),contrôle15,112s (+3,53% sur la référence). MAD respectifs0,669/1,071/0,590s ;
les contrôles passent dans les deux sens. Huit mesures par rôle,empreinte native
identique sur chaque run,seuil préexistant10%/5ms conservé. Le premier écart de
profils utilisait des options différentes ;aucun verdict de performance n’en est
tiré. Le correctif revendique uniquement la suppression de rétention,et conserve
les mesures plus lentes du candidat ainsi que leur dispersion.

La première capture alignée à499Hz perd un bloc et est rejetée. La capture finale
à249Hz,fréquence indiquée sur la flamme,ne signale aucune perte ;3474échantillons,
0avec un cadre ou symbole brut non résolu. Les deux captures initiales restent
conservées ;la fréquence change uniquement l’outil de mesure,aucun contrôle natif.

## Mesures finales et reproduction

Le comparatif à options identiques utilise le protocole commun inchangé :huit mesures par rôle,référence/candidat/contrôle,CPU fixé et entrées copiées en lecture seule sousLinux /tmp. Chaque exécution doit reproduire la même empreinte complète de trace. Médianes du processus :référence 14597.03ms,candidat 15403.951ms ;verdict `passed`. Seuils10%/5ms et contrôles de référence inchangés. Il s’agit de non-régression du consommateur privé, pas d’un gain CPU global.

Les21 exécutables historiques sont identiques au parent :aucune remesure artificielle,qualifications datées conservées par SHA. Les anciens refus streaming restent dans leurs rapports. Trois nouvelles continuations64/64 en4/2/2489pas,plafonds3600pas/3Mio explicites,ledgers finaux nuls et faits JSON identiques au parent ;aucun verdict initial failed effacé.

Le premier wrapper de temps écrasait son entrée reference.json :warmup rejeté,sorties renommées et entrées protégées. Un second comparatif à options de compilation mixtes est interrompu et invalide. Les trois objets Editor sont ensuite alignés sur -fno-omit-frame-pointer/-fno-optimize-sibling-calls de la référence gelée ;le relink final vérifie explicitement les trois substitutions. Options et liens retenus. Aucun de ces essais invalides n’est un passage de performance.

Le profil aligné retient ses compteurs propres dans [profile.json](profile.json),ses piles brutes horsGit au chemin/SHA indiqué et [sa flamme](flamegraph.svg). Les données initiales incomplètes et l’audit brut sont conservés ;ne pas substituer le compteur plié à une résolution de tous les symboles. Aucun test de collision,qualité,budget ou délai n’est affaibli.

![Continuations physiques actuelles](continuations.png)

Bleu=trajectoire native,orange=départ supplémentaire,vert=fin au repos certifiée dans ce périmètre privé ;échelles identiques,origines recentrées et60s originales en échec conservées.

Source native :un membre canonique navigation_service_moving_formation.cpp.o remplacé dans le SDK. Quatre overlays Editor (dont le propriétaire déjà corrigé) sont substitués aux sources gelées ;les83autres empreintes sont vérifiées. GCC/Clang :11reçus initiaux chacun,puis7finaux sur includes seuls ;sanitaires identiques en nombre,partiels car le SDK/Jolt et les archives restantes ne sont pas instrumentés. Sept unités strictes passent. La composition nouvelle est cognitive2,fixture9/18 ;les hérités66/42/35/33 et budgets de projection32/8 restent suivis sousARCH-001/KIN-001.

Windows :`python tools/test/development.py --scope support-consumers --build build/Windows/editor --configuration Release --publication`. Cinquante contrats initiaux puis cinq finaux après includes seuls ;les corps hors #include sont vérifiés identiques. ABI1.129/559exports et baseline164 inchangés. Linux :qualify.py puis qualify_includes.py gcc/clang/sanitize,strict_includes.py et recettes de replay/benchmark/profilage. Les commandes Ninja sont des modèles, pas une référence Git. Archives et SDK vérifiés par SHA ;aucun VCSRoot ajouté.

Les entrées/sorties des replays identiques ne sont pas dupliquées :[index](reused-artifacts.json) vers [l’archive parent](../ground-guidance-kernel-20261018/validation.zip). Les replays actuels ont bien été exécutés. Les archives brutes parents restent intactes ;seules leurs descriptions de résolution sont précisées.

[Archive de validation](validation.zip) :2,124,797 octets ;SHA-256 `feb2af59a628f7f6c4793526687e34965e3f1ddd84e60122cee44bb610490cd0`.
