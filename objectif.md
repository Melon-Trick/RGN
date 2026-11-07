# Objectif RGN

Conduire la refonte du [cahier des charges](cahier_des_charges.md), selon
[l'organisation](docs/architecture.md) et les [contrats de navigation](docs/navigation.md),
avec un noyau unifié et des tranches qualifiées. [Backlog global](remaining.md).
L'objectif Codex demeure actif jusqu'à sa réalisation complète.

## Tâche courante — T82 — Suivre un guide mixte sans déplacer ses ports

### Contexte et exigences

U18, U19, U21 et U24 demandent un moteur commun aux domaines et
des stratégies composables sélectionnées par profil. Le
[lissage T81](docs/studio.md#studio-mixed-smoothing) protège les ports
d'un guide individuel sol–vol–sol. Le
[suivi physique](docs/kernel.md#steering-guide-junctions) ajuste déjà
certaines jonctions de guides homogènes sous une autorité observée.
Le suivi actif reste désactivé en mode mixte.

### P01 — Borner le suivi au tronçon et à son état de sortie

Composer la préférence de suivi avec la séquence préparée et le
même propriétaire d'exécution. Partager l'identification des
ports avec le lissage, sur la révision effectivement admise.
Le profil autorise les modèles ajustables. Les jonctions de
transfert fixent l'état complet et bornent l'anticipation.
Le noyau prépare à nouveau les deux phases concernées par une
vitesse proposée et conserve le guide préparé pour les jonctions
protégées. La validation physique et les reçus restent obligatoires.

Un suivi séparé par domaine imposerait de transférer l'autorité.
Une anticipation libre pourrait choisir une vitesse dirigée au-delà
d'une réception obligatoire. Une préférence commune sous contraintes
conserve la continuité aux ports, avec un horizon et des crédits
explicitement bornés. Cette tranche couvre le trajet individuel du
simulateur de forces, puis laisse la coordination et la reprise
automatique mixtes à leurs propres qualifications.
[Reynolds, séparation du suivi et de la locomotion](https://www.red3d.com/cwr/steer/gdc99/) ·
[Pivtoraiko et al., raccords d'état réalisables](https://rpal.cs.cornell.edu/docs/PivEtal_JFR_2009.pdf) ·
[LaValle, validation des mouvements](https://lavalle.pl/planning/ch5.pdf)

### P02 — Partager les permissions de jonction

Studio repère les phases du modèle de transfert avec le même balayage
pour le lissage et le suivi. Le suivi recalcule les indices sur la
révision finale, car une passe de lissage peut modifier le nombre de
phases précédant un port. Les deux appels consomment le crédit courant.
La préférence et ses essais restent dans la politique native qui borne
l'anticipation et vérifie les deux phases adjacentes. Réutiliser les
indices du guide avant lissage pourrait déplacer la barrière. Retenir un
second guide pour le suivi dupliquerait la séquence et sa provenance.
Les trois sources de P01 distinguent préférence, état de raccord et
validation de la trajectoire. La reprise automatique reste désactivée
pour ce mode, y compris le raccord de suivi après déviation.

### P03 — Réutiliser la configuration résolue du profil

Le premier essai a montré que le constructeur de source avancée
recréait une configuration sans fournir les ressources nécessaires
au suivi. Les sources jointes ont déjà résolu leurs modèles. Elles
transmettent une copie de la configuration qui omet cette sélection
et sa politique de surcharge. La provenance navigation et la table
immuable des poids sont partagées. Résoudre à nouveau les poids
allouerait une seconde table et ferait perdre la provenance du profil.
Accepter implicitement deux propriétaires de la sélection rendrait
ambiguë la validation des modèles. Le builder conserve son contrôle
des sources avancées.
[Parnas, responsabilités de modules](https://prl.khoury.northeastern.edu/img/p-tr-1971.pdf) ·
[C++, propriété partagée](https://eel.is/c++draft/util.smartptr.shared) ·
[Pivtoraiko et al., transitions portées par la source](https://rpal.cs.cornell.edu/docs/PivEtal_JFR_2009.pdf)

### Critères de fin

1. Observer une préférence qui change une vitesse sur un tronçon
   autorisé, avec ou sans une chaîne de lissage déjà admise.
2. Observer les deux ports, les reçus et la destination sous une
   seule autorité, avec des vitesses et appuis imposés aux raccords.
3. Vérifier les refus de permission et de faisabilité sous crédits
   bornés, ainsi que l'invalidation d'une préparation par édition.
4. Rejouer les catégories mixtes et de suivi directement concernées
   sur Windows et Linux x64.

### Validation

Le détour adapte neuf jonctions aériennes sur quatorze phases avec
et sans lissage. Les deux ports et l'arrivée sont observés sous la
même autorité, en 26 secondes simulées. Le profil refuse le transfert,
la politique refuse avant commande sous quota nul, et une limite de
coût entraîne un arrêt reçu après décollage. La publication retire
le guide et sa politique. Les 28 tests Studio passent sous Windows
et Linux x64. Les quatre nouveaux cas passent aussi sous ASan et
UBSan Linux. Les dix régressions natives passent sur les deux
plateformes. Le banc de composition Ground est réaligné sur le
bas du corps pour fournir ses ancrages intermédiaires.

### Prochaine action

Archiver la qualification, puis passer à la reprise mixte après
déviation.
