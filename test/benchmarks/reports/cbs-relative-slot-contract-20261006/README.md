# Contrat de sélection du cache relatif CBS

PLAN-001 / ARCH-001, **6 octobre 2026**, Linux x86_64 Clang22 Release,
GCC Linux/Windows13 et ASan/UBSan. Référence native `35cd5573`, capture avant
extraction ; composition directe intégrée après `e1e6a85a`.

## Changement retenu

Le stockage booléen possède sa stratégie par valeur et l'appelle à travers
son contrat **const**. La stratégie choisit un slot à partir de l'identité
et de la présence ; elle ne lit aucun résultat de collision, ne consulte pas
la géométrie et ne gère pas le budget. Le stockage conserve les clés complètes,
les bits connus/positifs, l'enrichissement et le paiement avant tout résultat
retenu. Les inconnus appellent l'oracle physique facturé existant.

Contrat, stockage, enrichissement et stratégie directe ont leurs fichiers dans
`motion/control/relative_conflicts`. La façade garde son nom et son entrée
existants. La composition reste `hash % capacity` ; capacité, taille des slots,
PMR et comportement sont conservés. Copie et déplacement du propriétaire sont
interdits. Aucun mode public, identité C/Java ou algorithme Java ajouté.
Le cache voisin de premier contact garde son propre contrat temporel.

## Cinq catégories vérifiées

1. **Substitution** : 165120 requêtes, capacités0/1/2/7/4096, stratégies directe
   et possédée non copiable, changements de départ commun et permutations.
   Unité facturée par consultation physique ou retenue, résultats exacts.
2. **Physique et propriété** : 324 mondes /125712 requêtes, échelles .001/1/10000,
   transformations, origines, quanta et ordres variés ; trois gardes inconnu/
   quota, quatre refus quota-annulation sur hits, PMR libérée. Ancien appel
   mutable refusé par l'overload supprimé de la fixture, puis port const réparé.
3. **Plateformes et architecture** : Clang/GCC Linux, GCC Windows, ASan/UBSan,
   NDEBUG actif ; deux unités réelles Clang-tidy strictes et complexités des
   fonctions nouvelles/modifiées≤17. Deux fonctions historiques inchangées
   restent à22/23 ; la fonction du header a été comparée byte à byte avant
   exclusion du garde des nouvelles fonctions. Refus initial de cette agrégation
   conservé. La revue globale ARCH-001 reste ouverte.
4. **Consommateurs** : CBS11, Recast18, coordination35, Gradle check/nativeTest/
   publication ; 21 anciens CBS/Recast reliés et cinq replays Studio exactement
   conformes dans tous les champs non temporels. Leurs preuves privées sont
   transférables par égalité SHA des bibliothèques et du headless intégré final.
   Studio Windows réel et launcher3/captures inspectées ; voir aussi le
   [correctif des anciennes fixtures](../cbs-fixture-portability-20261006/README.md).
5. **Benchmarks conservés** : 19/20 exécutables identiques, héritage limité à
   ces binaires. Navigation-engine : garde absolu et huit rondes appariées avec
   contrôles stables passants. Huit catalogues2/16/64/128 aller/retour, 41 métriques
   non temporelles, timing natif et processus contrôlés passants. Seuils inchangés.
   Médianes processus moteur32.851→32.670ms ; catalogues507.275→496.081ms,
   natif415.193→408.926ms. Ces variations ne sont pas annoncées comme gain CPU.

## Essai à deux slots refusé

La stratégie privée conserve une identité présente dans l'un des deux slots,
préfère un slot vide puis la couverture connue la plus faible. Un premier
prototype perdait le second certificat lorsqu'un premier slot redevenait vide
après refus de requête : rouge conservé, matching des deux slots corrigé avant
le choix du vide. Deux sélections passent ensuite les contrats et21 anciens tests.

| Volume | États référence → essai | Travail référence → essai | Pic PMR référence → essai |
| --- | ---: | ---: | ---: |
| 12 aller | 817 → 817 | 690750 → 688024 | 3133452 → 3133452 |
| 12 retour | 53 → 53 | 163975 → 163904 | 2794460 → 2794460 |
| 24 aller | 369 → 414 | 1000000 → 1000000 | 5307344 → 5344352 |
| 24 retour | 191 → 212 | 1000000 → 1000000 | 5203528 → 5221232 |
| 24 transformé | 339 → 393 | 1000000 → 1000000 | 5209848 → 5245352 |

![Ressources du prototype privé](resources.png)

Vert : baisse/égalité ; rouge : hausse refusée. Même échelle par panneau.
Les trois24 sont toujours des préfixes au quota, pas des résolutions complètes.
Le pool reste identique mais la recherche retient plus d'états et augmente le
pic : +37008/+17704/+35504 octets. L'essai reste **hors production** ; aucun
timing de cet essai déclaré passant. Prochaine mesure : réduire sans perte les
identités stockées à capacité constante, avec fallback pour les tailles hors
encodage ; séparer ce gain de stockage d'un changement de rétention.

Onze tickets, huit grands refus24, Ground/modèles mixtes, GPU et audit global
restent ouverts. Aucun dossier propriétaire vidé. `summary.json` et l'archive
CRC/SHA décrivent sources, référence, refus, commandes et résultats. Une campagne
finie n'établit pas une progression universelle ni la clôture de PLAN-001.
