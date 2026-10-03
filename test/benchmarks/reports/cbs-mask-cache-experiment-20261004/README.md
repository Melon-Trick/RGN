# CBS — minima de masques et contre-exemple de budget

4 octobre 2026, référence `2c21c55f`, Linux x86_64 / Clang 22 Release.
Le cache expérimental est **rejeté** : un catalogue physique auparavant
réussi à 251 contrôles devient `budgetExceeded` au même quota. Aucun changement
natif de cet essai n'est intégré ; aucun seuil ni compteur n'est corrigé pour
faire accepter le résultat. PLAN-001 et ARCH-001 restent ouverts.

Le diagnostic reproduit exactement les métriques non temporelles des quatre
originaux. Il mesure des minima complets réutilisables et des coupures
réutilisables uniquement quand leur valeur est au plus le coût courant.
Sur le 24 aller : 5 403 réutilisations complètes et 18 coupures sur les appels
à masques multiples, 182 clés totales, aucune variation de minimum complet.
Le dictionnaire de diagnostic est externe aux budgets : ce sont des
possibilités de réutilisation, pas les hits garantis du cache borné.

Le prototype sépare contrat de certificat, stockage PMR, noyau de minimum et
composition mémoïsée. Les identités route/masque sont distinctes ; la durée de
vie reste un snapshot de domaine. Il partage le pool scalaire existant, sans
augmenter sa capacité ni ses slots de 72 octets. Une coupure scalaire est une
borne inférieure ; une coupure du minimum est un certificat supérieur utilisable
seulement pour exclure un impact positif. « Complet » vise le noyau de relaxation,
pas l'optimum physiquement réalisable. Les lectures effectives restent facturées.

| Catégorie | Résultat et périmètre |
| --- | --- |
| Diagnostic historique | Quatre originaux exacts, calcul réel jamais sauté ; appel interrompu non publié |
| Certificats / ownership | 13 500 requêtes, 8 037 impacts exacts, 5 223 coupures, 240 noPath ; capacités 1/2/16, collisions imbriquées, bit 63, ticks, annulation, zéro capacité, échec allocation et libération |
| Optimum physique fini | 512 catalogues trois/quatre routes : 480 optima exacts et 32 noPath ; 3 375/8 000 affectations par cas |
| Consommateurs / refus | Quatre replays Studio, huit catalogues natifs historiques ; nouveau refus retenu au quota exact de 251 ; garde commun rejeté sur `251 → 252` |
| Conventions / architecture | Identités RGN, imports Java, IDE et whitespace vérifiés ; sources isolées sous contrats, pas de mode public ni duplication Java ; architecture globale non qualifiée |

Les deux replays Studio à 12 gardent routes/coûts : contrôles
739 524 → 717 826 à l'aller et 172 570 → 169 205 au retour. Les deux cas à 24
restent au million de contrôles, avec 360/201 états contre 333/186. Les marges
continues passent ; `physics=not_simulated` ne qualifie pas les contacts hôte.
Les huit catalogues natifs gardent statuts et mémoire mais changent les comptes
de travail. Le garde `native-common` est conservé et échoue sur cette différence
fonctionnelle ; aucune mesure temporelle ne transforme ce rejet en passe.

Le premier générateur fini échoue parce que son oracle noPath dépend d'un tick
extérieur absent de la clé pour deux masques ambigus. Sa source et son échec
restent archivés. Le générateur final emploie les ticks des options et l'identité
de l'agent ; le prototype et ses seuils restent identiques.

![Contrôles et arrivées des quatre originaux](comparison.png)

Bleu : arrivées vérifiées ; rouge : refus au quota. Les axes partagent la même
échelle. Les quotas, les routes candidates et l'objectif de coût restent fixes.

Suite concrète : partager la première lecture scalaire et la lecture du minimum
sous un contrat de résultat explicite ; chaque lecture réelle reste comptée,
le pool reste borné et les certificats ne changent pas de sens. Rejouer d'abord
le contre-exemple à 251, puis les oracles et consommateurs avant intégration.
Les 24 ne sont ni résolus ni prouvés impossibles ; cette campagne finie ne ferme
pas les autres limites de PLAN-001.

[Résumé](summary.json), [manifest](manifest.json), [preuves et producteurs](evidence.zip).
L'archive conserve 121 entrées (1 185 406 octets), SHA-256
`4f70a0341e206bb36984caa31e4aca040bc501c3d204290048910a890ab3e3cd`.
Sources avant/après, commandes, configurations, métriques, logs, refus et
producteurs sont retenus ; bibliothèques et exécutables lourds sont exclus.
