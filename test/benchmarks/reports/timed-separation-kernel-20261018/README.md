# Noyau partagé de séparation temporelle — 18 octobre 2026

Le noyau mathématique privé compare exactement la distance minimale de deux
segments affines temporels à un rayon, à partir des **points et temps primitifs**.
Il prépare la correction des tangences perdues du [diagnostic conservé](../forecast-storage-contact-20261018/README.md).
Ce lot fournit le calcul et ses contrats isolés ; l'intégration des consommateurs,
les replays Studio et les comparatifs de performances restent à qualifier.
Aucune case de `remaining` n'est clôturée : 108 cochées, 104 ouvertes.

## Contrat et architecture

`TimedLinearPoint` reçoit des valeurs binary64 finies. Le résultat vaut −1
pour une pénétration, 0 pour une tangence et +1 pour une séparation, sur un
recouvrement temporel de durée positive. Entrées invalides ou recouvrement vide :
résultat absent. La politique de frontière appartient au consommateur ; le noyau
ne fournit pas un instant algébrique exact du premier contact.

Le framework n'importe ni navigation, ni Engine, ni monde hôte. Un filtre
d'intervalles dirigés ne rend qu'un signe certifié ; sinon le même graphe de
calcul exact est évalué sur des entiers dyadiques bornés. Aucun epsilon, réglage
métier, callback, allocation dynamique ou état retenu. Le mode d'arrondi et les
contrôles sous-normaux du thread restent inchangés ; les flags flottants peuvent
être levés. Les modes flottants incompatibles avec le filtre utilisent le calcul
entier, y compris pour l'ordre des temps sous DAZ.

Pour les positions relatives K0/K1 multipliées par les deux durées, V=K1−K0
et R=rayon×duréeA×duréeB : le signe du minimum est celui de |Ki|²−R²
aux extrémités, ou de |K0×K1|²−R²|V|² à l'intérieur. Aucune interpolation
arrondie n'est traitée comme un point exact. Le degré maximal est 12 et la
borne explicite de termes est 835 584 < 2²⁰. Binary64 donne donc 25 196 bits,
soit 789 mots de 32 bits avec marge technique de retenue. Une preuve locale de
l'étendue des exposants admet 22 mots quand ils suffisent ; même expression,
même résultat, sans réduire la capacité des autres entrées.

Complexités documentées dans le code : filtre O(1), calcul entier O(B²) en temps
et O(B) en pile, B borné par le format et le degré. Les copies ne lisent que le
préfixe initialisé des tableaux. GCC13 `-O2 -fstack-usage` indique des **frames**
de 2 656/73 312 octets pour les deux instanciations exactes, plus leurs appels
(par exemple 2 256/57 552 pour `scaledRelative`). Ce ne sont ni un maximum de
pile cumulée, ni une mesure RSS, ni un budget utilisateur. Les instanciations
non inline empêchent le grand frame de contaminer systématiquement le petit.

## Cinq catégories de validation

| Catégorie | Preuve retenue et périmètre |
| --- | --- |
| Oracle indépendant | 8 785 entrées comparées aux fractions rationnelles Python : 1 785 cas initiaux, 2 000 motifs binary64 arbitraires et 5 000 frontières voisines ; aucun écart exact/filtré/oracle |
| Géométrie/temps | Tangence, intérieur, séparation, minima aux extrémités et à l'intérieur, symétrie, recouvrement partiel à un tiers ; tests permanents du framework |
| Représentation/environnement | Sous-normaux minimums, maximum fini, rayons nuls, quatre modes d'arrondi et contrôles SSE FTZ/DAZ disponibles ; invalides et recouvrements vides refusés |
| Mémoire/sanitaires | Sonde de ces contrats : zéro appel new/new[], GCC13 normal et fast-math, ASan+UBSan et Valgrind Memcheck passent ; aucune erreur mémoire signalée |
| Intégration isolée/revue | `development.py --scope framework-core`, build strict Windows et test isolé passent ; Clang-tidy22 sans nouveau diagnostic sur le noyau et la fixture via une unité minimale |

Le premier essai Valgrind s'est arrêté parce que le test comparait le registre
aux bits demandés, dont l'émulateur masquait DAZ. Le test compare maintenant
l'environnement réellement admis avant et après l'appel. Ce refus initial et
les diagnostics initiaux de revue sont conservés, sans désactiver une garde.
Le contrôle d'allocations utilise une sonde locale avec opérateurs new/delete ;
sa mécanique malloc/free n'est pas du code de production et ne reçoit pas une
qualification clang-tidy globale.

## Reproduction et limites

L'archive contient les sources du lot, recettes, cas et résultats de l'oracle,
commandes du développement configuré, sanitaires, compteurs et frames de pile.
`manifest.json` donne la taille et SHA-256 de chaque membre, vérifiés après
réouverture. Les exécutables locaux ne sont pas embarqués. Les scripts WSL
produisent dans `/tmp`, puis copient les résultats terminés.

Cette qualification est celle du calcul pur. Elle ne qualifie pas les adaptateurs
C++/C/Java, l'index temporel, leurs filtres larges, les témoins approximatifs,
les routes/arrivées Studio ou le coût en situation réelle. La régression publique
rouge est conservée pour le lot d'intégration suivant. Aucune compaction de
prévisions n'est admise par ce seul lot ; les refus à seize/64 et les huit grands
optimums CBS exacts documentés restent inchangés dans le suivi.

Le choix d'un filtre certifié puis d'un prédicat exact suit les principes des
[prédicats robustes adaptatifs de Shewchuk](https://www.cs.cmu.edu/~quake/robust.html)
et des [prédicats sur constructions indirectes](https://arxiv.org/abs/2105.09772).
Le code est propre au dépôt, sans bibliothèque algorithmique intégrée.
