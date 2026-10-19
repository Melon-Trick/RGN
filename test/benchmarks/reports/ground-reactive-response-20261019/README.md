# Réponse réactive et reprise physique

Qualification ciblée du 19 octobre 2026, référence `e96d8753`.
Tickets KIN-001, PLAN-001 ; architecture et parité générale ARCH-001 restent partielles.

## Défaut et correction

Une correction réactive pouvait satisfaire une fraction positive du changement de
vitesse demandé et être admise indéfiniment sans prévision de continuation. Dans
les trois anciens flux rapides tournés, un agent ne franchissait plus le voisin
immobile et le watchdog refusait au pas 601 : trois arrivées sur quatre.
La correction affine exacte antérieure avait exposé cette limite de décision ;
elle conserve sa borne et son identité d’intégration. Ne pas la révoquer.

Le helper pur `preservesRequestedVelocityChange` appartient au contrat existant
`intent_admission_policy.h`. Pour vitesse précédente v, préférée p et choisie s,
il teste `(p-v)·(s-p) >= 0` : fournir la projection complète du changement demandé,
sans contraindre ici les composantes orthogonales. Une demande inchangée reste
satisfaite. Les opérandes sont élargis avant soustraction : aucune différence
binaire32 ne déborde dans le calcul. Le prédicat reste flottant, sans epsilon et
sans promesse d’exactitude rationnelle générale.

C’est une décision d’éligibilité à la prévision commune, utilisée par les deux
familles existantes, sans nouveau mode ni branche par scénario. Ce n’est pas un
certificat de collision ou une garantie de progression universelle. Les rollouts,
contrôles de paires/support, transactions et refus existants restent autorités de
publication. Un refus optionnel peut conserver la réaction indépendamment
certifiée, selon le contrat existant ; aucune progression n’est alors promise.
Aucun réglage, budget, délai, watchdog, identité publique ou ABI n’est modifié.
Les anciens deltas temporaires et leur include inutilisé sont retirés.

Le commentaire d’implémentation précise O(1) temps/mémoire auxiliaire par source,
O(n) dans le passage existant, sans allocation ni état retenu par ce prédicat.
Les callbacks, contrôles de support et prévisions bornées ont leurs propres coûts.
Aucune amélioration asymptotique ni accélération CPU globale n’est revendiquée.

## Cinq catégories de validation

1. **Régression et limites numériques.** Le contrat maintenu `physical-intents`
   refuse la première nouvelle assertion sur la référence : rouge conservé dans
   `red-windows`. Il passe après correction. Sa matrice finale de 432 variantes
   couvre deux familles, six axes signés, trois échelles, repos/mouvement initial,
   réponse partielle/complète/supérieure et correction latérale facultative.
   L’option privée « toute correction exige une prévision » est écartée : les
   réponses complètes orthogonales doivent rester ordinaires. Un probe pur
   supplémentaire vérifie 216 classifications, du sous-normal minimal au maximum
   fini, sous GCC/Clang, ASan/UBSan et Memcheck ; pas de qualification sanitaire
   globale d’Engine. Sources et commandes sont conservées.
2. **Consommateurs et architecture.** 111 contrats Windows et 111 Linux,
   incluant le vrai `editor-nearby-arrivals`, les corpus externes Recast édités
   dans les deux directions, contrôleurs, intentions, réservations, CBS,
   incrémental et consommateurs publics. Java FFM et publication locale passent
   par Gradle, sans second runner Java. Après imports directs et formatage,
   quatre contrats ciblés finaux passent sur chaque plateforme ; l’archive et le
   rapporteur Linux finaux sont identiques aux binaires gelés de la campagne.
   Clang 22 syntaxe stricte et clang-tidy passent sur les deux unités. Le premier
   refus include-cleaner est conservé puis corrigé. Test maintenu : 588 lignes,
   sans exception à la limite 600. Les 432 variantes fines sont natives ; leur
   reproduction spécifique C/Java reste sous ARCH-001/PLAN-001. Pas de nouvelle
   stratégie ni service global ; contrat de calcul pur dans le package propriétaire.
3. **Studio, historiques et sécurité.** Sur chaque plateforme : 18/18 scènes
   proches, 72 arrivées, quatre plans courbes par scène, régions originales et
   audit continu conservés. Les trois anciens refus passent à quatre arrivées
   au pas 599. Les 24 capsules historiques gardent 20 navigations sûres et les
   quatre refus lents identité au pas 582 (anciennement 554), aucun succès
   individuel perdu. Les 27 rapports des 18 scènes Ground sont identiques hors
   CPU à leur référence de plateforme : 96 arrivées et 82 296 checks natifs de
   tubes ; les refus des grandes grilles sont conservés. Huit catalogues CBS
   bornés gardent 192 arrivées par plateforme, mêmes limites consommées.
   Les 24 rapports capsules et 18 proches sont strictement identiques entre
   plateformes hors CPU (types numériques et zéros signés compris). Ground
   conserve 35 écarts hérités sur 11/27 rapports : coordonnées au plus
   6,34e-21 m et quatre octets de search_bytes dans trois refus à seize.
   Chaque plateforme étant identique à sa référence, ce lot ne crée pas ces
   écarts ; leur qualification générale reste ouverte.
4. **Performances protégées.** Tous les clients des 21 benchmarks sont recompilés
   avec les déclarations de leur rôle et les flags configurés ; vingt exécutables
   sont identiques, seul avoidance change. Les contrats absolus et comparatifs
   utilisent le framework natif, huit paires, warmup et contrôles de référence,
   mêmes workloads, baseline et seuils. Résultats dans `benchmark-gate`.
   Les 21 contrats/comparatifs passent, contrôles de référence compris.
   Avoidance : médianes 61,855→63,872 ms, limite conservée 68,040 ms ;
   aucune accélération revendiquée. Aucun résultat inconclusif dans ce lot.
5. **Profils et images.** Quatre observations réelles sous perf cpu-clock 499 Hz,
   DWARF 64K, rapports ordinaires/profilés identiques hors CPU, compteurs de perte
   et symbolisation vérifiés. Attribution inclusive dans `profiles/summary.json` ;
   les pourcentages des piles imbriquées ne s’additionnent pas. La prévision
   d’arrêt couvre 69,5–78,6 % des échantillons inclusifs, les mises à jour du
   contrôleur 40,4–48,8 % ; cette attribution ne mesure pas un gain CPU. Les
   quatre PNG de flammes ont aussi été inspectés. Trois images
   générées par `tools/visualization/render_crowd_arrival_region.py` depuis les
   sorties natives ont été inspectées : échelles communes, régions en pointillé,
   vert arrivé, rouge alerte conservée. Elles montrent 3/4 avant et 4/4 après.

## Rejeu et preuves

L’archive conserve les politiques development, le rouge, les imports corrigés,
les replays, contrôles de tubes, campagnes exactes, comparatifs et profils.
Les scripts sous `build/ground-reactive-recovery-20261019` sont les recettes de
cette livraison ; chemins des binaires gelés et SHA dans `runtime-identity.json`.
`source-identity.json` distingue SHA bruts et normalisés LF. Les références
antérieures, les essais privés et leurs limites restent conservés.

La réédition PE Windows peut changer son SHA ; aucune identité binaire finale
Windows n’est déduite du SHA du premier rapporteur. Les passages finaux ciblés et
la revue des changements mécaniques sont séparés de la campagne de 111 contrats.
Les preuves Linux finales possèdent une identité binaire explicite.

## Limites et suite

Les quatre capsules lentes restent en échec. La coopération privée qui les résout
n’est pas intégrée par ce lot : prochain travail sous admission du groupe
ordinaire complet, deux captures tardives et certification/publication atomique.
Le correctif ne prouve ni toutes les congestions, ni les corps inclinés/mixtes,
ni une physique hôte, ni une session GUI Studio. CBS borné garde le périmètre
accepté ; les huit grands optimums exacts ne sont pas déclarés résolus.
Aucun ticket clos et aucune case générale cochée : 108/212, 104 ouvertes.

![Trois arrivées avant, quatre après](visual/forward.png)

[Flamme lente 0,8](profiles/slower-0.8-identity-candidate-1800.svg) · [Flamme lente 1,2](profiles/slower-1.2-identity-candidate-1800.svg)
