# Capture partagée d’un contrôleur admis

17 octobre 2026. Optimisation locale de `snapshotMotionController`, à partir du
SDK `f760ad9a`. Aucun nouveau mode, réglage, quota, identité publique ou ABI.

## Cause et contrat

Chaque capture rappelait `setMotionPlan` : le follower validait tous les points
et recalculait la longueur compensée, puis était immédiatement remplacé par
le follower de la source. Ce parcours n’apportait aucun nouvel état utile.

Le contrat existant impose une géométrie immuable à travers chaque alias.
`setMotionPlan` a déjà admis le chemin et retiré la trajectoire autonome et le
chemin possédé du follower. La capture partage maintenant le plan et copie les
états de suivi, curseur, destination finale, progression et freinage. Identifiants
d’action/domaine et état mutable restent indépendants. Les gardes de validité,
segment continu unique et absence de départ d’action sont conservées.

Avec **P points** et **I identifiants de domaine/action**, temps **O(1+P+I) →
O(1+I)** ; stockage privé **O(1+I)** inchangé, géométrie partagée. Le commentaire
près du code détaille ces variables, l’admission initiale, les allocations,
rollouts, callbacks et la destruction du dernier propriétaire. La capture
complète n’est pas déclarée O(1) lorsque I croît. Aucun contrôleur général ni
trajectoire autonome n’est rendu copiable.

## Témoins et consommateurs

Le test permanent interdit temporairement la lecture d’une page intérieure des
points pendant la capture, sans changer leur valeur. L’ancien SDK provoque une
faute de lecture sous GCC et Clang ; le candidat passe les douze variantes
(trois tailles, destination finale/intermédiaire, freinage actif/inactif).
La page est restaurée avant suivi/destruction. Les assertions vérifient le
partage de géométrie, les identifiants privés, l’état de progression, les commandes
suivantes et la survie après effacement de la source et du plan externe.

Les contrats complets historiques du contrôleur passent avec les deux
compilateurs. Windows : 58 CTests distincts, FFM/publication ; la dernière
correction du témoin est rejouée sur son CTest unique. Revue stricte ciblée
sur trois unités, complexité cognitive de 2 pour la capture et 16 pour la fixture ; anciennes
fonctions plus complexes inchangées ne constituent pas un audit global.
ASan/UBSan sont instrumentés sur l’unité de production changée et les fixtures,
avec les autres objets du SDK retenus non instrumentés : portée partielle.

La matrice archivée complète et quatre observations longues à 64 sont rejouées
contre le SDK de référence. Chaque champ hors chronométrages mesurés reste
identique, y compris configuration, ressources, trajectoires, événements,
terminaisons, refus et compteurs. Les neuf refus historiques et les échecs
des grandes observations ne deviennent pas des réussites.

## Mesures locales

Même admission initiale et 512 captures par processus, même objet de workload
et SDK gelés ; huit mesures, échauffement et contrôles de référence du framework
permanent. Les plafonds de 10 % / 5 ms ne changent pas. Les premières mesures longues
inconclusives sont conservées ; leur reprise isolée conserve les mêmes entrées,
réglages, nombre de tours et contrôles.

| Points | Référence (ms) | Candidat (ms) | Portée |
| ---: | ---: | ---: | --- |
| 128 | 5,208 | 4,622 | Non-régression ; écart sous l’allocation de jitter |
| 8 192 | 44,056 | 4,081 | Reprise isolée, contrôle stable |
| 131 072 | 726,379 | 14,408 | Reprise isolée, contrôle stable |

Ces temps comprennent le démarrage et l’admission O(P) initiale. Ils ne donnent
pas le coût isolé d’un appel ni une accélération universelle de navigation.
Les 21 anciens contrats et comparatifs gardent leurs workloads et seuils ;
les profils du vrai 64 attribuent les coûts, sans établir à eux seuls un gain CPU.

Le garde absolu des benchmarks reste refusé : **20/21** plafonds passent.
Streaming dépasse 320 ms sur les 32 requêtes historiques : 434,432 ms au premier
essai ; référence 529,212 ms, candidat 538,998 ms, contrôle 413,652 ms lors de
l’isolement. Les deux exécutables streaming sont identiques octet par octet,
avec la même géométrie générée de 250 000 triangles et le même workload protégé.
Ce refus n’est pas attribuable à un changement de ces instructions ; sa cause
temporelle n’est pas entièrement établie. Aucun seuil relevé ni succès ajouté.
REG-002 et le garde global restent ouverts, distincts du gain local de capture.

Le profil candidat est nouveau ; la référence valide du SDK `f760ad9a` est
réutilisée par identité, sans refaire une capture inchangée. Les deux profils
gardent zéro symbole inconnu et aucune perte signalée ; le candidat conserve
chaque champ hors chronométrage de son exécution ordinaire. Échantillonnage
499 Hz, DWARF 65528, tampon 4096 pages, processus d’observation WSL root ; aucune
modification d’un réglage système global.

| Attribution inclusive | Référence | Candidat |
| --- | ---: | ---: |
| Capture du contrôleur | 5,91 % | 0,85 % |
| Commande de détour | 37,61 % | 31,17 % |
| Prévision d’un acteur | 18,49 % | 22,48 % |

Les pourcentages ont chacun leur total échantillonné ; ils ne s’additionnent
pas entre appels imbriqués et ne donnent pas un facteur d’accélération global.

## Architecture et limites

Implémentation dans le propriétaire de la capture, derrière le même contrat
public ; consommateurs inchangés. Aucun nouveau port inutilisé, mécanisme de
recherche recopié ou algorithme transporté dans Java/Studio. Le contrôle de
collision, l’oracle de support et les budgets partagés restent propriétaires
de leur admission. Le coût total de leurs prévisions ne devient pas constant.

La guidance spatiale des accès occupés et les dépendances de parking restent
la prochaine action comportementale. PLAN-001/ARCH-001/REG-002 restent partiels,
sans nouvelle qualification globale, GUI ou physique d’un hôte externe.

## Preuves

[Qualification structurée](qualification.json), [archive vérifiée](evidence.tar.xz),
[index SHA256 membre par membre](evidence-index.json). Sources et producteurs,
commandes, contrôles initiaux inconclusifs et résultats finaux sont conservés.

![Mesures locales avec contrôles stables](capture-timing.png)

Avant/après pour chaque taille ; temps du processus entier, échelle logarithmique.

![Observations natives conservées](terminals.png)

Même échelle et même horizon ; vert : arrivée sans alerte ; orange : ni arrivée ni alerte ; rouge : alerte
conservée. Le compteur « au repos » provient des observations terminales et inclut
aussi les terminaisons tardives après alerte.

[Flamme de référence interactive](reference-flamegraph.svg),
[flamme du candidat interactive](candidate-flamegraph.svg).

![Profil candidat natif](candidate-flamegraph.png)

Comparatifs contrôlés qualifiés individuellement :**21/21**. Les
contrôles initialement inconclusifs et leur unique reprise isolée gardent leurs
rapports distincts ; un résultat inconclusif restant ne serait pas un passage.
