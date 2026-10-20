# Certificat adaptatif de courbe — variante rejetée

**20 octobre 2026 — PLAN-001 / KIN-001. Aucune modification du fitter livrée,
aucune case de `remaining` fermée.** Base `a81c6aae`. L'expérience, ses tests et
son patch sont conservés dans `evidence.zip` ; les cinq sources de production et
de tests modifiées sont rétablies à cette base. Seules les options de légende du
renderer sont retenues. Les SDK expérimentaux locaux sont des entrées de
validation, pas les binaires correspondant désormais aux sources rétablies.
Le rendu avec les options omises est identique octet par octet à l'ancien PNG ;
le scope `development.py --scope docs` passe après restauration. Il ne relance
aucune suite native et ne transforme pas les résultats expérimentaux ci-dessous
en qualification du HEAD livré.

## 1. Hypothèse géométrique et contrôle rouge/vert

Le rejet d'une capsule contenant une courbe ne prouve pas que cette courbe est
en collision. L'essai subdivise le même polynôme après un refus géométrique typé,
jusqu'à obtenir de nouveaux certificats balayés complets. Il ne considère jamais
un seul midpoint libre comme preuve. Rayons, marges, quotas et défauts inchangés ;
les refus inconnus, d'exécution ou de ressource n'autorisent pas ce raffinement.

72 variantes analytiques couvrent axes, signes, échelles, translations et sens ;
12 fixtures C et 12 Java utilisent le vrai classifieur Volume. Collision réelle,
quota, six refus non géométriques, callback historique et exception sont conservés.
Le premier rouge avait un quota de réparation nul, invalide : il n'est pas une
preuve du bug. `windows-red-admitted` contient le vrai rouge sur configuration
admise. Le patch et les sources gelées permettent de reprendre ces régressions.

La subdivision par bornes convexes est cohérente avec la littérature primaire
sur les [requêtes de proximité de courbes paramétriques, RSS 2019](https://www.roboticsproceedings.org/rss15/p42.pdf).
Cette référence motive la recherche de certificats plus fins ; elle ne garantit
ni notre arithmétique flottante ni la progression de notre contrôleur.

## 2. Régression historique détectée puis réparée dans l'essai

Les premiers passages Windows/Linux font 75/76 : 16 variantes Ground échouent.
La cause est l'épuisement de la précision du paramètre, avec seulement 13–27
échantillons, pas le plafond de 65 536. Le dernier essai distingue une majoration
géométrique encore refusée mais impossible à raffiner du véritable quota de
samples ; il restaure ainsi la réparation historique bornée des nœuds/tangentes.
Les refus initiaux et l'essai supplémentaire d'endpoints sont conservés.

La variante finale passe les mêmes **76 contrats sélectionnés par OS**, dont
les consommateurs/corpus Ground et Recast édités aller/retour sélectionnés par
le scope. Windows réutilise le passage final six contrats + Gradle/FFM/publication
de `windows-precision`, sans recompilation Java autonome ; Linux exécute Java et
publication dans son passage 76. Cela ne constitue pas une suite globale Studio,
une session GUI ou une qualification de tous les domaines.

## 3. Compilateurs, mémoire et performances

Trois unités Clang 22 strictes passent. Le propriétaire modifié et la nouvelle
fixture passent ASan/UBSan ; les autres objets du SDK de référence ne sont pas
instrumentés. Memcheck : 6 080 allocations/libérations, zéro erreur/fuite,
13 836 876 octets alloués cumulés, pas un pic RSS.

Les 21 contrats absolus de benchmark passent : 17 exécutables identiques, quatre
comparatifs avec huit tours et contrôles de référence conformes, seuils originaux.
Médianes référence → essai, en ms : Engine 37,540 → 37,475 ; avoidance
67,274 → 67,688 ; trajectoire 90,893 → 98,903 ; retarget 42,056 → 46,749.
**Aucun gain CPU revendiqué** : trajectoire coûte environ 8,8 % de plus ; retarget
passe sous la marge de jitter de 5 ms déjà présente, sans relâchement du seuil.

Le profil du vrai SDK Linux GCC13 Release à 49 Hz conserve exactement les faits
du rejeu non profilé, hors temps muraux : 3 451 échantillons, aucune perte/pile
inconnue. Parts inclusives, non additionnables : `makeIntent` 34,45 %,
`PositionSampling::sample` 18,84 %, classifieur de segment 1,97 %. L'absence du
symbole projeté dans ces piles ne prouve pas un coût nul. Installation et JSON
sont inclus ; ce profil de la variante refusée n'est pas une mesure de gain.
SVG, raster inspecté, piles agrégées et hash du perf brut local sont conservés.

## 4. Contre-exemple collectif qui interdit l'intégration

Six scènes par OS sont rejouées à 3 600 pas, mêmes scènes et timeouts de 180 s.
**5/6 passent par OS**. Les douze audits physiques passent, sans nouvel événement
de premier échec ni perte d'événement d'arrivée ; les verdicts natifs échoués
restent échoués. Mais le cas avant sans préparation terminale perd l'état
terminal observé de l'agent d'indice 7, sur les deux OS : **61 → 60**. Il avait
atteint sa sous-région et terminé une étape dans la référence ; il reste ici au
repos loin de cette destination. Le garde individuel n'est pas affaibli.

Sa route source est identique ; sa courbe et son exécution changent. La courbure
maximale mesurée diminue de 1 576,90 à 4,88 m⁻¹, mais une courbe plus lisse ne
prouve pas la faisabilité collective. Le snapshot réel à 60 s conserve l'état
complet et les 60 corps terminaux. Depuis ce snapshot, le contrôleur public
termine **seul en 118 pas** ; la trace instrumentée est identique au résultat
public. Cette prévision conditionnelle traverse pourtant le corps désormais
garé d'indice 27 : premier intervalle [0,58333336 ; 0,60000003] s, **27 intervalles
en pénétration** selon le prédicat affine natif exact. Ce ne sont pas des
collisions exécutées : l'avoidance les empêche et l'agent reste bloqué.

Les deux rapports Linux du cas refusé sont conservés complets ; les autres
rapports gardent tous leurs faits hors tableaux de route/trail, avec dernière
position, nombre de samples et hash/emplacement du brut local. Scènes, indices,
snapshot/trace native ciblée et primitive exacte sont des fixtures de diagnostic.
Aucun indice/coordonnée/scène n'entre dans la production.
Les références Windows/Linux ont leurs configurations historiques propres :
elles ne constituent pas une comparaison inter-OS à configuration identique.

## 5. Décision et prochaine action

Le raffinement seul n'est pas intégré, malgré les contrats locaux et benchmarks
passants. Les tests ajoutés sont conservés avec le patch rejeté, sans introduire
une suite normalement rouge dans CTest. La figure exportée montre le même
polynôme, référence à corde maximale explicitement fine 0,25 m contre essai 4 m :
ce n'est ni une comparaison CPU ni une preuve collective.

La suite doit traiter le **contrat commun de continuation et de publication
face aux occupations futures**, avec attente certifiée, crédits cumulatifs,
observations/révisions valides et refus explicites. Séparer le certificat de
courbe, la prévision individuelle et l'admission collective ; ne pas substituer
un mode de prédiction, déplacer un agent garé, réduire une marge ou relancer
implicitement pour masquer ce conflit. Le prototype spatial privé n'établit
toujours pas ce contrat livré. Les neuf grands refus Ground et les autres
chantiers de PLAN-001 restent ouverts ; périmètre CBS borné inchangé.

Vérification des preuves conservées :

```sh
python test/benchmarks/reports/curve-adaptive-certificate-20261020/verify.py
```

Cette commande contrôle les hashes, les reçus sélectionnés et les
contre-exemples ; elle ne réexécute pas les campagnes natives.
