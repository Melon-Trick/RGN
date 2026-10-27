# Projection et prévisualisation ordonnées

Correctif KIN-001 / ARCH-001 / REG-002 sur `738d15bb`, 27 octobre 2026.
Une recherche géométrique globale dans une fenêtre couvrant une boucle pouvait
consommer son dernier segment dès la première observation proche du départ :
**6/16 arrivées prématurées**. Une cible de look-ahead revenant au même endroit
pouvait ensuite empêcher de parcourir le préfixe. Les deux causes sont corrigées
dans les propriétaires de suivi existants, sans modifier réglages, quotas ou ABI.

## Contrat et architecture

Le calendrier de lecture immuable fusionne la grille existante et les extrémités
des spans ajustés. La projection conserve le plus proche point de la première
branche strictement orientée vers l'avant ; elle ne recherche plus derrière le
curseur. Un minimum local de distance à un virage n'arrête pas cette recherche.
La prévisualisation utilise les tangentes natives : une cible revenant derrière
la direction courante, ou un long arc revenant dans le rayon waypoint choisi par
l'utilisateur, est borné à sa portion avant. Une cible ordinaire toujours orientée
vers l'avant garde sa portée, notamment dans les S. Le follower discret partage
le calcul d'orientation et arrête sa prévisualisation avant le retour.

Les helpers purs empruntent la courbe pendant l'appel : pas de cache, allocation,
callback ni publication. Pour Q intervalles de grille, S spans et A échantillons
d'arc, O((Q+S) log A) lectures et O(1) mémoire auxiliaire ; ceci ajoute des visites
topologiques, sans revendication d'optimisation asymptotique ou de gain CPU.
L'intention reste propriétaire de ses réglages ; le candidat géométrique reste
privé ; les certificats de support/dynamique, l'admission et l'autorité unique du
contrôleur/Engine conservent leurs frontières. L'acquittement d'action reste hôte.
Aucune nouvelle famille d'algorithmes, couche Engine ou hiérarchie n'est ajoutée.
L'ancien balayage global est remplacé, sans voie concurrente conservée.

## Cinq catégories de preuves

| Catégorie ciblée | Résultat retenu |
| --- | --- |
| Rouge / vert | Le test de départ échoue sur l'ancien SDK. La sonde d'origine passe de 6/16 à 0/16 arrivées prématurées sur les deux OS. |
| Variations et parcours | 512 départs par OS : quatre modes, quatre échelles, quatre portées, quatre rotations, deux translations, huit observations identiques. 100 parcours permanents par OS : 64 boucles exactes, 32 destinations proches et quatre prévisions avec horizon par défaut. Support retenu, rayon positif, vitesse/accélération/décélération/jerk et segments balayés vérifiés à chaque pas ; arrivée réelle au repos. |
| Consommateurs directs | Huit contrats par OS : path-following, movement-controller, steering-visibility, motion-route, provider-link-motion, volume-motion, engine-action-execution et ground-motion-corpus. Deux contrôles Windows finaux après formatage. Deux anciens parcours Undulating Linux avant/après édition restent à 4 641 pas, une action exécutée et acquittée chacun. |
| Revue et mémoire | Trois unités Clang strictes passent, sans désactivation de règles. Memcheck des 32 parcours proches : 1 826 allocations/libérations, zéro erreur/fuite. Sondes indépendantes : 16 départs, 64 parcours exacts et 32 proches par OS. |
| Coût et profil | Deux seuls benchmarks concernés, mêmes workloads, mêmes gardes absolus et huit triplets avec contrôle de référence. path-following : 81,590→81,796 ms sous 89,749 ms ; navigation-engine : 32,945→33,650 ms sous 37,945 ms. Métriques fonctionnelles/ressources vérifiées par le framework historique. Profil du même ELF candidat, 96 répétitions, cycles utilisateur à 499 Hz, DWARF 4 096 octets, zéro échantillon perdu. |

Les 96 parcours indépendants par OS utilisent un espace libre retenu et la
prévision désactivée ; ils complètent les 100 permanents, sans être une nouvelle
qualification de physique hôte. La matrice montre ces 64 parcours exacts.

![Observations natives et parcours complets](ordered-tracking.png)

Vert : aucun départ sauté dans la sonde ou quatre modes arrivés par cellule.
Rouge : arrivée prématurée observée. Axes identiques, portées réellement utilisées.

Le [flamegraphe interactif](flamegraph.svg) et son [rendu inspecté](flamegraph.png)
couvrent le consommateur navigation-engine, pas l'ensemble du moteur. Les piles
Release n'ont pas les informations de ligne complètes ; aucune attribution précise
à une ligne, amélioration CPU globale ou optimisation spéculative n'en est déduite.

## Essais rejetés et limites

Les essais qui bornaient au premier minimum local ou tronquaient systématiquement
les S sont rejetés : le corpus Ground direct refusait un replan. Les quatre
combinaisons ancien/nouveau contrôleur/follower, puis l'isolation projection/cible,
attribuent cette régression à la prévisualisation trop restrictive. Les patches,
sorties rouges et réparations de scripts restent archivés. Le premier contrôle
strict signalait un include `<utility>` manquant ; il est corrigé puis revalidé.
L'agrégation finale du script benchmark parcourait les clés d'un dictionnaire :
ses huit triplets déjà conservés sont vérifiés et agrégés après correction,
**sans nouvelle mesure**. Les anciens résultats inconclusifs ne sont pas réécrits.

Un essai brut `setTrajectory` initial signale 7/64 cas avec un booléen combinant
commande refusée et oracle d'enveloppe cinématique conservative. Il ne distingue
pas ces causes et ne constitue ni une qualification physique du candidat final,
ni une preuve de refus de sa commande native. Il reste conservé ; ne pas le
présenter comme un passage. Les parcours retenus ci-dessus contrôlent réellement
ce certificat, avec un propriétaire de support valide.

Le périmètre est fini : chemins réguliers ajustés, observation admissible et
suivi local ordonné. Une observation téléportée peut être ambiguë sans historique.
Cusps, transitions entre providers, mutations du monde et continuité physique
globale restent ouverts, comme KIN-001/ARCH-001/PLAN-001. Les croisements couverts
par les contrats existants ne démontrent pas tous les parcours perturbés possibles.
La ligne générale de `remaining` reste ouverte dans cette attente. Aucun test
Java/FFM/Studio, CBS ou benchmark sans rapport n'est relancé ou déclaré qualifié.

## Reproduction et rétention

`qualification.json` identifie les rapports autoritatifs, sources avant/après et
empreintes. `evidence.zip` conserve commandes, échecs, reçus, objets de comparaison,
ELF profilé et mesures. Les drivers n'extraient que les deux anciens propriétaires ;
ils réutilisent les SDK configurés, sans nouvelle copie du SDK ou du dépôt.
Les rapports WSL vivent sous `/tmp` puis sont copiés avant la fin du processus.
Après vérification de l'archive, les fichiers temporaires identiques sont retirés
et le reçu `cleanup.json` donne les octets logiques supprimés.
Le retrait vérifié porte sur 41 098 310 octets de scratch, conservés dans une
archive de 4 934 950 octets ; aucune contraction du VHD ou mesure RSS n'est déduite.

```text
python test/benchmarks/reports/ordered-trajectory-window-20261027/verify.py --check-source
```
