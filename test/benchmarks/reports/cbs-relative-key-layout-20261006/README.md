# Identités compactes sans perte du cache relatif CBS

PLAN-001 / ARCH-001, **6 octobre 2026**. Référence directe `eb07bd63`,
Linux x86_64 Clang22 Release, GCC Linux/Windows13, ASan/UBSan. Patch concret
approuvé explicitement par l'utilisateur puis intégré ; essai deux slots exclu.

## Changement retenu

Contrat statique de représentation, implémentations complète et compacte dans
leurs fichiers, sélection centrale par capacités. Le stockage et son kernel
booléen restent communs. L'identité complète continue de déterminer le hash.
La représentation compacte conserve deux acteurs denses16 bits, deux routes6
bits et le mot temporel complet ; aucun identifiant opaque de l'hôte réduit.
Hors de ce domaine, la composition choisit la représentation complète. Une
identité non encodable dans une instance compacte consulte l'oracle facturé,
sans troncature, certificat inconnu ou faux noPath.

Slots x64 : **56 → 32 octets**. L'admission utilise toujours la taille complète
historique : capacité, stratégie directe, oracle, paiement, budgets et résultats
conservés. Les cinq scènes retiennent4096 slots, soit **98304 octets économisés**
chacune. Le pool2048 du cache de premier contact voisin est distinct.
Le propriétaire PMR est non copiable/non mobile. Aucun mode public ni ABI ajouté.

## Cinq catégories vérifiées

1. **Identité et repli** :3125 roundtrips de frontières, valeurs maximales,
   routes63/64 et acteurs65535/65536,16 sélections de capacités. Départs extrêmes,
   échanges et identités hors représentation vérifiés ;64 bits temporels conservés.
2. **Capacité et contrats partagés** :25 budgets de pool, libération PMR, quatre
   refus quota/annulation sur hits. Full et Packed utilisent chacun le même kernel
   de165120 requêtes, stratégies directe et possédée non copiable. Même fixture
   physique :324 mondes/125712 requêtes pour chacun, échelles .001/1/10000,
   transformations/origines/quanta/ordres, inconnus et refus explicites.
3. **Plateformes et architecture** :Clang/GCC Linux, GCC Windows, ASan/UBSan,
   contrôles actifs sous NDEBUG. Deux unités réelles strictes, nouvelles fonctions
   et fixtures≤15, seuil17 inchangé. Les fonctions historiques22/23 restent sous
   ARCH-001, sans nouvelle qualification globale. Les premières erreurs privées
   de namespace/imports sont conservées. Les corrections d'import produisent les
   mêmes binaires que les replays et le benchmark qualifiés.
4. **Consommateurs** :CBS11, Recast18, coordination35, Gradle check/nativeTest et
   publication passent sur les sources intégrées.21 anciens CBS/Recast et cinq
   scènes Studio transférés par identité SHA de la bibliothèque et du headless.
   Le comparateur exact initial reste rouge sur son unique champ mémoire ;
   `resource_replays` certifie séparément sa baisse et l'égalité de tous les autres
   champs non temporels. Studio Windows réel, CTest de domaine et launcher3 passent ;
   captures du terrain par défaut et de la scène importée inspectées.
5. **Gardes historiques** :19/20 exécutables byte identiques. Navigation-engine :
   garde absolu et huit rondes appariées avec contrôles stables passent. Huit
   catalogues2/16/64/128 aller/retour,41 champs non temporels et ressources passent.
   Timings contrôlés moteur32.435→32.839ms ; catalogues processus510.729→506.103ms,
   natif415.884→405.954ms. Seuils inchangés ; aucun gain CPU annoncé.

| Scène | États | Travail | Pic PMR avant → après |
| --- | ---: | ---: | ---: |
| 12 aller | 817 | 690750 | 3133452 → 3035148 |
| 12 retour | 53 | 163975 | 2794460 → 2696156 |
| 24 aller | 369 | 1000000 | 5307344 → 5209040 |
| 24 retour | 191 | 1000000 | 5203528 → 5105224 |
| 24 transformé | 339 | 1000000 | 5209848 → 5111544 |

![Mesures natives, capacité et sélection constantes](resources.png)

Vert : baisse/égalité ; rouge : hausse. Échelle commune par panneau. Les deux12
arrivent ; les trois24 restent des préfixes au quota, sans résolution déclarée.

## Essai compact à deux slots, séparé et refusé

La représentation compacte ne justifie pas de déplacer la référence du prototype.
Contre la nouvelle production compacte directe, les trois24 conservent les hausses
PMR **37008/17704/35504** et45/21/54 états supplémentaires, au même million de
contrôles. Les12 économisent2726/71 contrôles, avec le même pic. Aucun choix à deux
slots activé, aucun benchmark CPU de cet essai.21 anciens consommateurs passent.

La première fixture dérivée remplaçait à tort la politique possédée par deux slots :
qualification supersédée conservée, jamais utilisée pour valider la substitution.
Le harness corrigé préserve réellement Direct/OwnedOffset/TwoChoice,247680 requêtes
compactes,3125 frontières,25 pools,16 dispatchs,324 mondes/125712 requêtes avec
TwoChoice. Collision3→2, identité du second slot après refus, deux refus hit
supplémentaires :Clang/GCC Linux et ASan/UBSan passent. Pas de qualification Windows
ni revue stricte fraîche de ce dernier harness privé.

Prochaine action : tester séparément une politique de frontier bornée sous contrat,
sans changer la garantie du mode exact, et poursuivre la certification de groupes
de routes lorsque son coût est amorti. Une éventuelle famille publique exige son
facteur, ses capacités et sa parité C++/C/Java/Studio avant activation.
Onze tickets, huit grands refus24, Ground/modèles mixtes, GPU, streaming et ARCH
global restent ouverts. Aucun dossier propriétaire vidé. Archive CRC/SHA vérifiée ;
configuration, commandes, sources, références et refus sont conservés.
