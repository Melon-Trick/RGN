# CBS exact : sélection par dépendances payées refusée

PLAN-001 / ARCH-001,8 octobre 2026,parent de publication `5524f6ea`.
Deux politiques privées lisent les certificats complets encore présents dans
le cache du nœud courant :première amélioration positive ou plus grande.
Elles vérifient physiquement la paire retenue et gardent le sélecteur configuré
comme repli. **Aucune activation** :les quatre grands cas testés restent au
quota ;la seconde politique perd aussi l'arrivée du petit aller.

## Cinq catégories

1. Contrats/SRP/ownership :source de dépendance et sélection de nœud explicites,
   deux politiques distinctes,parcours des lectures commun et table immuable.
   Le domaine adapte son état/caches ;moteur,objectif,partitions et admission
   restent communs. Aucun champ Node ou mode ABI/Java ajouté. Les lectures
   gardent paiement,annulation et éventuelle initialisation PMR du cache ;
   aucun solve gratuit,stockage parallèle ou crédit caché. Les masques sont
   courants,la relaxation utilise ses floors zéro et soustrait le coût unaire
   actuel. Unknown/partial/nonfinite/NoPath ne donnent pas de préférence.
   Un gain est ordinal :il ne remplace pas un certificat de conflit ou de borne.
2. Contrat ordinal sur Clang22/GCC13 Linux,GCC13 Windows,ASan/UBSan NDEBUG :
   **786432 cas par politique et build**,4096 tableaux de scores/64 graphes/
   trois échelles,24 frontières de refus payés et128 graphes sans capacité
   par build. Options empruntées inchangées,paires certifiées et absence
   seulement sans conflit. Composition des modes0/1/2 vérifiée Windows,
   modes1/2 sur les trois builds Linux. Ce modèle de scores n'est pas un
   oracle indépendant de toute la recherche physique ou du lecteur de cache.
3. Revue stricte :fixture réparée38→≤17,un seul parcours de paires partagé,
   revue native propre et mutant de table compilable rouge. Refus initiaux
   conservés :conversion explicite de fixture,champ du certificat mal nommé
   dans l'adaptateur natif,includes/liaison interne/complexité de fixture.
   Contrat PMR clarifié puis sources finales formatées/recompilées :les trois
   bibliothèques et headless restent bit-identiques aux replays,qui sont
   transférés par ces identités. Les seules corrections post-build du driver
   initial appartiennent à la fixture,recompilée sur les quatre builds.
4. Dix-huit replays natifs :six contrôles identiques aux historiques hors temps,
   six première positive,six plus grande. Caps1000000/4096/64MiB,facteur1,
   configurations consommées et garde physique conservés. Les arrivées
   réussies ont exactement le même objectif que le livré. Les refus au quota
   ne prouvent pas l'impossibilité ni une trajectoire physique simulée.
5. Sources finales identiques à leur copie compilée,commandes/logs/cases,
   producteurs,SHA/CRC et figures natives conservés. Articles et codes auteurs
   CBSH2-RTC/WDG/CCBS revérifiés ;ils ne qualifient pas cet essai RGN.

## Résultats

![Petits catalogues](small.png)
![Grands catalogues](large.png)

Bleu :arrivée vérifiée ;rouge :quota. Échelles communes,comptes natifs.

| Catalogue | Travail livré | Première positive | Plus grande positive | Arrivées première/grande |
| --- | ---: | ---: | ---: | ---: |
| 12 aller | 690750 | 673845 | 1000000 | 12/0 |
| 12 retour | 163975 | 164055 | 154775 | 12/12 |
| 24 aller | 1000000 | 1000000 | 1000000 | 0/0 |
| 24 retour | 1000000 | 1000000 | 1000000 | 0/0 |
| 24 ordre | 1000000 | 1000000 | 1000000 | 0/0 |
| 24 repère | 1000000 | 1000000 | 1000000 | 0/0 |

Admissions première :796/53/413/314/318/339 ;plus grande :
2132/51/231/357/364/384 ;livré817/53/369/191/202/224.
Le gain local16905 contrôles sur12 aller ne suffit pas à conclure un progrès
des grands cas ni un gain CPU. La régression d'arrivée interdit l'activation
de la seconde politique. Quatre autres grands cas,Recast,Java,GUI et timings
contrôlés non rejoués après ce screen défavorable. Les huit refus exacts restent
ouverts ;aucun ticket clos,aucun progrès universel ou qualification globale.

## Recherche et prochaine action

[WDG](https://www.ijcai.org/proceedings/2019/0063.pdf) calcule des coûts de paires
soumis aux contraintes du nœud. RGN lit ici des relaxations déjà retenues.
[CBSH2-RTC](https://github.com/Jiaoyang-Li/CBSH2-RTC) distingue aussi la
cardinalité par les alternatives de coût minimal ;un gain joint positif ne
prouve pas que les deux branches sont cardinales.
[CCBS](https://github.com/PathPlanning/Continuous-CBS) fournit la référence
pour les contraintes temporelles et les collisions continues.

Les sources RGN montrent que le minimum de paire courant ne consomme pas
l'intervalle relatif de la matrice du nœud. Cette relaxation est admissible,
mais sa faiblesse réelle reste à mesurer. Prochaine action :capturer pendant
les calculs déjà payés les exclusions radiales certifiées et leur intersection
avec les contraintes relatives courantes ;chercher une contradiction ou un
renforcement démontrable avant tout nouvel essai. Préparation de toutes les
branches et réutilisations refusées le7 octobre restent exclues. Ne pas déduire
un état impossible d'une capture partielle,éviction ou interruption.
