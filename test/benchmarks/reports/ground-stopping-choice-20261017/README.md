# Ground : choix collectif et réussites individuelles

17 octobre 2026, base `00ad8c85`. Le garde de progression préserve désormais
chaque participant, et pas seulement les totaux. La reprise native expérimentale
des commandes refusées est **rejetée**, avec les marges historiques inchangées.
Aucune amélioration du mouvement ni clôture des grandes foules n'est annoncée.

## Capture du premier choix divergent

Deux exécutables diagnostiques relisent la scène native du mode 9, chacun avec
son SDK gelé : référence historique et candidat à réserve locale déjà rejeté.
Toutes les positions du préfixe correspondent exactement aux rapports originaux.
Les états publics sont égaux jusqu'au pas 466 ; les huit captures de préparation
460–467 ont les mêmes observations et snapshots de contrôleur. Les 512 décisions
ordinaires de ces captures ont les mêmes verdicts d'acceptation.

Au pas 467, l'acteur d'indice 53 reçoit le premier mouvement différent. La
commande ordinaire est refusée contre l'acteur 38 dans les deux exécutables.
Le candidat à réserve locale accepte le détour d'indice 1 ; la référence le
refuse et accepte le suivant. Ce choix ne découle pas d'un quota épuisé :

| Travail au terme de cette préparation | Référence | Réserve locale rejetée | Limite choisie |
| --- | ---: | ---: | ---: |
| Pas de prévision | 5 766 | 5 740 | 8 192 |
| Contrôles de paires | 21 687 | 21 574 | 100 000 |

Les témoins contiennent aussi des compteurs hérités d'un refus précédent après
une acceptation : c'est le booléen d'acceptation, puis le résultat final, qui
établissent la décision. Les diagnostics ne deviennent pas des entrées de commande.
Cette observation attribue **ce premier choix précis**, sans expliquer à elle
seule toutes les stagnations ni qualifier tous les budgets.

## Reprise ciblée écartée

Une sonde géométrique privée reconstruit les prévisions ordinaires à ce même
instant. Elle obtient 32 admissions contre 31, sans perdre les 31 précédentes.
L'acteur supplémentaire dépend d'un voisin admis plus tard : sa commande pourrait
être réessayée après le remplacement de la prévision qui la refusait.
Cette affectation géométrique finie n'est pas une exécution collective certifiée.

Le prototype suivant essaie cette seule reprise avant les détours, uniquement
si le voisin refusant a changé. Il garde le noyau numérique historique, la
certification corporelle/terrain, les paramètres utilisateur et les quotas.
Pour N acteurs et B≤N refus : O(N) mémoire supplémentaire de suivi ; au pire
B rollouts et B×N appels de certification supplémentaires, dont les coûts de
contrôleur, terrain et intervalles restent facturés aux budgets existants.
Le test de changement est O(1), pas la réévaluation complète. Aucun gain CPU
ou mémoire n'est revendiqué ; ce prototype n'est pas intégré.

Les deux replays natifs complets conservent un audit de sécurité positif et un
verdict de navigation en échec. Préparation 3 Mio et grille choisies explicitement,
observation 3 600 pas/60 s, seuil de stagnation et budgets historiques inchangés :

| Courbe publique | Événements référence → reprise | Fins observées référence → reprise |
| --- | ---: | ---: |
| Hermite (1) | 36 → 27 | 38 → 44 |
| Spline naturelle (9) | 38 → 27 | 58 → 34 |

Le gain de six fins au mode 1 masque même la perte de deux fins auparavant
obtenues, indices 36 et 55. Les indices des onze événements perdus par mode
et des autres fins perdues sont conservés dans le diagnostic. Une amélioration
locale du nombre de commandes admises ne garantit donc pas la progression à 60 s.

## Garde livré et quatre catégories de preuves

1. **Régression rouge/verte du garde** : deux contrôles négatifs montrent que
   des totaux égaux ou supérieurs peuvent masquer la perte d'un autre participant.
   Ils échouent avant le changement et passent après. Quatre nouveaux tests
   couvrent également gains monotones, ordre des lignes, indices non contigus,
   ordre déterministe des diagnostics et immutabilité : 25/25 Windows et Linux.
2. **Consommateurs** : scope `crowd-outcomes`, 4/4 CTests Windows : audit de foule,
   continuation après alerte, refus du lissage absent et rapports historiques.
   CLI Linux : comparaison conservée 0, perte individuelle 1, identité 0. Le mode 1
   de l'ancien candidat à réserve locale conserve bien ses participants ; ses
   trajectoires différentes ne sont pas assimilées à une perte d'arrivée.
3. **Exécutions et diagnostic natifs** : deux nouveaux replays du prototype,
   corps balayés et limites dynamiques contrôlés ; captures natives, sonde
   géométrique et quatre comparaisons de rapports. Les anciennes références sont
   réutilisées après vérification SHA256, sans annoncer leur réexécution.
4. **Frontières et image** : image native inspectée, axes et horizon identiques ;
   aucun changement des sources natives/C/Java/Studio, du schéma, de l'ABI ou des
   défauts. Les objets/exécutables de diagnostic restent privés. Pas de nouvelle
   campagne Recast, FFM, benchmark, profil CPU ou qualification GUI/globale :
   les preuves natives antérieures restent datées, aucune optimisation livrée.

Le contrat `compare_reports` associe les lignes par indice configuré et produit
`lost_arrivals`/`lost_terminals`, indépendamment des noms et de l'ordre des lignes.
Le helper agrégé reste un contrat de compteurs. Temps attendu O(G+n+m), espace
auxiliaire O(n+m), G taille de la scène et n/m nombres de lignes : mêmes ordres
que le contrôle antérieur de cohorte ; détails, hypothèses des dictionnaires et
coûts exclus commentés près de l'implémentation. Les entrées restent intactes,
les verdicts natifs et alertes conservés. Cela ne certifie pas la sécurité.

![Reprise expérimentale rejetée](retry-mode9.png)

Vert : événement sans alerte ; rouge : alerte conservée ; orange : non terminé
sans alerte ; pointillés : région finale. Les titres comptent les observations
au repos, indépendamment des événements. Les deux navigations restent en échec.

## Suite bornée

Reprendre la guidance spatiale des accès occupés, distincte de l'admission des
commandes. La limite observée du corridor Ground d'un seul polygone demeure :
un filtre corporel refuse un segment mais ne crée pas un détour interne.
Le prochain candidat doit rester natif, sous contrat de support retenu,
observations, budgets/mémoire, annulation et stamps ; son exécution collective
doit protéger chaque réussite historique avant toute intégration. Ne pas
poursuivre les variations isolées de marge, de vitesse ou d'ordre comme garantie
de progression. Les neuf anciens refus et les grandes réservations restent ouverts.

Recherche primaire de contexte : [PIBT](https://www.ijcai.org/proceedings/2019/76)
coordonne des dépendances sur graphe sous ses hypothèses discrètes. Il ne fournit
pas de garantie transposable à nos corps continus avec accélération/jerk. La sonde
ci-dessus n'intègre pas PIBT et aucun code externe n'est importé.

[Qualification](qualification.json), [index SHA256](evidence-index.json),
[captures, scènes, rapports natifs, sources privées et commandes](evidence.tar.xz).
Les rapports Linux vivants sont écrits dans `/tmp`, puis copiés après achèvement.
Le premier producteur de trace sans include privé et les contrôles négatifs du
garde sont conservés. Une assertion initiale du producteur de diagnostic supposait
à tort une perte au mode 1 de l'ancien candidat : les données natives la réfutent,
le contrôle final conserve correctement ce cas. Matplotlib est utilisé sous Linux,
absent du Python Windows courant. Aucun outil optionnel ajouté à la production.

Archive : 75 fichiers vérifiés individuellement, 9 383 088 octets, SHA256
`4eb9fc3ccdeca3e83827a605726e7919e204e25254ce30907d9862aac4f410fb`.
