# Objectif RGN

Conduire la refonte du [cahier des charges](cahier_des_charges.md), selon
[l'organisation](docs/architecture.md) et les [contrats de navigation](docs/navigation.md),
avec un noyau unifié et des tranches qualifiées. [Backlog global](remaining.md).
L'objectif Codex demeure actif jusqu'à sa réalisation complète.

## Tâche courante — T33 — Régler un refus pendant un passage régional coordonné

### Contexte et exigences

Le [pas régional commun](docs/studio.md#studio-regional-pair-step)
conserve le dernier état confirmé des deux corps si le prochain
pas est refusé. Dans ce cas, le conducteur expose l'échec avec
les autorités encore détenues. Le retrait au repos avant
transfert est qualifié. Le repli d'un voyageur déjà en mouvement
avec un pair protégé reste à raccorder. U02, U03, U07 et U08
demandent de conserver la cohérence du mouvement et de la
résidence jusqu'à un arrêt physique observé.

### P01 — Préparer un repli à partir du dernier état confirmé

Auditer le freinage sous forces du [groupe existant](docs/kernel.md#coordination-group)
et le [repli régional](docs/studio.md#studio-regional-force-handoff).
Composer la branche de freinage du voyageur avec le maintien
du pair et vérifier les deux trajectoires dans le monde courant
avant publication. Les commandes nominales refusées doivent
être réglées avant de sélectionner une interruption sous leurs
propriétaires. La protection et les fenêtres restent attachées
jusqu'aux reçus appropriés. Le repli se déroule sous une horloge
commune et exploite le même chemin de publication.

Évaluer la part de travail et de scratch qu'il faut rendre
disponible au repli avant d'admettre le mouvement. Une exhaustion
du nominal ne renouvelle aucun grant. Distinguer le repli
admissible du cas où la nouvelle observation ou la géométrie ne
permet aucune branche vérifiée. Dans ce dernier cas, le banc
conserve son état confirmé et expose le refus de repli avec
les autorités engagées. Écarter l'arrêt instantané du corps,
la continuation forcée du nominal et la libération des baux
sur un reçu inconnu. La tranche concerne une paire Volume et un
maintien fixe. Un changement du monde peut invalider toute
issue, même si l'admission précédente était correcte.
[Fraichard et Asama, états sans issue](https://emotion.inrialpes.fr/fraichard/publications/journals/04-rsjar-fraichard-asama.pdf) ·
[Fox, Burgard et Thrun, capacité de freinage](https://publications.ri.cmu.edu/the-dynamic-window-approach-to-collision-avoidance) ·
[Hönig et al., dépendances et état observé](https://www.amazon.science/publications/persistent-and-robust-execution-of-mapf-schedules-in-warehouses) ·
[Birrell et Nelson, réconciliation](https://www.cl.cam.ac.uk/teaching/0708/DigiCommI/birrell1984rpc.pdf)

### P02 — Régler le pas nominal avant d'engager le repli

Le noyau retient une commande en attente jusqu'à son reçu et
peut émettre la commande d'interruption suivante après un refus
confirmé. Le groupe publie deux refus explicites, chacun avec la
séquence et l'observation correspondantes. Il vérifie les deux
propriétaires et séquences avant toute écriture. Une répétition
relit le refus mis en cache. Un reçu déjà appliqué ou inconnu
ne peut être remplacé par un refus. Le groupe conserve poses,
horloges, versions physiques et permis.

Les deux crédits déjà prévus pour livrer les reçus d'avance
sont réservés avant les propositions. Sur refus de préparation,
ils servent à régler les deux commandes sans rappeler la
géométrie et même si le budget nominal est épuisé. Coût O(1)
pour une paire et deux reçus fixes, sans historique ni allocation.
Écarter un refus synthétique côté conducteur qui avancerait la
séquence du noyau seul, ainsi que le renvoi implicite du pas
après un échec. Le règlement est qualifié séparément du
freinage commun.
[Birrell et Nelson, identification de l'effet](https://www.cl.cam.ac.uk/teaching/0708/DigiCommI/birrell1984rpc.pdf) ·
[Herlihy et Wing, publication groupée](https://cs.brown.edu/~mph/HerlihyW90/p463-herlihy.pdf) ·
[Hönig et al., progression liée à l'état observé](https://www.amazon.science/publications/persistent-and-robust-execution-of-mapf-schedules-in-warehouses)

### P03 — Publier le freinage et le maintien sur le même intervalle

Le groupe réutilise le freinage analytique et la publication de
ses copies physiques. Il part des deux observations qui ont
réglé les refus, même si les temps locaux des phases diffèrent.
Le voyageur freine puis tient sa position et le pair garde son
état pendant le même intervalle, borné par les réglages hôtes et
l'échéance du permis. Le vérificateur commun contrôle les deux
traces avec la population complète au départ du repli, les
enveloppes conservatrices fournies par l'hôte et les marges du
permis actif. Le monde vérifie aussi chaque balayage et le repos.

Le groupe publie les états et les deux reçus seulement après
avoir préparé les deux corps. Le permis reste enregistré après
l'effet physique. Un reçu inconnu conserve le bail du voyageur
et empêche de publier une autre commande. Un refus de preuve
conserve les deux observations, les séquences et les protections.
Le banc suppose le même repère, une couverture de deux corps,
un voyageur en espace libre et un pair au repos. Une autre
dépendance active touchant la paire est refusée. La préparation
reste O(1) hors travail et scratch des vérificateurs.

Écarter le prolongement nominal quand son balayage est refusé
et l'arrêt instantané après une perte de preuve. La borne de
temps du repli reste explicite et le changement de révision de
la source exige une autre preuve. Le banc confirme le mouvement
sous forces avant le raccord du conducteur Studio.
[Fraichard et Asama, arrêt possible](https://www.tandfonline.com/doi/abs/10.1163/1568553042674662) ·
[Fox, Burgard et Thrun, admissibilité dynamique](https://rse-lab.cs.washington.edu/abstracts/colli-ieee.abstract.html) ·
[Hönig et al., dépendances physiques](https://www.amazon.science/publications/persistent-and-robust-execution-of-mapf-schedules-in-warehouses) ·
[Herlihy et Wing, publication commune](https://cs.brown.edu/~mph/HerlihyW90/p463-herlihy.pdf)

### P04 — Réserver le repli et régler le permis par les deux reçus

Partager le plafond physique du parcours entre le nominal et
le repli avant l'admission. Préserver un sous-grant fixe pour
les deux lectures de reçu, le parcours des deux slots et le
contrôle terminal. Le freinage réutilise l'arène de transaction
existante. La scène de développement peut épuiser le nominal
après le premier pas mobile et retarder le reçu du voyageur.

La publication groupée inscrit les deux séquences d'arrêt
dans le slot existant et interdit aux deux corps une nouvelle
publication. Le conducteur remet les deux reçus réels ensemble
quand ils sont connus. Le registre recoupe les observations
confirmées par les autorités, les caches des hôtes, leurs
séquences et la même heure. Le noyau ferme le permis sur un
arrêt appliqué sous cette autorité avant l'échéance. Le coût
est O(1) par paire et O(P) pour localiser le slot parmi P
entrées, sans historique ni seconde exécution physique.

Écarter une réserve créée après épuisement du nominal et une
libération lors de l'effet avant confirmation de la livraison.
Une erreur de repli garde les protections. Le repli qualifié
reste celui de la scène à deux corps en Volume et du pair
initialement au repos.
[Birrell et Nelson, réconciliation](https://www.cl.cam.ac.uk/teaching/0708/DigiCommI/birrell1984rpc.pdf) ·
[Herlihy et Wing, publication commune](https://cs.brown.edu/~mph/HerlihyW90/p463-herlihy.pdf) ·
[Hönig et al., dépendances d'exécution](https://www.amazon.science/publications/persistent-and-robust-execution-of-mapf-schedules-in-warehouses)

### Critères de fin

1. Un refus après le transfert et avec le voyageur en mouvement
   conduit à un arrêt et un maintien vérifiés, à temps commun.
2. Le reçu inconnu et le refus de repli conservent les autorités
   et leurs protections sans rejouer les commandes.
3. Les reçus d'arrêt confirment les états réels et libèrent les
   fenêtres. Les crédits de repli et le scratch sont mesurés.
4. Vérifier les régressions directes des transferts et du groupe,
   avec le repli observable dans le parcours Studio.

### Prochaine action

Qualifier le parcours intégré et les régressions ciblées.
Mesurer les crédits du repli et inspecter la fenêtre au reçu
inconnu, puis après règlement. Documenter les limites de la
paire et passer à la prochaine tâche.
