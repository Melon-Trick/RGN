# CBS : objectif canonique certifié

PLAN-001 / ARCH-001 / REG-002, **5 octobre 2026**, référence `ee6e42c5`.
Les six dépassements numériques sont corrigés dans la composition du moteur.
Le domaine physique inspecte toute son horloge puis fournit une preuve dyadique
explicite au matching exact. Les autres objectifs utilisent l'encadrement
conservateur ; le certificat de deux termes est consommé directement quand
il couvre l'objectif entier. Aucun seuil, quota ou tolérance de coupe modifié.

## Cinq catégories

1. **Admissibilité numérique** : deux substitutions, chacune 6 720 cas et
   31 248 comparaisons avec des objectifs de feuilles indépendants. Les six
   contre-exemples reproduisent encore la référence et passent après correction.
   12 240 admissions vérifiées par fractions rationnelles, y compris mantisse
   exacte avec exposant débordant, lattice trop fine, sous-normaux et plafonds
   de ticks. Helper technique lié sans navigation : 847 cas / 3 388 contrôles
   rationnels ; fast-math refusé à la compilation, aucun exécutable périmé lancé.
2. **Contrats, charges et ownership** : 405 domaines temporels, deux
   substitutions, 11 664 préfixes budget/cancel ; horloges négatives/positives,
   échelles, alternatives, repos final, début commun et precision mixte.
   Arrivée physique réelle et somme canonique vérifiées dans les domaines
   certifiés. Matching générique : chacune 1 722 préfixes, 48 transitions
   d'oracle, 48 limites PMR, 576 refus numériques avant scratch/rappel.
   Aucun byte PMR vivant après retour/refus. Les 576 petites traces et
   1 728 traces du matching historique exact sont conservées ; la régression
   d'overlap garde pair=4, max global=3, optimum=5, somme interdite=6.
3. **Consommateurs et plateformes** : CBS **11/11**, corpus élargi/Recast
   **18/18**, coordination **35/35**, suite Gradle nativeTest/Javadoc/publication.
   Nouveaux contrats et les 6 720 cas passent aussi GCC13/Windows x86_64 O2.
   Le dernier rejeu CBS inclut la séparation finale de la fixture temporelle ;
   Recast/coordination/Java précèdent seulement cette extraction de test,
   bibliothèque native identique par SHA. Aucun ABI public ni logique Java ajouté.
4. **Studio et performance** : dix scènes, quatre originaux puis six variantes,
   tous champs non temporels exacts : physique, arrivées, routes, objectif,
   travail, états et scratch. Deux12 arrivent ; huit24 refusent au quota.
   Vingt benchmarks reliés à la référence retenue et au candidat : 19 binaires
   identiques, navigation-engine seul diffère. Son contrat absolu puis huit
   rounds référence/candidat/contrôle passent. Médianes du processus
   **37,585 / 36,115 / 36,506 ms**. Même objet de driver pour les huit catalogues
   2/16/64/128, deux sens et quotas : 41 métriques exactes, timing contrôlé
   natif **455,293 / 456,034 / 455,735 ms**, processus **561,898 / 558,117 /
   561,037 ms**. Aucune amélioration de vitesse revendiquée ; streaming et ses
   anciens refus/inconclusifs sont conservés par identité, sans nouveau run.
5. **Architecture et conventions** : trois unités Clang-tidy strictes passent.
   Inspection dyadique et arrondis techniques dans framework/math ; admission
   temporelle sous contrat distinct, famille exacte/conservatrice dans leurs
   fichiers, composition centrale et parcours unique sous contrats existants.
   Cognition : inspect3, preuve7, admission17, plancher3, somme6, dispatch1,
   fixtures nouvelles≤17 après verify27→15 et préparation2. Preview11 conservé.
   Anciens verify51/equivalence22/constrainedPairBounds22 restent visibles,
   hors certification SRP globale. Refus initiaux ODR, import et égalité de la
   fixture entière sont retenus. Imports Java, identités RGN, IDE et diff passent.
   Aucun dossier/package possédé devenu vide ; checkout principal seul dans IDE.

## Preuve et choix de composition

Pour la lattice `g = 2^e`, l'inspection établit les indices entiers de tous les
timestamps et de `q`. Si `M` est leur maximum absolu et `D` le plafond de ticks,
chaque arrivée écoulée est bornée par `B = 2M + Dq`. Le certificat exige
`n B/g ≤ min(2^53−1, floor(DBL_MAX/g))`, via divisions entières avant produit.
Chaque produit de tick, décalage, différence, paire et somme de composantes
non négatives reste donc représentable exactement. Les remplacements disjoints
conservent cette borne et la composition canonique. Le certificat est emprunté
au même catalogue/clock/window ; il ne certifie pas un callback de coût arbitraire.

Sans cette preuve, le gain réel est arrondi vers le bas et l'objectif complet
est encadré avec `gamma_(n−1)`, puis comparé au minimum unaire canonique sûr.
Une borne absolue n'est jamais additionnée à une autre borne globale. À deux
termes, l'objectif entier est précisément le certificat de paire et sa valeur
est utilisée sans reconstruction depuis la différence.
L'ordre d'addition et le mode d'arrondi affectent les résultats IEEE, comme
décrit dans le [document primaire NVIDIA](https://docs.nvidia.com/cuda/archive/12.2.0/floating-point/index.html#operations-and-accuracy).
La preuve de capacité ci-dessus est dérivée ici et vérifiée par les oracles
rationnels retenus ; cette consultation ne qualifie pas le backend GPU.

Les enveloppes de routes restent un service privé qualifié, **hors moteur**.
La preuve exacte + encadrement réalise la correction canonique sans faire
repayer leur couverture complète ni grossir les slots64. Leur raccordement
cesse d'être un préalable à la correction numérique ; toute utilisation pour
renforcer la relaxation devra démontrer ressources, budgets et couverture.

## Limites et suite

Coûts finis non négatifs, minima unaires des descendants, certificats de paire
admissibles, snapshot et mode numérique inchangés pendant la requête ; binary64
nearest et sous-normaux graduels. Unsupported est invalidRequest, jamais noPath.
Overflow conserve budgetExceeded. Les campagnes finies ne prouvent pas une
progression universelle. Huit24, foules Ground, corps/domaines mixtes, ressources
transversales, GPU et autres plateformes restent ouverts.
Renforcer ensuite la relaxation des grands catalogues sous ces contrats,
avec les mêmes gardes Studio et une comparaison contrôlée avant intégration.

![Défauts corrigés et travail Studio conservé](objective-guards.png)
Rouge référence, vert correction. Gauche : dépassement positif de la feuille
en voisins flottants (la sous-estimation n'est pas représentée). Droite :
contrôles au même quota ; les deux24 montrés restent refusés.
[Résumé](summary.json), [gardes](guards.json), [manifest](manifest.json),
[sources, commandes, sorties et refus](evidence.zip).
Archive : 11,192,967 octets, SHA-256 `b388758ebc25711bcf1ae60d82b7f5511f0997476c1e06eae4863813754b8616`.
Restaurer les sources finales archivées dans un arbre isolé et les entrées du
laboratoire indiquées par les commandes ; les producteurs sont des outils
de cette campagne, pas de nouveaux entry points publics.
