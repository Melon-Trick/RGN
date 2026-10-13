# CBS : protéger les arrondis et rejeter une optimisation sans gain CPU

13 octobre 2026 · PLAN-001 / ARCH-001 · référence `e5a9e7f6`.

Le noyau de production reste inchangé. L'essai supprimant les appels inutiles
à `nextafter` sur les écarts non positifs et les termes nuls est rejeté : moins
d'appels, mais aucun gain CPU établi. Seuls les oracles de compatibilité sont
intégrés dans le test existant ; aucune stratégie, option, allocation ou source
de production ajoutée. Les sources du prototype sont dans l'evidence privée.

## Cinq catégories vérifiées

1. **Valeurs et géométrie** : 200 112 écarts comparés bit à bit à la formule
   historique dans les quatre modes FENV, avec axes nuls, zéros signés,
   non-finis et boîtes binary32 variées dans les deux sens. Les 150 000 modèles
   indépendants de distance entre segments, 35 937 contacts/identités,
   18 variantes transformées et douze extrêmes restent conservés.
2. **Plateformes et fautes** : GCC13/Clang22 UBSan passent pour référence et
   prototype final. Supprimer l'abaissement d'une somme positive après un axe
   nul échoue sur les deux compilateurs. Le garde de coût privé échoue avant
   (neuf appels pour le recouvrement), passe après (zéro). Le premier essai
   Windows échoue sur les flags malgré les mêmes bits ; les refus sont gardés.
3. **Cartes et ressources** : trois originaux comparés avec/sans instrumentation,
   tous leurs champs hors temps identiques. Huit grands exacts rejoués avec
   les mêmes champs hors temps : huit `budgetExceeded` au million, zéro pas.
   Les quotas restent 1M/4096/64Mio, aucune arrivée nouvelle certifiée.
4. **CPU et profils** : un échauffement et huit triplets selon la politique
   native commune, CPU0, 256 previews à caches recréés et mêmes routes préparées.
   Médianes 29,14154 → 29,41994 ms, contrôle 30,13951 ms ; non-régression conforme,
   aucun gain de temps établi. Les pointes 39,44/48,85 ms sont conservées.
   Captures perf réelles 199Hz/DWARF32K séparées des timings, parents/feuilles
   CBS inconnus à 0 %. Labels décodés, poids conservés, originaux archivés.
5. **Livraison** : contrats CBS 21/21 sur le noyau restauré, reconstruction
   vérifiée après remise à jour de l'horodatage du header (la copie seule
   permettait à Ninja de conserver l'objet du prototype). Payload 72 octets,
   aucune allocation nouvelle ; frontières, IDE, baseline numérique164 et diff
   contrôlés. Production C++/C/Java/Studio inchangée ; les autres campagnes du
   [lot précédent](../cbs-pass-clear-reuse-20261013/README.md) restent des preuves
   datées de leur propre périmètre, pas une nouvelle qualification globale.

## Appels supprimés dans le prototype rejeté

| Aperçu, zéro pas | Appels avant → prototype | Réduction | Recherche inchangée |
| --- | ---: | ---: | --- |
| 24 mixte exact | 2 478 768 → 2 188 125 | 11,73 % | 1M contrôles,822 admissions |
| 24 retour/ordre borné1,25 | 2 991 340 → 2 623 802 | 12,29 % | 514 768 contrôles,199 admissions |
| 12 aller borné1,25 | 1 143 467 → 1 055 129 | 7,73 % | 125 154 contrôles,67 admissions |

![Comptages du prototype](calls.png)
![Toutes les observations temporelles](timing.png)

Orange = noyau conservé, bleu = prototype rejeté, violet = seconde référence.
La ligne pointillée est la limite de médiane de non-régression, pas un objectif
d'accélération. Le choix de rejet tient à l'absence de gain, pas à une violation
du seuil commun. Aucun seuil historique modifié, aucune observation écartée.

## Contre-exemple Windows et attribution

La sonde isolée MinGW/CRT Windows renvoie pour `nextafter(-0,+0)` les bits
9223372036854775809 et les flags48 dans les quatre modes. La formule d'écart
historique ramène cette valeur à +0 ; l'essai la supprimait et perdait les flags
(50→0 dans la formule complète en arrondi descendant). Le prototype corrigé
conserve cet appel, puis passe les oracles. Il reste rejeté pour le timing.
Ce constat décrit cette bibliothèque locale. Les flags font partie du contrôle,
`nextafter` pouvant signaler un underflow ou overflow selon le
[manuel GNU primaire](https://www.gnu.org/software/libc/manual/html_node/FP-Bit-Twiddling.html).

![Noyau conservé](reference-flamegraph.png)
![Prototype rejeté](candidate-flamegraph.png)

[SVG référence](reference-flamegraph.svg) · [SVG prototype](candidate-flamegraph.svg).
Largeur = CPU échantillonné dans chaque capture, profondeur = appels, couleur =
fonction. `__nextafter` :15,96→13,65 % de CPU propre ; `squaredGap` :7,07→11,20 %.
Les deux captures isolées (7,397/7,181 s CBS) attribuent le coût et ne prouvent
pas une accélération. Les pourcentages inclusifs ne s'additionnent pas.

Suite : attribuer les appels restants par site (écarts, seuils de rayon,
projections), puis chercher les calculs invariants réutilisables dans une
requête. Garder les mêmes bits, flags, charges et contrats ; mesurer avant
intégration. Polls finis et pages restent à auditer ensuite. Les huit grands
exacts et PLAN-001/ARCH-001 restent ouverts.

[Résumé](summary.json) · [Evidence complète](evidence.zip) ·
[Hashes/CRC/readback](manifest.json). Données perf brutes séparées dans
`perf-reference.zip` et `perf-candidate.zip`, chaque fichier inférieur à50Mio.
Le prototype ne laisse aucun code mort de production ni package vide.
L'erreur initiale de cast C dans le compteur privé est corrigée ; son log est
conservé, les mesures instrumentées utilisent les binaires reconstruits.
