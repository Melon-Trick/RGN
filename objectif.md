# Objectif RGN

Conduire la refonte du [cahier des charges](cahier_des_charges.md), selon
[l'organisation](docs/architecture.md) et les [contrats de navigation](docs/navigation.md),
avec un noyau unifié et des tranches qualifiées. [Backlog global](remaining.md).
L'objectif Codex demeure actif jusqu'à sa réalisation complète.

## Tâche courante — T34 — Qualifier la résidence de plusieurs passages coordonnés

### Contexte et exigences

Le [banc de portée](docs/kernel.md#regional-route-scale) traverse
128 fenêtres avec un pic de détail stable. Le
[partage de résidence](docs/kernel.md#shared-regional-residence)
mesure deux corps intercalés sur 12 fenêtres chacun. Le
[repli T33](docs/studio.md#studio-regional-pair-fallback) règle
une traversée sous forces après refus. Il reste à vérifier ces
propriétés ensemble au fil de plusieurs passages coordonnés.
U02, U07 et U08 demandent une navigation multi-agent peu
gourmande sur des destinations éloignées.

### P01 — Séparer l'itinéraire distant de l'admission courante

Auditer les propriétaires de route et de résidence avant de
composer le banc. Garder l'itinéraire abstrait et préparer le
détail physique quand le prochain passage le requiert. Employer
le calendrier, les preuves de maintien et les reçus déjà
qualifiés pour le passage courant. Un préfixe appliqué libère
ses fenêtres après règlement, et un reçu inconnu conserve les
fenêtres qu'il engage. En cas de plafond, exercer le refus et
le repli observé. Conserver les mêmes limites et règles de
preuve quand on augmente le nombre de régions.

Écarter la préparation physique intégrale du trajet et
l'extension automatique de l'horizon ou du budget au premier
refus. Les sources distinguent les conflits traités sur
l'horizon courant, le renouvellement des plans et la
progression réellement observée. Le banc couvre un petit
nombre de corps et de goulets déterministes. Ses mesures ne
fixent pas à elles seules les objectifs de production.
[Silver, recherche coopérative à horizon borné](https://ojs.aaai.org/index.php/AIIDE/article/view/18726) ·
[Li et al., horizon glissant](https://arxiv.org/abs/2005.07371) ·
[Hönig et al., progression et dépendances d'exécution](https://www.amazon.science/publications/persistent-and-robust-execution-of-mapf-schedules-in-warehouses)

### P02 — Réutiliser le conducteur sur une route de passages

Le conducteur conserve pour chaque corps une topologie de
départ à destination et le chemin abstrait copié par le
registre statique. Chaque lien est résolu par
`resolveRegionalStep` avant le chargement d'une fenêtre.
Les fenêtres de deux phases du passage courant reprennent
le builder et la validation hôte. Après les deux créneaux
confirmés, les exécutions et candidats précédents sont
retirés avant de préparer le passage suivant.

Les identités de fenêtre sont distinctes dans l'itinéraire.
Les permis et autorités gardent leurs identités de rôle et
avancent leurs versions à chaque passage. Les budgets du
trajet restent cumulatifs. Le calendrier repart à l'heure
observée et sa version suit le passage. L'épisode suivant
ne peut commencer qu'au même état canonique pour les deux
corps, sans propriétaire physique résiduel.

Pour R passages, le graphe déclaré se calcule en O(1) par
lookup et sans géométrie. Les deux chemins copiés prennent
O(R) mémoire sous les limites de sortie du profil. Le
détail de quatre fenêtres et les deux candidats par corps
restent en O(1), sous le même plafond physique. L'arène de
transaction est réutilisée. Le banc s'appuie sur un seul
Volume Studio partagé déjà résident et des sources d'ancres
régionales chargées à la demande. Il ne mesure pas le
chargement de plusieurs maillages ou volumes natifs.

Écarter la préparation de tous les mouvements distants et
la réutilisation silencieuse des anciens permis. Le motif
du banc est un entrecroisement de deux voies translaté à
chaque passage. Les raccords entre passages sont exacts
et explicitement validés dans les réglages.
[Silver, fenêtre dynamique](https://ocs.aaai.org/Papers/AIIDE/2005/AIIDE05-020.pdf) ·
[Li et al., résolution sur horizon](https://arxiv.org/abs/2005.07371) ·
[Hönig et al., exécution liée aux observations](https://www.amazon.science/publications/persistent-and-robust-execution-of-mapf-schedules-in-warehouses)

### P03 — Garder les requêtes et leurs dépendances vivantes

La recherche distante peut dépasser une tranche d'expansions.
Chaque corps garde sa requête sous les mêmes limites jusqu'au
résultat terminal, puis copie le résumé et libère les records.
Une tranche encore en cours laisse le planning actif à temps
physique nul. Elle n'autorise aucun préfixe et ne renouvelle
aucun grant. La topologie vit dans le propriétaire du corps
et le fournisseur emprunte la configuration possédée du
parcours. Leurs références restent valides après le constructeur.

Le premier corpus compose deux puis huit passages dans le
Volume commun. Il isole résumé et fenêtres, un reçu inconnu
au deuxième passage, un quota physique insuffisant et le
repli depuis ce deuxième passage. Le chargement de détail
natif partagé de T29 garde sa qualification séparée. Le
raccord de ses baux aux passages successifs reste nécessaire
avant de conclure la qualification combinée.
[C++, durée de vie des objets](https://eel.is/c++draft/basic.life) ·
[Silver, calcul réparti le long du trajet](https://ocs.aaai.org/Papers/AIIDE/2005/AIIDE05-020.pdf) ·
[Li et al., horizon glissant](https://arxiv.org/abs/2005.07371)

### P04 — Compter le détail natif dans la résidence commune

Remplacer les sources d'ancres du conducteur par les sources Volume
natives. Un propriétaire de détail partage les volumes immuables ; chaque
corps garde sa source et ses extrémités propres. Deux slots faibles suffisent
au passage courant et à son successeur ; un slot encore emprunté ne peut pas
être remplacé. Les fenêtres conservent les baux forts jusqu'au règlement de
l'exécution, y compris après un reçu inconnu. La construction réutilise le
classificateur de solides fermés du Studio, sans copie de sa géométrie hôte.

Promouvoir le mécanisme PMR de quota existant dans le support public au lieu
de dupliquer l'allocateur ou d'inclure un header privé depuis Studio. Son
comptage reste celui des allocations demandées vivantes. Le plafond du détail
et les plafonds des fenêtres se composent sous un plafond régional commun.
Le résumé, la préparation et les transactions restent mesurés séparément.
Les contrôles de slots coûtent O(1) en temps et mémoire. La construction
native, les requêtes physiques et les sources ont leurs coûts et quotas
existants ; la classification parcourt les boîtes hôtes en O(B).

Écarter un cache fort sans éviction, les copies de volume par corps et le
chargement distant intégral. La scène complète reste résidente pour le rendu
et l'oracle physique hôte : elle est exclue du compteur de détail navigable,
qui ne représente donc pas le RSS total. Ce lot compose le provider Volume,
sans annoncer la même intégration Studio Ground. Les volumes sont construits
à la demande dans ce banc de développement, pas reconstruits implicitement
depuis des fichiers en production. Le noyau ne dépend pas de ces sources
externes ; elles motivent la séparation données/requêtes et les durées de vie.
[Detour, requête distincte du maillage](https://recastnav.com/classdtNavMeshQuery.html) ·
[OpenVDB, partage du stockage et séparation de son interprétation](https://www.openvdb.org/documentation/doxygen/overview.html) ·
[C++, références faibles et verrouillage du propriétaire](https://eel.is/c++draft/util.smartptr.weak)

### Critères de fin

1. Deux corps franchissent plusieurs passages depuis des routes
   régionales et atteignent leurs destinations observées.
2. Comparer deux longueurs en séparant mémoire du résumé,
   fenêtres physiques résidentes, scratch et travail cumulé.
3. Vérifier la restitution après reçu, le refus sous quota
   et le repli au milieu d'une route avec préfixe confirmé.
4. Rejouer les régressions directes de résidence et de
   coordination et consigner les limites mesurées.

### Prochaine action

Le [premier corpus](docs/studio.md#studio-regional-course) est
qualifié sous les limites documentées. Raccorder maintenant
les baux de détail natif partagé de T29. Mesurer
le pic combiné et le comportement sous pression sans
assimiler le Volume partagé déjà résident à un streaming
physique complet.
