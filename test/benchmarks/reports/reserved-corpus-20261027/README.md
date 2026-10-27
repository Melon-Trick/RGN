# Refus réservés et préfixe de courbe — 27 octobre 2026

KIN-001/ARCH-001/REG-002, référence `7d1f1c83`. **Le problème reste ouvert.**
Le suivi d'un petit retour de courbe peut épuiser son budget avant toute nouvelle
réservation. Deux essais privés sont rejetés après régression de Dungeon ; aucun
algorithme expérimental n'est intégré. Seul le diagnostic du test est précisé :
une prévision épuisée ne doit pas être présentée comme une trajectoire faisable.
`remaining` reste à **126/222 validés, 96 ouverts**.

## 1. Requalification des consommateurs historiques

Les trois seuls contrats sélectionnés sont `ground-corpus.dungeon`,
`ground-corpus.undulating-walk` et `ground-corpus.undulating-links`.
Sur Windows et Linux : **Dungeon passe, les deux Undulating échouent**.
Le premier trajet réservé termine en 823 pas ; au retour, suivi indépendant et
replanification rendent tous deux `budgetExceeded` à 16 384 pas. Les deux tests
restent rouges après correction du message. Aucun timeout, plafond ou assertion
n'est assoupli ; les SDK sont identiques avant/après ce changement de diagnostic.

Une collecte diagnostique séparée conserve aussi les refus comme données :

| Entrée courante | Arrivées du helper | Refus initial | Budget épuisé | Total sélectionné |
| --- | ---: | ---: | ---: | ---: |
| Dungeon | 30 | 2 | 0 | 32 |
| Undulating marche | 12 | 18 | 2 | 32 |

La collecte des liens est interrompue après réduction de la cause, sans verdict
passant. Le processus de collecte peut retourner zéro en conservant des erreurs :
cela ne qualifie pas les arrivées manquantes. Les 32 essais géométriques Dungeon
sans chemin sont comptés séparément des 64 suivis sélectionnés.
Le relevé historique du 24 septembre reste **41/96, 20 refus initiaux et 35 routes
non exécutées**. Le maillage et ses centres ont évolué depuis : mêmes corpus,
arguments, seed et sélection ne signifient pas les mêmes observations au bit près.
On ne transforme donc pas ces 64 essais courants en rejeu fidèle de 96 anciens
déplacements. Une route non continue refusée par ce helper n'établit pas à elle
seule une absence de capacité de l'Engine avec un exécuteur approprié.

## 2. Référence antérieure et attribution

Les trois unités runtime modifiées par le lot terminal sont recompilées depuis
les sources/headers conservés de `1313b41d`, puis liées avant les autres membres
du SDK courant, sans copie de SDK. Cette référence refuse déjà la première
prévision Undulating à 16 384 pas. Le SDK courant améliore ce sens (802 pas de
prévision, 823 en exécution réservée) mais conserve le blocage dans l'autre sens.
Ce n'est donc pas un défaut apparu seulement avec le contrôle terminal récent.
Les commandes, sources de référence, produits compacts et résultats restent archivés.

## 3. Réduction sans Ground ni CBS

Une courbe admise de **six points dyadiques**, dans un oracle ouvert, suffit.
Trois permutations d'axes, deux signes et origines 0/5 000 donnent **12/12 blocages
par OS** au plafond de 2 048 pas, sans commande refusée. Chaque commande respecte
V/A/J en norme double sans epsilon et exporte ses dérivées réelles. Les douze
courbes restent ajustées ; aucun fallback linéaire ne remplace le cas.
Ce relevé fini ne prouve pas un cycle infini ni une impossibilité physique.

## 4. Observation du préfixe non consommé

Sur le trajet Recast réduit, la projection reste à l'arc **0,473853886 m**,
avant un petit retour se terminant vers **0,538261652 m**. La prévisualisation
autorise pourtant **2,47385383 m** : sa règle de proximité au bout de branche
ne constitue pas une preuve de consommation de ce préfixe. Le corps suit cette
cible lointaine puis oscille, avec un reste de route constant à 86,4059525 m.
Un playback isolé confirme le mouvement jusqu'au plafond original ; il ne publie
ni réservation ni état dans l'Engine d'origine.

![Courbe et observations natives](ordered-prefix.png)

Bleu : courbe ajustée ; gris : knots source ; orange : observations de la dernière
seconde ou preview ; étoile : cible retenue. Les panneaux spatiaux sont des
projections XZ, pas une preuve d'intersection 3D. Le zoom du retour possède son
échelle propre, clairement indiquée. Les traces proviennent des kernels natifs ;
Python ne calcule aucun déplacement.

## 5. Essais exclus et prochaine correction

Bloquer systématiquement le preview au premier changement de branche fait
échouer Dungeon, auparavant passant. L'essai est rejeté ; le parcours suivant
interrompu ne devient pas passant. Un second essai couple cette frontière à la
réponse physique complète : **12/12 arrivées synthétiques en 119–121 pas**, toutes
physiquement valides, mais **Dungeon échoue encore**. Il est aussi rejeté pour
intégration. Son alias expérimental de métadonnée terminale n'est pas un contrat
acceptable pour les frontières intermédiaires.

L'action suivante porte sur le propriétaire commun de progression/guidage :
représenter explicitement le préfixe encore requis et sa récupération observée,
conserver l'avance normale dans les virages, puis qualifier les deux familles de
contre-exemples ensemble. Étudier si un état de récupération retenu manque au
producteur courbe ; ne pas l'encoder dans un float, une identité de scène ou un
compteur arbitraire. Les transactions/snapshots existants doivent conserver ce
contexte, sans grant supplémentaire ni remboursement du travail. Aucun patch
privé ne doit être intégré seulement parce que les six points passent.

Le bilan disque conserve les références compactes et retire les produits fermés
après archivage vérifié. Le plafond scratch estimé à 24 Mo a été brièvement dépassé
de 157 293 octets pendant un lien ; l'exécutable fermé de 10,29 Mo a aussitôt été
retiré après vérification. Ce dépassement reste explicite. Pas de nouveau writer,
cache ou profil implicite dans le runtime ; pas de campagne globale, Java/Studio,
GPU ou benchmark sans rapport. Les échecs de compilation des probes, interruptions
et essais négatifs restent conservés.

```sh
python test/benchmarks/reports/reserved-corpus-20261027/verify.py --check-source
```

Cette vérification porte sur des preuves positives **et négatives** conservées.
Elle ne rend pas verts les tests de navigation qui échouent.
