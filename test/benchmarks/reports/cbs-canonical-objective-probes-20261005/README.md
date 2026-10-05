# CBS : défaut de borne canonique et deux corrections isolées refusées

PLAN-001 / ARCH-001 / REG-002, **5 octobre 2026**, référence
`d289dd11b00a08525bb0830e3ef3bd2c4022bbf0`. Le parcours partagé précédent est intégré ;
**aucun code de ces deux essais n’est intégré**. La stratégie acceptée conserve
un défaut numérique de son contrat sur six catalogues finis à grande amplitude.
La correction par encadrement global est sûre sur les matrices vérifiées, mais
elle augmente travail/scratch sur les deux originaux Studio à12 : garde refusé.
Le triangle fractionnaire sûr reste lui aussi refusé. Aucun seuil relâché.

## Cinq catégories

1. **Régression numérique actuelle** : l’oracle d’origine puis les headers
   réellement acceptés sont compilés et exécutés sur les données indépendantes.
   Six dépassements, counts24/64, exposant1000, minima unaires séparés de50
   exposants, topologies chaîne ou conditionnelle, trois placements/ordres.
   Exemple24 : borne acceptée `1.500112050060775e+302`, feuille réalisable
   `1.5001120500607746e+302` ; dépassement `3.806763285703125e+286`
   (deux voisins flottants). Les six données et sorties sont retenues dans
   `accepted-policy-regression.json`. Ce sont des catalogues de coût au contrat
   privé, pas une panne physique observée sur une carte Studio. Le minimum de
   paires flottant ne justifie pas à lui seul l’addition brute de ses différences
   à un objectif canonique de n composantes. Le premier essai de triangle qui
   conservait max(borne brute, plancher sûr) échoue : version refusée conservée.
2. **Encadrement/admissibilité** : triangle réparé, deux substitutions chacune
   1 680 cas/26 208 comparaisons avec des objectifs de feuilles indépendants.
   Correction paire seule : chacune6 720 cas, dont5 040 paires à2 acteurs,
   **31 248 comparaisons**. Aucun dépassement dans ces matrices ; les six rouges
   deviennent verts hors main. Counts2/3/4/8/12/24/64/128, mêmes cinq topologies,
   trois placements, huit exposants−1074 à1000 et deux régimes d’amplitude.
   Les 336 tables sans solution jointe ne sont pas déclarées réalisables ou
   noPath par une simple borne. Gain réel commun de paire, triangle demi-somme
   sous contrat distinct, gamma et arrondis techniques partagés ; minimum
   unaire initial conservé, aucune tolérance de coupe. Après extraction du gain
   de paire, les1 680 sorties du contrat de valeur antérieur restent exactes
   et ses22 refus passent. Le helper847/3 388 rationnels reste inchangé par hash,
   preuve datée héritée, pas un nouveau rejeu annoncé.
3. **Contrôles/ownership/capacité** : deux substitutions, chacune1 920 préfixes
   pour le triangle,1 722 pour la paire ; arrêt à chaque charge budget/cancel,
   trace préfixe exacte. Chaque substitution :144 transitions d’oracle pour
   le triangle,48 pour la paire (normalisation, infeasible, les deux ensemble,
   exception hôte) ;48 seuils PMR et aucun byte vivant après retour/refus.
   Deux substitutions chacune576 refus numériques avant PMR/rappel : trois
   modes non nearest et FTZ seul/DAZ seul/les deux, counts2/3/8/24, quatre graines,
   six modes. Résultat invalidRequest ; ce n’est pas une infeasibilité.
   Counts0/1 gardent576 traces historiques, sans paire à certifier. Aucune
   mutation de mode dans les stratégies, fixtures restaurées ; flags flottants
   éventuellement levés par l’arithmétique. Ces capacités ne sont pas requalifiées
   en C/Java ou sur d’autres plateformes. Hypothèses : coûts finis non négatifs,
   options courantes minima des descendants, preuve complète si gain positif,
   snapshots stables et arithmetic binary64 strict nearest/subnormaux graduels.
4. **Studio/anciens consommateurs** : quatre originaux par essai, audit physique,
   arrivées, routes et objectif exacts. Deux12 arrivent ; deux24 refusent encore
   au million, sans simulation ni arrivée. Cinq consommateurs historiques de
   la correction paire recompilés et passants. Le tableau ci-dessous garde
   les hausses ; aucune variante, timing CPU, campagne Recast/Java/publication
   ou globale lancée après ce refus. Les anciennes qualifications restent datées.
5. **Architecture/conventions** : parcours partagé inchangé, ports de sélection,
   de coût et d’objectif explicites ; aucune copie de géométrie/oracle/moteur,
   clé admise figée. Façade de couplage distincte du matching de paires, choix
   central du candidat triangle ; correction paire sélectionne toujours les
   mêmes paires. Gain de paire partagé avec le triangle, diagnostic d’overflow
   distinct de la borne publiée. Lint strict final **5/5**, diagnostics initiaux
   et réparations conservés (optionals/imports/linkage/initialisation).
   Cognition native nouvelle≤6, plancher3, somme2 ; parcours partagé16/12
   conservé, harnesses≤17. Contrats/traces/sorties exacts après revue. L’objet
   natif paire est identique : captures et cinq consommateurs conservés par
   identité. Objet triangle différent après réparation du constructeur/optional :
   captures du **candidat avant revue**, explicitement datées par son reçu,
   pas une nouvelle qualification de l’objet final ni un gain CPU. Le rejet
   initial suffit à écarter cette politique ; aucune intégration revendiquée.
   Java/RGN/IDE/diff passent, aucune source native principale modifiée, aucun
   dossier/package possédé devenu vide. La conformité globale reste ouverte.

## Mesures retenues

| Essai | Catalogue | Travail référence→essai | États référence→essai | Scratch référence→essai (octets) |
| --- | --- | --- | --- | --- |
| Triangle | 12 aller | 704224→826147 | 907→1187 | 3203476→3329804 |
| Triangle | 12 retour | 163975→574937 | 53→874 | 2811540→3166740 |
| Triangle | 24 aller | 1000000→1000000 | 371→229 | 5339568→5226840 |
| Triangle | 24 retour | 1000000→1000000 | 198→150 | 5230200→5188568 |
| Paire sûre | 12 aller | 704224→935074 | 907→1445 | 3203476→3447692 |
| Paire sûre | 12 retour | 163975→704825 | 53→1180 | 2811540→3293172 |
| Paire sûre | 24 aller | 1000000→1000000 | 371→371 | 5339568→5339568 |
| Paire sûre | 24 retour | 1000000→1000000 | 198→198 | 5230200→5230200 |

![Variation scratch du triangle](triangle-packing-scratch.png)

![Variation scratch du plancher de paire](pair-objective-scratch.png)

Axes communs par essai, variation mesurée en octets ; rouge = hausse refusée,
vert = baisse/égalité. Même Linux x86_64, Clang22 Release, CPU, scènes/quotas.
Images inspectées. Aucun résultat de timing ne valide ces expériences.

Le premier harness utilisait Python sum plutôt que le pli canonique séquentiel :
assertion réparée avant l’exécution numérique. La reliaison après revue avait
une variable de boucle écrasée par le producteur réutilisé ; objet triangle
terminé conservé puis reprise paire seule, sans rejouer les captures Studio.
Refus et reprises sont conservés ; rien n’est présenté comme une validation de
l’essai initial qui gardait une borne brute incorrecte.

Prochaine action : enrichir le certificat de paire avec des minima composante
par composante issus du kernel d’exclusion/horloge existant, puis qualifier une
borne canonique monotone dans le nœud complet. Ne pas recombiner les bornes
**globales** par somme ; partager les oracles, préserver work/scratch et rejouer
les six contre-exemples avant Studio. Un scalaire de paire seul ne fournit pas
ces minima, une majoration d’heuristique ne corrige pas le contrat. La production
n’est pas corrigée dans ce lot ; PLAN-001/ARCH-001/REG-002 restent ouverts.

Sources mathématiques/hypothèses dans le
[contrat de valeur antérieur](../cbs-fractional-triangle-values-20261005/README.md),
parcours dans le [lot intégré](../cbs-disjoint-group-traversal-20261005/README.md).
Les producteurs et captures sont dans l’archive avec leurs références, scopes
et compilations. Le rejeu accepté des anciens contrats reste
`python tools/test/development.py --scope cbs-bounds --build build/Linux/clang-dev`.
Ce lot ne revendique aucun nouveau passage de ce scope sur les corrections.

`evidence.zip` : **249 entrées /1598330 octets**,
SHA-256 `0a89ec44780b7c2f68dd39072bf126a772f1d4eaa65a8a1615a4b33b681923aa` ; CRC, hashes et contenu relus.
