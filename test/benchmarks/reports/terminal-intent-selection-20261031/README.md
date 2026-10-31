# Choisir le terminal avant le fit ordinaire

Parent `a977a06a`, qualification ciblée du31 octobre2026, ARCH-001/KIN-001.

## Défaut et contrat

Le consommateur physique privé attendait un fit ordinaire réussi avant de
choisir son protocole terminal. Il préparait donc un corps inutilisé avant une
séquence d’arrêt qui possède déjà sa recherche et son certificat complets.
Une autre stratégie ne pouvait pas être choisie à la frontière de l’intention.

`prepareDrivenStep`, dans l’owner natif existant, sépare maintenant cette décision
du fit : après validation de la requête et préparation de l’intention native,
un sélecteur privé peut choisir le corps ordinaire, différer sa préparation ou
signaler une capacité indisponible. Aucun modèle appelé avant cette décision.
Le chemin SDK `driveMovementStep` fournit un sélecteur nul et conserve son corps,
ses contrôles, ses refus et sa publication. Aucune API/ABI publique, configuration,
mode SDK ou famille d’algorithmes ajoutée ; aucun nouveau fichier de production.

Le sélecteur est emprunté pour cet appel sérialisé, sans mutation/réentrée de la
source ou du contrôleur. Exception originale propagée, origine effacée avant
travail, suivi provisoire restauré sur différé/refus/exception. Le résultat
différé contient l’intention géométrique, aucun candidat physique ni permission.
Son propriétaire doit préparer, certifier et admettre son alternative sous le
même contexte de tentative. Une capacité indisponible reste un refus typé ;
elle ne déclenche aucune stratégie de remplacement.

Le consommateur Ground privé sélectionne le protocole terminal existant depuis
`reachedPathEnd` de l’intention native. Il ne recopie pas les règles de préfixe,
de boucle ou de courbe. L’ancien choix après fit est supprimé. La séquence entière
garde les mêmes limites de dynamique, support, but résolu, repos et temps restant.
Un refus terminal reste définitif ; aucune relance du fit ordinaire.

## Composition

Intent et proposition géométrique restent chez le contrôleur ; le sélecteur
choisit seulement la stratégie de préparation. Le driver ou le protocole terminal
produit le candidat physique et son certificat. L’admission extérieure conserve
read-set, permission et checkpoint. World reste l’unique autorité d’application
et d’acquittement. Aucun World ni état de solveur dans le noyau natif stateless.

Le choix ajoute au plus un callback et O(1) valeurs locales, sans allocation ou
état retenu. Les parcours géométriques, recherche, oracles, coûts des callbacks,
backend et réclamation gardent leurs contrats et leurs budgets. Différer ne
rembourse aucun crédit. Les fits supprimés réduisent un travail auparavant
inutilisé ; aucune amélioration asymptotique ou gain CPU n’est revendiqué.

## Validation retenue

- Rouge Windows/Linux avec l’ancien noyau : la fixture terminale constate le
  fit ordinaire préalable dans sa trace. Les deux échecs sont conservés.
- Quatre seuls contrats par OS passent : `driven-motion`, `driven-motion-api`,
  `movement-controller`, `lab-physics-branch`. Les trois sorties ordinaires sont
  identiques au parent ; sortie Lab identique hors bloc terminal renforcé.
- Quinze variantes nouvelles par OS, trois échelles/cinq catégories : corps
  ordinaire identique, différé, exception, capacité indisponible, requête invalide.
  Une sélection au plus, zéro modèle sur les quatre derniers cas ; contrôle de
  l’origine, du suivi restauré et de l’absence d’application World.
- Soixante variantes terminales existantes renforcées : aucun fit ordinaire avant
  sélection. Les24 refus d’horizon,12 repos déjà observés et24 arrêts physiques
  bornés restent vérifiés. L’ancien parcours sans protocole terminal reste refusé.
- Quatre unités C++ passent strict et cognitif au seuil25 inchangé. Les premiers
  refus d’includes directs/special members et leur correction restent archivés.
  Le garde réel de taille CMake passe pour le seul source natif modifié.

## Parcours physiques et export

Les48 situations par OS gardent exactement leurs réussites/refus, nombres
d’updates et octets déclarés :17 allers et11 allers-retours. Les onze parcours
complets de chaque OS ont exactement les mêmes positions/vitesses observées à
chaque frame que le parent, avec452–460 crédits de travail économisés par
aller-retour. Sur les48 situations :6 880 crédits Windows/7 192 Linux économisés.
Ce sont des crédits de travail physique, pas une mesure CPU.

Le nouveau fait `ground_journey_terminal_source` conserve l’observation réelle
à la frontière de stratégie. L’ancien lecteur refuse le nouveau parcours avec
une frame manquante ; le lecteur adapté relie cette observation aux applications
acquittées, sans inventer une ligne de fit. Il lit aussi les anciens exports.
Les CSV changent aux frontières de stratégie et dans leurs compteurs de travail ;
ils ne sont pas annoncés identiques. Les60 alias de CSV antérieurs sont vérifiés.

![Frames physiques et bilan conservés](journeys.png)

Figure issue des seules observations natives et inspectée. Couleurs par échelle,
positions/vitesses normalisées par celle-ci ; mêmes axes en frames physiques.
Les barres confirment le bilan conservé, sans nouvelle arrivée ni tracé prédit.

## Limites et suite

Les trois refus plats examinés surviennent loin du but : ce correctif de
composition ne les résout pas. Restent26 refus de commande, sept de support,
deux plafonds de retour et deux certificats terminaux refusés par OS. Continuer
l’isolation de ces causes non terminales depuis leur source fermée, notamment
la faisabilité couplée du fitter et les deux coins retenus, sans exception de
scène ni hausse de budget. Aucun Java/Studio/Recast ou benchmark global relancé
pour cette frontière privée ; leurs anciennes preuves gardent leur portée datée.

Compteur128/222 et11 tickets inchangés. `qualification.json` décrit les résultats,
`archive.json` authentifie les sources/commandes/logs et `storage.json` la rétention.
Scratch borné32 Mio, builds existants réutilisés, aucune copie SDK.
