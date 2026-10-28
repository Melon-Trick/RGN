# Vitesse représentable dans une intersection mince

KIN-001 / ARCH-001 / REG-002, 28 octobre 2026. Correctif du certificat numérique
partagé, découvert dans la reprise après un saut Ground généré. Aucun réglage
public, défaut, horizon, mode ou ABI modifié ; aucun fichier de production ajouté.

## 1. Cause et composition

Le contrôleur seul reproduit le refus : la cible géométrique est valide, mais
les réparations de vitesse échouent. L'intersection réelle vitesse/jerk a une
épaisseur d'environ 3,75 × 10⁻⁹. La décroissance radiale de l'accélération place
la grille plusieurs ULPs à côté d'un point représentable admissible.

Après l'échec de toutes les voies existantes, une proposition utilise le point
de norme minimale de la sphère de jerk, avec son centre calculé en double.
La grille couplée et le certificat strict existants restent les seuls juges.
Le prédicat sur vitesse, dérivées binaire32 réelles et continuation est inchangé.
Un témoin indépendant conserve une vitesse dont l'accélération peut atteindre
zéro au pas suivant sous le même jerk : l'ancien refus ne prouve pas l'impossibilité.

Intent : observation/limites demandées. Candidate : calcul pur et grille privée.
Certificate : prédicat cinématique inchangé. Admission et ExecutionAuthority :
propriétaires existants du contrôleur/Engine ; aucune publication ou autorité
dans le helper. Pas de remboursement de travail, retry ou arrêt instantané.

## 2. Régression directe

La nouvelle régression échoue avant correction dès sa première variante, après
vérification du témoin indépendant. Après correction : **108 continuations de
64 pas**, échelles spatiales/cadences/axes/signes et préférences variées. Les
vitesses et dérivées exportées respectent les bornes sans epsilon ajouté.
Les 180 comparaisons terminales, 216 anciennes continuations et le contrat de
grille à 729 candidats restent passants.

La construction supplémentaire coûte O(1), puis au plus une grille de 729
certificats purs : O(E²) travail/O(E) pile, E=4 existant ; aucune allocation ou
rétention supplémentaire. Le plafond du projecteur et l'étendue de grille ne
changent pas. **Le travail arithmétique maximal augmente** sur une ancienne
voie de refus ; aucun gain asymptotique ou CPU n'est revendiqué. Ces coûts et
les garanties préservées sont commentés aux implémentations.

## 3. Parcours et consommateurs directs

**24 sauts Ground générés complets par OS**, sur trois échelles, deux translations,
deux orientations et deux sens, avec corps de rayon positif. L'hôte de fixture
échantillonne la courbe native depuis sa pose réelle, puis résout explicitement
l'impact et rapporte le support. Le départ est choisi à l'ancre pour ce nouvel
agent ; aucune relocalisation implicite d'un corps existant.

Les 24 refus sans support, 24 supports inconnus, 24 mauvais atterrissages et
24 annulations restent vérifiés. Polling et acquittements périmés ne consomment
pas l'exécution. L'Engine ne dépense pas un second mouvement au tick d'acquittement.
Après transfert, les commandes correspondent au contrôleur isolé ; l'Engine
garde sa propre porte de repos complet. Arrivée vérifiée à l'ancre finale et
au rayon configuré, avec vitesse/accélération nulles.

Huit contrats distincts sont qualifiés par OS : noyau, sauts générés, quatre
familles de look-ahead, liens locaux et Recast Dungeon physique initial/édité
dans les deux sens. Linux passe les huit ensemble ; Windows conserve les sept
autres passages, puis le rejeu ciblé de la fixture finale. Le dernier contrôle
Ground/actions passe 2/2 par OS sans reconstruire le SDK. Les refus de fixtures
intermédiaires restent archivés. Le [témoin de couture corrigé séparément](../provider-seam-control-20261028/README.md)
remplace une attente de pleine vitesse déjà fausse dans l'ancien noyau.

## 4. Conservation, mémoire et profil

Les **1 808 commandes historiques / 16 272 champs flottants** sont identiques
bit à bit avant/après et entre les deux OS : trace de 65 088 octets conservée.
Les SDK contiennent 429 membres par OS ; seuls contrôleur et deux stratégies
d'arrêt changent, aucun membre ajouté/retiré. Schéma et ABI publics restent intacts.
Les revues strictes/cognitives du périmètre passent ; les diagnostics initiaux
32 et 39 sont conservés, sans prétendre à une qualification cognitive globale.

Huit triplets contrôlés de l'ancien workload numérique passent sous les seuils
conservés, médianes **9,901 / 9,574 ms** ; aucun gain significatif revendiqué.
Memcheck : 330 allocations/libérations, 80 448 octets cumulés, zéro retenu,
zéro erreur. Callgrind : **141 358 170 instructions**, annotation inspectée ;
le projecteur représente environ 45 % inclusifs de ce workload étendu.
Le profil inclut les nouveaux cas difficiles et ne compare pas leur coût au refus ancien.

## 5. Preuves et limites

![Résultats des sorties natives ciblées](qualification.png)

`verify.py --check-source` vérifie les sources sélectionnées et les reçus ; sans
l'option, la preuve reste datée. Sources, commandes, erreurs initiales, sorties,
trace et profil sont dans `evidence.zip`. Les scopes permanents `velocity-envelope`,
`ground-actions`, `controller-lookahead` et `ground-motion-corpus` composent ce
périmètre ; aucune campagne Java/Studio/GPU implicite. `storage.json` décrit le
retrait des artefacts clos, en gardant les builds configurés et le patch Java en attente.

La grille reste bornée : elle peut refuser d'autres observations malgré une
intersection réelle. Ce lot ne certifie ni une physique hôte arbitraire, ni un
oracle balistique complet, ni les sauts générés jusqu'à C/Java. Les fixtures
utilisent un monde ouvert au-dessus de deux plateformes et des contacts simulés.
Ces limites et les autres corps/actions/mutations restent sous KIN-001/ARCH-001.
`remaining` reste **126/222 cochés, 96 ouverts**, 11 tickets actifs.
